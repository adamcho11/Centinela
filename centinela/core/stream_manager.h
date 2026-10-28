/*
  core/stream_manager.h
  Servidor de streaming MJPEG en puerto 81.
*/

#ifndef CENTINELA_STREAM_MANAGER_H
#define CENTINELA_STREAM_MANAGER_H

#include <Arduino.h>

// Inicializa el servidor MJPEG, el buffer compartido y las tareas.
bool initStreamManager();

// Pausa o reanuda el streaming (durante respaldo, por ejemplo).
void setStreamPaused(bool paused);
bool isStreamPaused();

// Devuelve el numero actual de clientes conectados.
uint8_t getStreamClientCount();

// Tarea aceptadora de conexiones (puerto 81).
void streamAcceptTask(void *parameter);

// Tarea productora de frames.
void cameraProducerTask(void *parameter);

#endif // CENTINELA_STREAM_MANAGER_H
