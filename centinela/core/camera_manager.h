/*
  core/camera_manager.h
  Inicializacion y captura de la camara OV2640/OV3660.
*/

#ifndef CENTINELA_CAMERA_MANAGER_H
#define CENTINELA_CAMERA_MANAGER_H

#include <Arduino.h>
#include <esp_camera.h>

// Inicializa la camara con los parametros indicados.
bool initCamera(uint8_t frameSizeOption, uint8_t quality);

// Captura un frame JPEG. Devuelve el buffer y su longitud.
// El buffer debe liberarse con freeFrame().
bool captureFrame(camera_fb_t **fb);

// Libera el frame buffer devuelto por captureFrame().
void freeFrame(camera_fb_t *fb);

// Ajustes de sensor.
void setCameraVflip(bool enabled);
void setCameraHmirror(bool enabled);

// Convierte FrameSizeOption a framesize_t del driver.
framesize_t getFrameSizeFromOption(uint8_t option);

// Obtiene ancho y alto de una resolucion.
void getFrameDimensions(uint8_t option, uint16_t &width, uint16_t &height);

// Indica si la camara esta inicializada.
bool isCameraReady();

#endif // CENTINELA_CAMERA_MANAGER_H
