/*
  Centinela Vigía
  Cámara de seguridad ESP32-CAM
  Laboratorio de Robótica USFX — adamcho
*/

#include "config.h"
#include "core/auth_manager.h"
#include "core/camera_manager.h"
#include "core/config_manager.h"
#include "core/log_manager.h"
#include "core/sd_manager.h"
#include "core/stream_manager.h"
#include "core/system_core.h"
#include "core/web_server.h"
#include "core/wifi_manager.h"
#include "version.h"

#include <esp_mac.h>

static DeviceConfig deviceConfig;

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.print(F("Centinela Vigía v"));
  Serial.println(VersionInfo::string);

  if (!initWatchdog()) {
    Serial.println(F("[ERROR] No se pudo inicializar el watchdog"));
  }

  initLogManager();
  sysLogInfo("Sistema iniciando");
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  sysLogf(LogLevel::INFO, "MAC del dispositivo: %02X:%02X:%02X:%02X:%02X:%02X",
          mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  sysLogf(LogLevel::INFO, "Motivo del ultimo reinicio: %s",
          getResetReasonText());

  if (!loadConfig(deviceConfig)) {
    sysLogWarn("No se pudo cargar config; usando valores por defecto");
    applyDefaults(deviceConfig);
  } else {
    sysLogInfo("Configuracion cargada desde NVS");
  }

  if (isDefaultPasswordActive()) {
    sysLogWarn(
        "La contrasena por defecto sigue activa; cambiala desde el panel");
  }

  sysLogInfo("Fase 1: base del firmware lista");

  // Fase 2: inicializar hardware base.
  if (!initSD()) {
    sysLogError("Tarjeta SD no disponible; la grabacion no funcionara");
  }

  if (!initWiFi()) {
    sysLogError("No se pudo inicializar Wi-Fi");
  }

  if (!initCamera(deviceConfig.frameSize, deviceConfig.quality)) {
    sysLogError("No se pudo inicializar la camara");
  }

  // Fase 3: autenticacion y sesiones.
  initAuthManager();

  // Fase 4: streaming MJPEG y servidor web.
  if (!initStreamManager()) {
    sysLogError("No se pudo inicializar el streaming");
  }
  if (!initWebServer()) {
    sysLogError("No se pudo inicializar el servidor web");
  }

  sysLogInfo("Fase 2: hardware base listo");
  sysLogInfo("Fase 3: autenticacion y sesiones lista");
  sysLogInfo("Fase 4: streaming y servidor web listos");
}

void loop() {
  feedWatchdog();
  loopWiFi();
  delay(100);
}
