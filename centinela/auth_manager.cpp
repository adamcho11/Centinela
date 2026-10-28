/*
  core/auth_manager.cpp
  Implementacion de autenticacion, sesiones, CSRF y bloqueo por intentos.
*/

#include "core/auth_manager.h"
#include "core/config_manager.h"
#include "core/log_manager.h"
#include "core/system_core.h"

#include <mbedtls/sha256.h>

static WebSession sessions[MAX_WEB_SESSIONS];

struct LoginLockout {
  uint8_t failedAttempts;
  unsigned long lockoutUntil;
};

static LoginLockout lockout = {0, 0};

static bool constantTimeEqualsFixed(const char *a, const char *b, size_t len) {
  if (a == nullptr || b == nullptr) {
    return false;
  }
  uint8_t diff = 0;
  for (size_t i = 0; i < len; ++i) {
    diff |= static_cast<uint8_t>(a[i] ^ b[i]);
  }
  return diff == 0;
}

static bool constantTimeEquals(const char *a, const char *b) {
  if (a == nullptr || b == nullptr) {
    return false;
  }
  size_t lenA = strlen(a);
  size_t lenB = strlen(b);
  if (lenA != lenB) {
    return false;
  }
  return constantTimeEqualsFixed(a, b, lenA);
}

static void bytesToHex(const uint8_t *in, size_t len, char *out,
                       size_t outLen) {
  if (outLen < (len * 2) + 1) {
    if (outLen > 0) {
      out[0] = '\0';
    }
    return;
  }
  static const char hex[] = "0123456789abcdef";
  for (size_t i = 0; i < len; ++i) {
    out[i * 2] = hex[(in[i] >> 4) & 0x0F];
    out[i * 2 + 1] = hex[in[i] & 0x0F];
  }
  out[len * 2] = '\0';
}

static void generateRandomBytes(uint8_t *out, size_t len) {
  for (size_t i = 0; i < len; ++i) {
    out[i] = static_cast<uint8_t>(esp_random() & 0xFF);
  }
}

static bool sha256Hex(const char *input, char *out, size_t outLen) {
  if (input == nullptr || outLen < 65) {
    return false;
  }

  uint8_t hash[32];
  mbedtls_sha256_context ctx;
  mbedtls_sha256_init(&ctx);
  mbedtls_sha256_starts(&ctx, 0);
  mbedtls_sha256_update(&ctx, reinterpret_cast<const uint8_t *>(input),
                        strlen(input));
  mbedtls_sha256_finish(&ctx, hash);
  mbedtls_sha256_free(&ctx);

  bytesToHex(hash, sizeof(hash), out, outLen);
  return true;
}

void initAuthManager() {
  for (size_t i = 0; i < MAX_WEB_SESSIONS; ++i) {
    sessions[i].active = false;
    sessions[i].token[0] = '\0';
    sessions[i].csrf[0] = '\0';
  }
  lockout.failedAttempts = 0;
  lockout.lockoutUntil = 0;

  DeviceConfig config;
  if (loadConfig(config) && config.configured && config.loginHash[0] != '\0') {
    sysLogInfo("Autenticacion inicializada con credenciales persistentes");
  } else {
    sysLogWarn("Autenticacion usando contrasena por defecto");
  }
}

bool isLoginLockedOut() {
  if (lockout.lockoutUntil == 0) {
    return false;
  }
  unsigned long now = millis();
  if (now < lockout.lockoutUntil) {
    return true;
  }
  lockout.lockoutUntil = 0;
  lockout.failedAttempts = 0;
  return false;
}

bool isPasswordValid(const char *pass) {
  if (pass == nullptr) {
    return false;
  }
  size_t len = strlen(pass);
  return len >= MIN_PASSWORD_LENGTH && len <= MAX_PASSWORD_LENGTH;
}

bool isDefaultPasswordActive() {
  DeviceConfig config;
  if (!loadConfig(config)) {
    return true;
  }
  return config.loginHash[0] == '\0' || config.loginSalt[0] == '\0';
}

bool checkPassword(const char *pass) {
  if (pass == nullptr) {
    return false;
  }

  DeviceConfig config;
  if (!loadConfig(config)) {
    return false;
  }

  if (isDefaultPasswordActive()) {
    char defaultPass[32];
    getDefaultPassword(defaultPass, sizeof(defaultPass));
    return constantTimeEquals(pass, defaultPass);
  }

  char payload[128];
  snprintf(payload, sizeof(payload), "%s%s", config.loginSalt, pass);

  char hash[65];
  if (!sha256Hex(payload, hash, sizeof(hash))) {
    return false;
  }

  // Un hash SHA-256 en hex tiene exactamente 64 caracteres.
  if (hash[64] != '\0' || config.loginHash[64] != '\0') {
    return false;
  }
  return constantTimeEqualsFixed(hash, config.loginHash, 64);
}

bool authenticate(const char *user, const char *pass) {
  if (isLoginLockedOut()) {
    sysLogWarn("Intento de login bloqueado");
    return false;
  }

  DeviceConfig config;
  if (!loadConfig(config)) {
    return false;
  }

  if (user == nullptr || strcmp(user, config.loginUser) != 0) {
    lockout.failedAttempts++;
    if (lockout.failedAttempts >= MAX_LOGIN_ATTEMPTS) {
      lockout.lockoutUntil = millis() + LOGIN_LOCKOUT_MS;
      sysLogWarn("Login bloqueado por intentos fallidos");
    }
    return false;
  }

  if (!checkPassword(pass)) {
    lockout.failedAttempts++;
    if (lockout.failedAttempts >= MAX_LOGIN_ATTEMPTS) {
      lockout.lockoutUntil = millis() + LOGIN_LOCKOUT_MS;
      sysLogWarn("Login bloqueado por intentos fallidos");
    }
    return false;
  }

  lockout.failedAttempts = 0;
  lockout.lockoutUntil = 0;
  return true;
}

