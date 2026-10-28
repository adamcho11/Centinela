/*
  core/web_server.h
  Servidor HTTP en puerto 80: login, panel SPA y API de sesion.
*/

#ifndef CENTINELA_WEB_SERVER_H
#define CENTINELA_WEB_SERVER_H

#include <Arduino.h>

// Inicializa el servidor HTTP y registra los handlers.
bool initWebServer();

// Tarea del servidor HTTP (Core 1, no bloqueante).
void webServerTask(void *parameter);

// Debe llamarse periodicamente si no se usa tarea dedicada.
void webServerLoop();

#endif // CENTINELA_WEB_SERVER_H
