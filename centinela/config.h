/*
  config.h
  Constantes, pines y limites operativos de Centinela Vigia.
*/

#ifndef CENTINELA_CONFIG_H
#define CENTINELA_CONFIG_H

#include <Arduino.h>

// ---------------------------------------------------------------------------
// Version
// ---------------------------------------------------------------------------
#define CENTINELA_VERSION_MAJOR 0
#define CENTINELA_VERSION_MINOR 4
#define CENTINELA_VERSION_PATCH 9
#define CENTINELA_VERSION_STRING "0.4.9"

// ---------------------------------------------------------------------------
// Hardware
// ---------------------------------------------------------------------------
#define PIR_GPIO_NUM 13
#define LED_GPIO_NUM 33

// ---------------------------------------------------------------------------
// Red
// ---------------------------------------------------------------------------
#define HOSTNAME "centinela"
#define AP_SSID_PREFIX "Centinela-"
#define WIFI_CONNECT_TIMEOUT_MS 20000
#define WIFI_RECONNECT_INTERVAL_MS 30000

#define NTP_SERVER_1 "pool.ntp.org"
#define NTP_SERVER_2 "time.nist.gov"
#define NTP_MAX_RETRIES 10
#define NTP_RETRY_DELAY_MS 500
#define TIMEZONE_UTC_OFFSET_HOURS (-4)

// ---------------------------------------------------------------------------
// Sesiones web
// ---------------------------------------------------------------------------
#define MAX_WEB_SESSIONS 1
#define SESSION_TIMEOUT_MS (30UL * 60UL * 1000UL) // 30 minutos
#define SESSION_COOKIE_NAME "centinela_session"
#define CSRF_TOKEN_BYTES 16

// ---------------------------------------------------------------------------
// Seguridad
// ---------------------------------------------------------------------------
#define MAX_LOGIN_ATTEMPTS 5
#define LOGIN_LOCKOUT_MS (5UL * 60UL * 1000UL) // 5 minutos
#define MIN_PASSWORD_LENGTH 12
#define MAX_PASSWORD_LENGTH 64
#define OTA_MIN_PASSWORD_LENGTH 16
#define AUTH_SALT_BYTES 8
#define SESSION_TOKEN_BYTES 16

// ---------------------------------------------------------------------------
// Registro de logs
// ---------------------------------------------------------------------------
#define LOG_MAX_ENTRIES 48

// ---------------------------------------------------------------------------
// Video y streaming
// ---------------------------------------------------------------------------
#define CAMERA_XCLK_HZ 10000000         // 10 MHz
#define MAX_FRAME_SIZE (256UL * 1024UL) // 256 KB
#define MAX_STREAM_CLIENTS 4
#define STREAM_PORT 81
#define STREAM_HTTP_PORT 80
#define STREAM_IDLE_TIMEOUT_MS (3UL * 60UL * 1000UL) // 3 minutos
#define STREAM_RETRY_DELAY_MS 400
#define PART_BOUNDARY "frame_boundary_123456789"

// ---------------------------------------------------------------------------
// Grabacion
// ---------------------------------------------------------------------------
#define DEFAULT_CLIP_DURATION_SEC 20
#define DEFAULT_MIN_CLIP_DURATION_SEC 10
#define DEFAULT_FPS 5
#define DEFAULT_QUALITY 14
#define DEFAULT_FRAME_SIZE FRAME_VGA

#define MIN_CLIP_DURATION_SEC 1
#define MAX_CLIP_DURATION_SEC 300
#define MIN_FPS 1
#define MAX_FPS 30
#define MIN_QUALITY 4
#define MAX_QUALITY 63

#define AVI_HEADER_FLUSH_INTERVAL 10
#define MAX_FRAME_FAILS 60

// ---------------------------------------------------------------------------
// Almacenamiento SD
// ---------------------------------------------------------------------------
#define SD_MOUNT_POINT "/sdcard"
#define RECORDINGS_BASE_PATH "/recordings"
#define NO_DATE_FOLDER "sin-fecha"
#define SD_WARN_PCT 15
#define SD_FREE_PCT 10
#define MAX_FILES_LIST 50
#define MAX_PATH_LENGTH 128
#define MAX_FILENAME_LENGTH 64

// ---------------------------------------------------------------------------
// Respaldo
// ---------------------------------------------------------------------------
#define BACKUP_TIMEOUT_MS (20UL * 60UL * 1000UL) // 20 minutos
#define TAR_BLOCK_SIZE 512

// ---------------------------------------------------------------------------
// Watchdog
// ---------------------------------------------------------------------------
#define WDT_TIMEOUT_SEC 30

// ---------------------------------------------------------------------------
// Resoluciones soportadas (mapeadas a framesize_t en camera_manager)
// ---------------------------------------------------------------------------
enum FrameSizeOption {
  FRAME_CIF = 0,  // 352x288
  FRAME_VGA = 1,  // 640x480
  FRAME_SVGA = 2, // 800x600
  FRAME_XGA = 3,  // 1024x768
  FRAME_SXGA = 4, // 1280x1024
  FRAME_UXGA = 5  // 1600x1200
};

#define FRAME_SIZE_COUNT 6

// ---------------------------------------------------------------------------
// Limites de peticiones HTTP
// ---------------------------------------------------------------------------
#define MAX_CONFIG_BODY_SIZE 512
#define MAX_CONNECT_BODY_SIZE 256

#endif // CENTINELA_CONFIG_H
