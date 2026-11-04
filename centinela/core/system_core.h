/*
  core/system_core.h
  Funciones de sistema: watchdog, reinicio, uptime y motivo de reinicio.
*/

#ifndef CENTINELA_SYSTEM_CORE_H
#define CENTINELA_SYSTEM_CORE_H

#include <Arduino.h>
#include <esp_task_wdt.h>

// Inicializa el watchdog de tareas con el timeout configurado.
bool initWatchdog();

// Alimenta el watchdog. Debe llamarse periodicamente desde tareas registradas.
void feedWatchdog();

// Registra la tarea actual en el Task Watchdog Timer.
bool registerTaskForWatchdog();

// Desregistra la tarea actual del Task Watchdog Timer.
bool unregisterTaskFromWatchdog();

// Tiempo transcurrido desde el arranque en milisegundos.
uint64_t getUptimeMs();

// Tiempo transcurrido desde el arranque en segundos.
uint32_t getUptimeSeconds();

// Reinicia el dispositivo de forma controlada.
void restartDevice();

// Texto descriptivo del motivo del ultimo reinicio.
const char *getResetReasonText();

#endif // CENTINELA_SYSTEM_CORE_H
