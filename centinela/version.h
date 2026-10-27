/*
  version.h
  Informacion de version del firmware.
*/

#ifndef CENTINELA_VERSION_H
#define CENTINELA_VERSION_H

#include "config.h"

struct VersionInfo {
  static constexpr int major = CENTINELA_VERSION_MAJOR;
  static constexpr int minor = CENTINELA_VERSION_MINOR;
  static constexpr int patch = CENTINELA_VERSION_PATCH;
  static constexpr const char *string = CENTINELA_VERSION_STRING;
};

#endif // CENTINELA_VERSION_H
