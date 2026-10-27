/*
  core/config_manager.h
  Gestion de la configuracion persistente en NVS.
*/

#ifndef CENTINELA_CONFIG_MANAGER_H
#define CENTINELA_CONFIG_MANAGER_H

#include "../config.h"
#include <Arduino.h>

struct DeviceConfig {
  char loginUser[32];
  char loginSalt[16];
  char loginHash[65]; // SHA-256 en hex + null
  char wifiSsid[33];
  char wifiPass[64];
  uint16_t durationSec;
  uint16_t minDurationSec;
  uint8_t fps;
  uint8_t quality;
  uint8_t frameSize; // FrameSizeOption
  bool configured;
};

// Carga la configuracion desde NVS. Si no existe, usa valores por defecto.
bool loadConfig(DeviceConfig &config);

// Guarda la configuracion en NVS.
bool saveConfig(const DeviceConfig &config);

// Restaura la configuracion a valores de fabrica.
bool resetConfig(DeviceConfig &config);

// Aplica valores por defecto sin guardar en NVS.
void applyDefaults(DeviceConfig &config);

// Genera la contrasena por defecto: centinela-<ultimos 4 hex de MAC>.
void getDefaultPassword(char *out, size_t outLen);

#endif // CENTINELA_CONFIG_MANAGER_H
