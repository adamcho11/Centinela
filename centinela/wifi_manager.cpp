/*
  core/wifi_manager.cpp
  Implementacion de gestion Wi-Fi.
*/

#include "core/wifi_manager.h"
#include "config.h"
#include "core/config_manager.h"
#include "core/log_manager.h"
#include "core/system_core.h"

#include "secrets.h"

#if !CENTINELA_SECRETS_CONFIGURED
#error                                                                         \
    "secrets.h no esta configurado. Copia secrets.example.h a secrets.h y ajusta los valores."
#endif

#include <ESPmDNS.h>
#include <WiFi.h>
#include <esp_mac.h>

static WiFiMode currentMode = WiFiMode::NONE;
static unsigned long lastReconnectAttempt = 0;
static bool ntpSynced = false;

void getMacSuffix(char *out, size_t outLen) {
  if (outLen == 0) {
    return;
  }
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  snprintf(out, outLen, "%02X%02X", mac[4], mac[5]);
}

void getApSsid(char *out, size_t outLen) {
  if (outLen == 0) {
    return;
  }
  char suffix[8];
  getMacSuffix(suffix, sizeof(suffix));
  snprintf(out, outLen, "%s%s", AP_SSID_PREFIX, suffix);
}

static bool connectWithCredentials(const char *ssid, const char *pass) {
  if (ssid == nullptr || ssid[0] == '\0') {
    return false;
  }

  sysLogf(LogLevel::INFO, "Conectando a Wi-Fi: %s", ssid);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(ssid, pass);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED &&
         (millis() - start) < WIFI_CONNECT_TIMEOUT_MS) {
    feedWatchdog();
    delay(250);
  }

  if (WiFi.status() == WL_CONNECTED) {
    sysLogf(LogLevel::INFO, "Wi-Fi conectado, IP: %s",
            WiFi.localIP().toString().c_str());
    return true;
  }

  sysLogWarn("No se pudo conectar a la red Wi-Fi");
  return false;
}

static bool startAP() {
  char ssid[32];
  getApSsid(ssid, sizeof(ssid));

  sysLogf(LogLevel::INFO, "Iniciando AP: %s", ssid);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, ssid); // Contrasena igual al SSID.
  WiFi.softAPsetHostname(HOSTNAME);

  currentMode = WiFiMode::AP;
  sysLogf(LogLevel::INFO, "AP activo, IP: %s",
          WiFi.softAPIP().toString().c_str());
  return true;
}

bool initWiFi() {
  WiFi.setTxPower(WIFI_POWER_11dBm); // ~10 dBm segun SRS

  DeviceConfig config;
  loadConfig(config);

  // Intenta primero con credenciales de NVS.
  if (connectWithCredentials(config.wifiSsid, config.wifiPass)) {
    currentMode = WiFiMode::STA;
    initMDNS();
    initNTP();
    return true;
  }

  // Luego con credenciales de secrets.h.
  if (connectWithCredentials(DEFAULT_WIFI_SSID, DEFAULT_WIFI_PASS)) {
    currentMode = WiFiMode::STA;
    initMDNS();
    initNTP();
    return true;
  }

  // Fallback a modo AP.
  return startAP();
}

void loopWiFi() {
  if (currentMode != WiFiMode::STA) {
    return;
  }

  if (WiFi.status() == WL_CONNECTED) {
    lastReconnectAttempt = 0;
    return;
  }

  unsigned long now = millis();
  if (lastReconnectAttempt == 0 ||
      (now - lastReconnectAttempt) >= WIFI_RECONNECT_INTERVAL_MS) {
    lastReconnectAttempt = now;
    sysLogWarn("Wi-Fi desconectado, reintentando conexion");

    DeviceConfig config;
    loadConfig(config);
    connectWithCredentials(config.wifiSsid, config.wifiPass);
  }
}

bool isWiFiConnected() {
  return currentMode == WiFiMode::STA && WiFi.status() == WL_CONNECTED;
}

String getIpAddress() {
  if (currentMode == WiFiMode::AP) {
    return WiFi.softAPIP().toString();
  }
  if (isWiFiConnected()) {
    return WiFi.localIP().toString();
  }
  return "0.0.0.0";
}

