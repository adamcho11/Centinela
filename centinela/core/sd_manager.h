/*
  core/sd_manager.h
  Gestion de la tarjeta microSD.
*/

#ifndef CENTINELA_SD_MANAGER_H
#define CENTINELA_SD_MANAGER_H

#include <Arduino.h>

// Inicializa la SD en modo 1-bit con escalera de frecuencias.
bool initSD();

// Indica si la SD esta montada y lista.
bool isSDReady();

// Espacio total, usado y libre en bytes.
uint64_t getSDTotalBytes();
uint64_t getSDUsedBytes();
uint64_t getSDFreeBytes();

// Formatea un tamaño en bytes a cadena legible (KB, MB, GB).
void formatBytes(uint64_t bytes, char *out, size_t outLen);

// Devuelve el porcentaje de espacio libre.
uint8_t getSDFreePercent();

// Valida un path de grabacion para evitar path traversal.
bool validRecordingPath(const char *path);

// Construye la ruta base de grabaciones.
void getRecordingsBasePath(char *out, size_t outLen);

#endif // CENTINELA_SD_MANAGER_H
