/*
  core/log_manager.h
  Registro circular de eventos del sistema.
*/

#ifndef CENTINELA_LOG_MANAGER_H
#define CENTINELA_LOG_MANAGER_H

#include <Arduino.h>

enum class LogLevel : uint8_t { INFO = 0, WARN = 1, ERROR = 2 };

struct LogEntry {
  uint32_t timestamp;
  LogLevel level;
  char message[64];
  uint16_t repeatCount;
  bool used;
};

// Inicializa el gestor de logs e instala el hook de ESP-IDF.
void initLogManager();

// Registra un mensaje con el nivel indicado.
void sysLog(LogLevel level, const char *message);
void sysLogf(LogLevel level, const char *format, ...)
    __attribute__((format(printf, 2, 3)));

// Helpers para niveles comunes.
inline void sysLogInfo(const char *message) { sysLog(LogLevel::INFO, message); }
inline void sysLogWarn(const char *message) { sysLog(LogLevel::WARN, message); }
inline void sysLogError(const char *message) {
  sysLog(LogLevel::ERROR, message);
}

// Contadores globales.
extern uint32_t logErrors;
extern uint32_t logWarns;

// Acceso al buffer circular.
const LogEntry *getLogBuffer();
uint8_t getLogCount();

// Genera un array JSON con las entradas del registro.
void logsToJson(String &output);

// Texto corto para un nivel.
const char *logLevelText(LogLevel level);

#endif // CENTINELA_LOG_MANAGER_H
