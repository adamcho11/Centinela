/*
  core/sd_manager.cpp
  Implementacion de gestion de SD.
*/

#include "core/sd_manager.h"
#include "config.h"
#include "core/log_manager.h"
#include "core/system_core.h"

#include <SD_MMC.h>

static bool sdReady = false;

void formatBytes(uint64_t bytes, char *out, size_t outLen) {
  if (outLen == 0) {
    return;
  }
  if (bytes < 1024ULL) {
    snprintf(out, outLen, "%llu B", static_cast<unsigned long long>(bytes));
  } else if (bytes < 1024ULL * 1024ULL) {
    snprintf(out, outLen, "%.2f KB", bytes / 1024.0);
  } else if (bytes < 1024ULL * 1024ULL * 1024ULL) {
    snprintf(out, outLen, "%.2f MB", bytes / (1024.0 * 1024.0));
  } else {
    snprintf(out, outLen, "%.2f GB", bytes / (1024.0 * 1024.0 * 1024.0));
  }
}

bool initSD() {
  sdReady = false;

  const uint32_t frequencies[] = {40000000, 20000000};
  for (size_t i = 0; i < 2; ++i) {
    feedWatchdog();
    if (SD_MMC.begin("/sdcard", true, false, frequencies[i])) {
      sdReady = true;
      sysLogf(LogLevel::INFO, "SD montada a %lu Hz", frequencies[i]);
      break;
    }
    sysLogf(LogLevel::WARN, "Fallo montaje SD a %lu Hz", frequencies[i]);
  }

  if (!sdReady) {
    sysLogError("No se pudo montar la tarjeta SD");
    return false;
  }

  // Crea la carpeta base de grabaciones si no existe.
  if (!SD_MMC.exists(RECORDINGS_BASE_PATH)) {
    if (!SD_MMC.mkdir(RECORDINGS_BASE_PATH)) {
      sysLogError("No se pudo crear carpeta de grabaciones");
    }
  }

  return true;
}

bool isSDReady() { return sdReady; }

uint64_t getSDTotalBytes() {
  if (!sdReady) {
    return 0;
  }
  return SD_MMC.totalBytes();
}

uint64_t getSDUsedBytes() {
  if (!sdReady) {
    return 0;
  }
  return SD_MMC.usedBytes();
}

uint64_t getSDFreeBytes() {
  if (!sdReady) {
    return 0;
  }
  uint64_t total = SD_MMC.totalBytes();
  uint64_t used = SD_MMC.usedBytes();
  return (total > used) ? (total - used) : 0;
}

uint8_t getSDFreePercent() {
  uint64_t total = getSDTotalBytes();
  if (total == 0) {
    return 0;
  }
  uint64_t freeBytes = getSDFreeBytes();
  return static_cast<uint8_t>((freeBytes * 100ULL) / total);
}

bool validRecordingPath(const char *path) {
  if (path == nullptr || path[0] != '/') {
    return false;
  }
  size_t len = strlen(path);
  if (len < 8 || len > MAX_PATH_LENGTH) {
    return false;
  }
  if (strstr(path, "..") != nullptr || strchr(path, '\\') != nullptr) {
    return false;
  }
  for (size_t i = 0; i < len; ++i) {
    char c = path[i];
    bool ok = isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' ||
              c == '/' || c == '.';
    if (!ok) {
      return false;
    }
  }
  return true;
}

void getRecordingsBasePath(char *out, size_t outLen) {
  if (outLen == 0) {
    return;
  }
  strncpy(out, RECORDINGS_BASE_PATH, outLen - 1);
  out[outLen - 1] = '\0';
}
