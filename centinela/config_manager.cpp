/*
  core/config_manager.cpp
  Implementacion de la gestion de configuracion en NVS.
*/

#include "core/config_manager.h"

#include <Preferences.h>
#include <WiFi.h>
#include <esp_mac.h>

static Preferences prefs;

static const char *NVS_NAMESPACE = "centinela";

void applyDefaults(DeviceConfig &config) {
  strncpy(config.loginUser, "admin", sizeof(config.loginUser) - 1);
  config.loginUser[sizeof(config.loginUser) - 1] = '\0';

  config.loginSalt[0] = '\0';
  config.loginHash[0] = '\0';

  config.wifiSsid[0] = '\0';
  config.wifiPass[0] = '\0';

  config.durationSec = DEFAULT_CLIP_DURATION_SEC;
  config.minDurationSec = DEFAULT_MIN_CLIP_DURATION_SEC;
  config.fps = DEFAULT_FPS;
  config.quality = DEFAULT_QUALITY;
  config.frameSize = DEFAULT_FRAME_SIZE;
  config.configured = false;
}

void getDefaultPassword(char *out, size_t outLen) {
  if (outLen == 0) {
    return;
  }
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  snprintf(out, outLen, "centinela-%02X%02X", mac[4], mac[5]);
}

bool loadConfig(DeviceConfig &config) {
  if (!prefs.begin(NVS_NAMESPACE, false)) {
    applyDefaults(config);
    return false;
  }

  applyDefaults(config);

  prefs.getString("login_user", config.loginUser, sizeof(config.loginUser));
  prefs.getString("login_salt", config.loginSalt, sizeof(config.loginSalt));
  prefs.getString("login_hash", config.loginHash, sizeof(config.loginHash));
  prefs.getString("wifi_ssid", config.wifiSsid, sizeof(config.wifiSsid));
  prefs.getString("wifi_pass", config.wifiPass, sizeof(config.wifiPass));

  config.durationSec = prefs.getUShort("duration", DEFAULT_CLIP_DURATION_SEC);
  config.minDurationSec =
      prefs.getUShort("min_duration", DEFAULT_MIN_CLIP_DURATION_SEC);
  config.fps = prefs.getUChar("fps", DEFAULT_FPS);
  config.quality = prefs.getUChar("quality", DEFAULT_QUALITY);
  config.frameSize = prefs.getUChar("resolution", DEFAULT_FRAME_SIZE);
  config.configured = prefs.getBool("configured", false);

  prefs.end();
  return true;
}

bool saveConfig(const DeviceConfig &config) {
  if (!prefs.begin(NVS_NAMESPACE, false)) {
    return false;
  }

  prefs.putString("login_user", config.loginUser);
  prefs.putString("login_salt", config.loginSalt);
  prefs.putString("login_hash", config.loginHash);
  prefs.putString("wifi_ssid", config.wifiSsid);
  prefs.putString("wifi_pass", config.wifiPass);

  prefs.putUShort("duration", config.durationSec);
  prefs.putUShort("min_duration", config.minDurationSec);
  prefs.putUChar("fps", config.fps);
  prefs.putUChar("quality", config.quality);
  prefs.putUChar("resolution", config.frameSize);
  prefs.putBool("configured", config.configured);

  prefs.end();
  return true;
}

bool resetConfig(DeviceConfig &config) {
  applyDefaults(config);
  return saveConfig(config);
}
