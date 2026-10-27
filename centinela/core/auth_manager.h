/*
  core/auth_manager.h
  Gestion de autenticacion, sesiones web, CSRF y bloqueo por intentos.
*/

#ifndef CENTINELA_AUTH_MANAGER_H
#define CENTINELA_AUTH_MANAGER_H

#include "../config.h"
#include <Arduino.h>

struct WebSession {
  char token[(SESSION_TOKEN_BYTES * 2) + 1];
  char csrf[(CSRF_TOKEN_BYTES * 2) + 1];
  unsigned long createdAt;
  unsigned long lastActivity;
  bool active;
};

// Inicializa el gestor de autenticacion.
void initAuthManager();

// Indica si el login esta bloqueado por intentos fallidos.
bool isLoginLockedOut();

// Indica si la contrasena por defecto sigue activa.
bool isDefaultPasswordActive();

// Autentica un usuario. Si el hash no esta configurado, usa la contrasena
// por defecto (centinela-<ultimos 4 hex de MAC>).
bool authenticate(const char *user, const char *pass);

// Valida que la contrasena cumpla los requisitos de longitud.
bool isPasswordValid(const char *pass);

// Cambia la contrasena del usuario admin y la persiste en NVS.
bool setPassword(const char *pass);

// Verifica una contrasena contra el hash almacenado.
bool checkPassword(const char *pass);

// Crea una nueva sesion web y devuelve token de sesion y CSRF.
bool createSession(char *tokenOut, size_t tokenLen, char *csrfOut,
                   size_t csrfLen);

// Valida un token de sesion y renueva su actividad.
bool validateSession(const char *token);

// Invalida una sesion concreta.
bool invalidateSession(const char *token);

// Invalida todas las sesiones activas.
void invalidateAllSessions();

// Genera un token CSRF aleatorio.
bool generateCsrfToken(char *out, size_t outLen);

// Indica si el token CSRF pertenece a una sesion activa.
bool validateCsrfToken(const char *token);

// Busca una sesion activa por su token.
WebSession *getSessionByToken(const char *token);

#endif // CENTINELA_AUTH_MANAGER_H
