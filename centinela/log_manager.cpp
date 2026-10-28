/*
  core/log_manager.cpp
  Implementacion del registro circular.
*/

#include "core/log_manager.h"
#include "config.h"
#include "core/system_core.h"

#include <cstdarg>
#include <esp_log.h>

uint32_t logErrors = 0;
uint32_t logWarns = 0;

static LogEntry logBuffer[LOG_MAX_ENTRIES];
static uint8_t logIndex = 0;
static uint8_t logSize = 0;
static bool logInitialized = false;

// Hook para capturar mensajes del framework ESP-IDF.
static int espLogHook(const char *format, va_list args) {
  char buffer[128];
  int len = vsnprintf(buffer, sizeof(buffer), format, args);
  if (len <= 0) {
    return 0;
  }

  // Normaliza saltos de linea y espacios finales.
  for (int i = len - 1; i >= 0; --i) {
    if (buffer[i] == '\n' || buffer[i] == '\r' || buffer[i] == ' ') {
      buffer[i] = '\0';
    } else {
      break;
    }
  }

  // Clasifica segun prefijos comunes del framework.
  if (strstr(buffer, "E (") || strstr(buffer, "ERR") ||
      strstr(buffer, "error")) {
    sysLog(LogLevel::ERROR, buffer);
  } else if (strstr(buffer, "W (") || strstr(buffer, "WARN")) {
    sysLog(LogLevel::WARN, buffer);
  }
  // Los mensajes informativos del framework suelen ser muy verbosos;
  // se ignoran para no saturar el registro circular.
  return len;
}

void initLogManager() {
  if (logInitialized) {
    return;
  }
  for (int i = 0; i < LOG_MAX_ENTRIES; ++i) {
    logBuffer[i].used = false;
    logBuffer[i].repeatCount = 1;
  }
  logIndex = 0;
  logSize = 0;
  logErrors = 0;
  logWarns = 0;
  logInitialized = true;

  esp_log_set_vprintf(espLogHook);
}

const char *logLevelText(LogLevel level) {
  switch (level) {
  case LogLevel::INFO:
    return "INFO";
  case LogLevel::WARN:
    return "AVISO";
  case LogLevel::ERROR:
    return "ERROR";
  default:
    return "INFO";
  }
}

void sysLog(LogLevel level, const char *message) {
  if (!logInitialized) {
    initLogManager();
  }

  if (level == LogLevel::ERROR) {
    logErrors++;
  } else if (level == LogLevel::WARN) {
    logWarns++;
  }

  // Limita longitud del mensaje.
  char normalized[sizeof(LogEntry::message)];
  strncpy(normalized, message, sizeof(normalized) - 1);
  normalized[sizeof(normalized) - 1] = '\0';

  // Elimina saltos de linea internos.
  for (size_t i = 0; i < strlen(normalized); ++i) {
    if (normalized[i] == '\n' || normalized[i] == '\r') {
      normalized[i] = ' ';
    }
  }

  // Deduplicacion: si el ultimo mensaje activo coincide, incrementa contador.
  if (logSize > 0) {
    uint8_t last = (logIndex + LOG_MAX_ENTRIES - 1) % LOG_MAX_ENTRIES;
    LogEntry &prev = logBuffer[last];
    if (prev.used && prev.level == level &&
        strcmp(prev.message, normalized) == 0) {
      if (prev.repeatCount < 0xFFFF) {
        prev.repeatCount++;
      }
      prev.timestamp = getUptimeSeconds();
      return;
    }
  }

  LogEntry &entry = logBuffer[logIndex];
  entry.used = true;
  entry.timestamp = getUptimeSeconds();
  entry.level = level;
  strncpy(entry.message, normalized, sizeof(entry.message) - 1);
  entry.message[sizeof(entry.message) - 1] = '\0';
  entry.repeatCount = 1;

  logIndex = (logIndex + 1) % LOG_MAX_ENTRIES;
  if (logSize < LOG_MAX_ENTRIES) {
    logSize++;
  }
}

void sysLogf(LogLevel level, const char *format, ...) {
  char buffer[128];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  buffer[sizeof(buffer) - 1] = '\0';
  sysLog(level, buffer);
}

const LogEntry *getLogBuffer() { return logBuffer; }

uint8_t getLogCount() { return logSize; }

void logsToJson(String &output) {
  output = "[";
  uint8_t count = getLogCount();
  if (count == 0) {
    output += "]";
    return;
  }

  // El buffer circular: si esta leno, la entrada mas antigua esta en logIndex.
  uint8_t start = (logSize == LOG_MAX_ENTRIES) ? logIndex : 0;

  for (uint8_t i = 0; i < count; ++i) {
    uint8_t idx = (start + i) % LOG_MAX_ENTRIES;
    const LogEntry &e = logBuffer[idx];
    if (!e.used) {
      continue;
    }
    if (i > 0) {
      output += ",";
    }
    output += "{\"time\":";
    output += String(e.timestamp);
    output += ",\"level\":\"";
    output += logLevelText(e.level);
    output += "\",\"msg\":\"";
    for (size_t j = 0; j < strlen(e.message); ++j) {
      char c = e.message[j];
      if (c == '\\' || c == '"') {
        output += '\\';
        output += c;
      } else if (static_cast<unsigned char>(c) < 0x20) {
        output += ' ';
      } else {
        output += c;
      }
    }
    output += "\"";
    if (e.repeatCount > 1) {
      output += ",\"repeat\":";
      output += String(e.repeatCount);
    }
    output += "}";
  }
  output += "]";
}
