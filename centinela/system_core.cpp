/*
  core/system_core.cpp
  Implementacion de funciones de sistema.
*/

#include "core/system_core.h"
#include "config.h"

#include <esp_system.h>

static bool watchdogEnabled = false;
static unsigned long bootMillis = 0;

bool initWatchdog() {
  bootMillis = millis();

  esp_task_wdt_config_t twdtConfig = {
      .timeout_ms = static_cast<uint32_t>(WDT_TIMEOUT_SEC * 1000),
      .idle_core_mask = (1 << portNUM_PROCESSORS) - 1,
      .trigger_panic = true,
  };
  esp_task_wdt_deinit();
  esp_err_t err = esp_task_wdt_init(&twdtConfig);
  if (err != ESP_OK) {
    return false;
  }
  err = esp_task_wdt_add(nullptr);
  if (err != ESP_OK) {
    return false;
  }

  watchdogEnabled = true;
  return true;
}

void feedWatchdog() {
  if (watchdogEnabled) {
    esp_task_wdt_reset();
  }
}

bool registerTaskForWatchdog() {
  if (!watchdogEnabled) {
    return false;
  }
  esp_err_t err = esp_task_wdt_add(nullptr);
  return err == ESP_OK || err == ESP_ERR_INVALID_STATE;
}

bool unregisterTaskFromWatchdog() {
  if (!watchdogEnabled) {
    return false;
  }
  esp_err_t err = esp_task_wdt_delete(nullptr);
  return err == ESP_OK || err == ESP_ERR_INVALID_STATE;
}

uint64_t getUptimeMs() {
  unsigned long now = millis();
  if (now < bootMillis) {
    // Desbordamiento del contador (aprox. cada 50 dias).
    return (0xFFFFFFFFULL - bootMillis) + now + 1ULL;
  }
  return static_cast<uint64_t>(now - bootMillis);
}

uint32_t getUptimeSeconds() {
  return static_cast<uint32_t>(getUptimeMs() / 1000ULL);
}

void restartDevice() { esp_restart(); }

const char *getResetReasonText() {
  switch (esp_reset_reason()) {
  case ESP_RST_UNKNOWN:
    return "desconocido";
  case ESP_RST_POWERON:
    return "encendido";
  case ESP_RST_EXT:
    return "reset externo";
  case ESP_RST_SW:
    return "reset por software";
  case ESP_RST_PANIC:
    return "panic / excepcion";
  case ESP_RST_INT_WDT:
    return "watchdog interrupcion";
  case ESP_RST_TASK_WDT:
    return "watchdog tarea";
  case ESP_RST_WDT:
    return "watchdog";
  case ESP_RST_DEEPSLEEP:
    return "salida de deep sleep";
  case ESP_RST_BROWNOUT:
    return "browwnout";
  case ESP_RST_SDIO:
    return "reset SDIO";
  default:
    return "no clasificado";
  }
}
