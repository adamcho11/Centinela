/*
  core/camera_manager.cpp
  Implementacion de gestion de camara.
*/

#include "core/camera_manager.h"
#include "config.h"
#include "core/log_manager.h"

static bool cameraReady = false;

// Pines para AI Thinker ESP32-CAM.
#define PWDN_GPIO_NUM 32
#define RESET_GPIO_NUM (-1)
#define XCLK_GPIO_NUM 0
#define SIOD_GPIO_NUM 26
#define SIOC_GPIO_NUM 27
#define Y9_GPIO_NUM 35
#define Y8_GPIO_NUM 34
#define Y7_GPIO_NUM 39
#define Y6_GPIO_NUM 36
#define Y5_GPIO_NUM 21
#define Y4_GPIO_NUM 19
#define Y3_GPIO_NUM 18
#define Y2_GPIO_NUM 5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM 23
#define PCLK_GPIO_NUM 22

framesize_t getFrameSizeFromOption(uint8_t option) {
  switch (option) {
  case FRAME_CIF:
    return FRAMESIZE_CIF;
  case FRAME_VGA:
    return FRAMESIZE_VGA;
  case FRAME_SVGA:
    return FRAMESIZE_SVGA;
  case FRAME_XGA:
    return FRAMESIZE_XGA;
  case FRAME_SXGA:
    return FRAMESIZE_SXGA;
  case FRAME_UXGA:
    return FRAMESIZE_UXGA;
  default:
    return FRAMESIZE_VGA;
  }
}

void getFrameDimensions(uint8_t option, uint16_t &width, uint16_t &height) {
  switch (option) {
  case FRAME_CIF:
    width = 352;
    height = 288;
    break;
  case FRAME_VGA:
    width = 640;
    height = 480;
    break;
  case FRAME_SVGA:
    width = 800;
    height = 600;
    break;
  case FRAME_XGA:
    width = 1024;
    height = 768;
    break;
  case FRAME_SXGA:
    width = 1280;
    height = 1024;
    break;
  case FRAME_UXGA:
    width = 1600;
    height = 1200;
    break;
  default:
    width = 640;
    height = 480;
    break;
  }
}

bool initCamera(uint8_t frameSizeOption, uint8_t quality) {
  camera_config_t config;
  memset(&config, 0, sizeof(config));

  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;

  config.xclk_freq_hz = CAMERA_XCLK_HZ;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = getFrameSizeFromOption(frameSizeOption);
  config.jpeg_quality = quality;
  config.fb_count = 2;
  config.grab_mode = CAMERA_GRAB_LATEST;

  if (psramFound()) {
    config.fb_location = CAMERA_FB_IN_PSRAM;
    sysLogInfo("Usando PSRAM para frame buffer");
  } else {
    config.fb_location = CAMERA_FB_IN_DRAM;
    sysLogWarn("PSRAM no detectada, usando DRAM");
  }

  esp_err_t err = esp_camera_deinit();
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
    sysLogf(LogLevel::WARN, "camera deinit inesperado: %d", err);
  }

  err = esp_camera_init(&config);
  if (err != ESP_OK) {
    sysLogf(LogLevel::ERROR, "No se pudo inicializar la camara: 0x%X", err);
    cameraReady = false;
    return false;
  }

  cameraReady = true;
  sysLogInfo("Camara inicializada");
  return true;
}

bool captureFrame(camera_fb_t **fb) {
  if (!cameraReady || fb == nullptr) {
    return false;
  }
  *fb = esp_camera_fb_get();
  if (*fb == nullptr) {
    sysLogError("Fallo la captura de frame");
    return false;
  }
  return true;
}

void freeFrame(camera_fb_t *fb) {
  if (fb != nullptr) {
    esp_camera_fb_return(fb);
  }
}

void setCameraVflip(bool enabled) {
  sensor_t *s = esp_camera_sensor_get();
  if (s != nullptr) {
    s->set_vflip(s, enabled ? 1 : 0);
  }
}

void setCameraHmirror(bool enabled) {
  sensor_t *s = esp_camera_sensor_get();
  if (s != nullptr) {
    s->set_hmirror(s, enabled ? 1 : 0);
  }
}

bool isCameraReady() { return cameraReady; }
