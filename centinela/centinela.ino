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
#include "core/system_core.h"
#include "core/wifi_manager.h"
#include "version.h"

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

  if (!loadConfig(deviceConfig)) {
    sysLogWarn("No se pudo cargar config; usando valores por defecto");
    applyDefaults(deviceConfig);
  } else {
    sysLogInfo("Configuracion cargada desde NVS");
  }

  char defaultPass[32];
  getDefaultPassword(defaultPass, sizeof(defaultPass));
  sysLogf(LogLevel::INFO, "Contrasena por defecto: %s", defaultPass);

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

  sysLogInfo("Fase 2: hardware base listo");
  sysLogInfo("Fase 3: autenticacion y sesiones lista");
}

void loop() {
  feedWatchdog();
  loopWiFi();

  // Fases posteriores añadiran: streaming, grabacion, servidor web.
  delay(100);
}