bool setPassword(const char *pass) {
  if (!isPasswordValid(pass)) {
    sysLogError("Contrasena no cumple requisitos de longitud");
    return false;
  }

  DeviceConfig config;
  if (!loadConfig(config)) {
    return false;
  }

  uint8_t saltBytes[AUTH_SALT_BYTES];
  generateRandomBytes(saltBytes, sizeof(saltBytes));
  bytesToHex(saltBytes, sizeof(saltBytes), config.loginSalt,
             sizeof(config.loginSalt));

  char payload[128];
  snprintf(payload, sizeof(payload), "%s%s", config.loginSalt, pass);

  if (!sha256Hex(payload, config.loginHash, sizeof(config.loginHash))) {
    sysLogError("Error al calcular hash de contrasena");
    return false;
  }

  config.configured = true;

  if (!saveConfig(config)) {
    sysLogError("No se pudo guardar la nueva contrasena");
    return false;
  }

  invalidateAllSessions();
  sysLogInfo("Contrasena actualizada");
  return true;
}

bool generateCsrfToken(char *out, size_t outLen) {
  if (outLen < (CSRF_TOKEN_BYTES * 2) + 1) {
    return false;
  }
  uint8_t bytes[CSRF_TOKEN_BYTES];
  generateRandomBytes(bytes, sizeof(bytes));
  bytesToHex(bytes, sizeof(bytes), out, outLen);
  return true;
}

bool createSession(char *tokenOut, size_t tokenLen, char *csrfOut,
                   size_t csrfLen) {
  if (tokenOut == nullptr || csrfOut == nullptr ||
      tokenLen < (SESSION_TOKEN_BYTES * 2) + 1 ||
      csrfLen < (CSRF_TOKEN_BYTES * 2) + 1) {
    return false;
  }

  unsigned long now = millis();
  WebSession *slot = nullptr;
  for (size_t i = 0; i < MAX_WEB_SESSIONS; ++i) {
    if (!sessions[i].active) {
      slot = &sessions[i];
      break;
    }
    if (now - sessions[i].lastActivity > SESSION_TIMEOUT_MS) {
      slot = &sessions[i];
      break;
    }
  }

  // Politica de sesion unica: expulsa la sesion anterior si esta activa.
  if (slot == nullptr && MAX_WEB_SESSIONS == 1) {
    sysLogInfo("Expulsando sesion anterior por nueva autenticacion");
    invalidateAllSessions();
    slot = &sessions[0];
  }

  if (slot == nullptr) {
    sysLogWarn("No hay slots disponibles para nueva sesion web");
    return false;
  }

  uint8_t tokenBytes[SESSION_TOKEN_BYTES];
  generateRandomBytes(tokenBytes, sizeof(tokenBytes));
  bytesToHex(tokenBytes, sizeof(tokenBytes), slot->token, sizeof(slot->token));

  if (!generateCsrfToken(slot->csrf, sizeof(slot->csrf))) {
    slot->token[0] = '\0';
    return false;
  }

  slot->createdAt = now;
  slot->lastActivity = now;
  slot->active = true;

  strncpy(tokenOut, slot->token, tokenLen - 1);
  tokenOut[tokenLen - 1] = '\0';
  strncpy(csrfOut, slot->csrf, csrfLen - 1);
  csrfOut[csrfLen - 1] = '\0';

  sysLogInfo("Sesion web creada");
  return true;
}

WebSession *getSessionByToken(const char *token) {
  if (token == nullptr || token[0] == '\0') {
    return nullptr;
  }
  for (size_t i = 0; i < MAX_WEB_SESSIONS; ++i) {
    if (sessions[i].active && strcmp(sessions[i].token, token) == 0) {
      return &sessions[i];
    }
  }
  return nullptr;
}

bool validateSession(const char *token) {
  WebSession *session = getSessionByToken(token);
  if (session == nullptr) {
    return false;
  }

  unsigned long now = millis();
  if (now - session->createdAt > SESSION_TIMEOUT_MS ||
      now - session->lastActivity > SESSION_TIMEOUT_MS) {
    session->active = false;
    return false;
  }

  session->lastActivity = now;
  return true;
}

bool validateCsrfToken(const char *token) {
  if (token == nullptr || token[0] == '\0') {
    return false;
  }
  for (size_t i = 0; i < MAX_WEB_SESSIONS; ++i) {
    if (sessions[i].active && strcmp(sessions[i].csrf, token) == 0) {
      return validateSession(sessions[i].token);
    }
  }
  return false;
}

bool invalidateSession(const char *token) {
  WebSession *session = getSessionByToken(token);
  if (session == nullptr) {
    return false;
  }
  session->active = false;
  session->token[0] = '\0';
  session->csrf[0] = '\0';
  sysLogInfo("Sesion web invalidada");
  return true;
}

void invalidateAllSessions() {
  for (size_t i = 0; i < MAX_WEB_SESSIONS; ++i) {
    sessions[i].active = false;
    sessions[i].token[0] = '\0';
    sessions[i].csrf[0] = '\0';
  }
  sysLogInfo("Todas las sesiones web invalidadas");
}