WiFiMode getCurrentWiFiMode() { return currentMode; }

bool isApMode() { return currentMode == WiFiMode::AP; }

bool scanWiFiNetworks(String &jsonOutput) {
  sysLogInfo("Escaneando redes Wi-Fi");
  int n = WiFi.scanNetworks();
  if (n < 0) {
    sysLogError("Error al escanear redes Wi-Fi");
    return false;
  }

  jsonOutput = "[";
  // Deduplicacion simple por SSID, manteniendo el de mayor RSSI.
  for (int i = 0; i < n; ++i) {
    const char *ssid = WiFi.SSID(i).c_str();
    int rssi = WiFi.RSSI(i);
    bool duplicate = false;
    for (int j = 0; j < i; ++j) {
      if (WiFi.SSID(j).equals(ssid)) {
        duplicate = true;
        break;
      }
    }
    if (duplicate) {
      continue;
    }

    if (jsonOutput.length() > 1) {
      jsonOutput += ",";
    }
    jsonOutput += "{\"ssid\":\"";
    jsonOutput += ssid;
    jsonOutput += "\",\"rssi\":";
    jsonOutput += String(rssi);
    jsonOutput += ",\"secure\":";
    jsonOutput += (WiFi.encryptionType(i) != WIFI_AUTH_OPEN) ? "true" : "false";
    jsonOutput += "}";
  }
  jsonOutput += "]";

  WiFi.scanDelete();
  return true;
}

bool connectAndSaveWiFi(const char *ssid, const char *pass) {
  if (ssid == nullptr || ssid[0] == '\0' || strlen(ssid) > 32) {
    sysLogError("SSID invalido");
    return false;
  }
  if (pass != nullptr && strlen(pass) > 63) {
    sysLogError("Contrasena Wi-Fi demasiado larga");
    return false;
  }

  if (!connectWithCredentials(ssid, pass)) {
    return false;
  }

  DeviceConfig config;
  loadConfig(config);
  strncpy(config.wifiSsid, ssid, sizeof(config.wifiSsid) - 1);
  config.wifiSsid[sizeof(config.wifiSsid) - 1] = '\0';
  if (pass != nullptr) {
    strncpy(config.wifiPass, pass, sizeof(config.wifiPass) - 1);
    config.wifiPass[sizeof(config.wifiPass) - 1] = '\0';
  } else {
    config.wifiPass[0] = '\0';
  }
  config.configured = true;

  if (!saveConfig(config)) {
    sysLogError("No se pudieron guardar las credenciales Wi-Fi");
  }

  currentMode = WiFiMode::STA;
  initMDNS();
  initNTP();
  return true;
}

bool initMDNS() {
  if (!MDNS.begin(HOSTNAME)) {
    sysLogError("No se pudo iniciar mDNS");
    return false;
  }
  sysLogf(LogLevel::INFO, "mDNS iniciado: %s.local", HOSTNAME);
  return true;
}

bool initNTP() {
  sysLogInfo("Sincronizando hora por NTP");
  const long gmtOffsetSec = TIMEZONE_UTC_OFFSET_HOURS * 3600L;
  const int daylightOffsetSec = 0;
  configTime(gmtOffsetSec, daylightOffsetSec, NTP_SERVER_1, NTP_SERVER_2);

  for (int i = 0; i < NTP_MAX_RETRIES; ++i) {
    feedWatchdog();
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 1000)) {
      ntpSynced = true;
      sysLogInfo("Hora sincronizada por NTP");
      return true;
    }
    delay(NTP_RETRY_DELAY_MS);
  }

  sysLogWarn("No se pudo sincronizar la hora por NTP");
  ntpSynced = false;
  return false;
}

bool isTimeValid() { return ntpSynced; }

void getFormattedTime(char *out, size_t outLen) {
  if (outLen == 0) {
    return;
  }
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 0)) {
    strftime(out, outLen, "%Y-%m-%d %H:%M:%S", &timeinfo);
  } else {
    strncpy(out, "sin-fecha", outLen - 1);
    out[outLen - 1] = '\0';
  }
}
