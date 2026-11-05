/*
  web_server.cpp
  Servidor HTTP en puerto 80 con autenticacion, sesiones y CSRF.
*/

#include "core/web_server.h"
#include "config.h"
#include "core/auth_manager.h"
#include "core/camera_manager.h"
#include "core/log_manager.h"
#include "core/sd_manager.h"
#include "core/system_core.h"
#include "core/wifi_manager.h"
#include "web/web_page.h"
#include "web/web_scripts.h"
#include "web/web_styles.h"

#include <WebServer.h>

static WebServer server(STREAM_HTTP_PORT);
static TaskHandle_t webTaskHandle = nullptr;
static volatile bool webServerRunning = false;

// ---------------------------------------------------------------------------
// Headers de seguridad
// ---------------------------------------------------------------------------
static void sendSecurityHeaders() {
  server.sendHeader("X-Content-Type-Options", "nosniff");
  server.sendHeader("X-Frame-Options", "DENY");
  server.sendHeader("X-XSS-Protection", "1; mode=block");
  server.sendHeader("Referrer-Policy", "no-referrer");
  server.sendHeader("Permissions-Policy",
                    "camera=(), microphone=(), geolocation=()");
  server.sendHeader("Cache-Control", "no-store");
  // 'self' solo cubre el puerto 80; el stream MJPEG vive en el puerto 81,
  // por lo que img-src debe listar ese origen de forma explicita.
  String csp = "default-src 'self'; img-src 'self' http://" + getIpAddress() +
               ":81; frame-ancestors 'none'";
  server.sendHeader("Content-Security-Policy", csp);
  server.sendHeader("X-Centinela-Version", CENTINELA_VERSION_STRING);
}

// ---------------------------------------------------------------------------
// Cookie de sesion
// ---------------------------------------------------------------------------
static void setSessionCookie(const char *token) {
  String cookie =
      String(SESSION_COOKIE_NAME) + "=" + token +
      "; Path=/; HttpOnly; Max-Age=" + String(SESSION_TIMEOUT_MS / 1000);
  server.sendHeader("Set-Cookie", cookie);
}

static void clearSessionCookie() {
  String cookie =
      String(SESSION_COOKIE_NAME) + "=; Path=/; HttpOnly; Max-Age=0";
  server.sendHeader("Set-Cookie", cookie);
}

static bool getSessionCookie(String &out) {
  if (!server.hasHeader("Cookie")) {
    return false;
  }
  String cookie = server.header("Cookie");
  String prefix = String(SESSION_COOKIE_NAME) + "=";
  int pos = cookie.indexOf(prefix);
  if (pos < 0) {
    return false;
  }
  int start = pos + prefix.length();
  int end = cookie.indexOf(';', start);
  if (end < 0) {
    end = cookie.length();
  }
  out = cookie.substring(start, end);
  out.trim();
  return out.length() > 0;
}

// ---------------------------------------------------------------------------
// Autenticacion de requests
// ---------------------------------------------------------------------------
static bool isAuthenticated() {
  String token;
  if (!getSessionCookie(token)) {
    return false;
  }
  return validateSession(token.c_str());
}

static bool checkCsrfHeader() {
  if (!server.hasHeader("X-CSRF-Token")) {
    return false;
  }
  String token = server.header("X-CSRF-Token");
  return validateCsrfToken(token.c_str());
}

static bool checkCsrfQuery() {
  if (!server.hasArg("token")) {
    return false;
  }
  String token = server.arg("token");
  return validateCsrfToken(token.c_str());
}

// ---------------------------------------------------------------------------
// Helpers de respuesta
// ---------------------------------------------------------------------------
static void sendText(int code, const char *contentType, const String &body) {
  sendSecurityHeaders();
  server.send(code, contentType, body);
}

static void sendJson(int code, const String &body) {
  sendText(code, "application/json", body);
}

// ---------------------------------------------------------------------------
// Handlers
// ---------------------------------------------------------------------------
static void handleLoginGet() {
  if (isAuthenticated()) {
    sendSecurityHeaders();
    server.sendHeader("Location", "/");
    server.send(302, "text/plain", "");
    return;
  }
  sendSecurityHeaders();
  server.send(200, "text/html", LOGIN_HTML);
}

static void handleLoginPost() {
  if (server.hasArg("username") && server.hasArg("password")) {
    String user = server.arg("username");
    String pass = server.arg("password");

    if (isLoginLockedOut()) {
      sendSecurityHeaders();
      server.sendHeader("Location", "/login?error=2");
      server.send(302, "text/plain", "");
      return;
    }

    if (authenticate(user.c_str(), pass.c_str())) {
      char token[(SESSION_TOKEN_BYTES * 2) + 1];
      char csrf[(CSRF_TOKEN_BYTES * 2) + 1];
      if (createSession(token, sizeof(token), csrf, sizeof(csrf))) {
        setSessionCookie(token);
        sendSecurityHeaders();
        server.send(200, "text/html", APP_HTML);
        return;
      }
    }
  }

  sendSecurityHeaders();
  server.sendHeader("Location", "/login?error=1");
  server.send(302, "text/plain", "");
}

static void handleLogout() {
  if (!isAuthenticated()) {
    sendSecurityHeaders();
    server.send(401, "text/plain", "No autorizado");
    return;
  }
  if (!checkCsrfHeader() && !checkCsrfQuery()) {
    sendSecurityHeaders();
    server.send(403, "text/plain", "CSRF invalido");
    return;
  }

  String token;
  if (getSessionCookie(token)) {
    invalidateSession(token.c_str());
  }
  clearSessionCookie();
  sendSecurityHeaders();
  server.sendHeader("Location", "/login");
  server.send(302, "text/plain", "");
}

static void handleRoot() {
  if (!isAuthenticated()) {
    sendSecurityHeaders();
    server.sendHeader("Location", "/login");
    server.send(302, "text/plain", "");
    return;
  }

  if (isApMode()) {
    sendSecurityHeaders();
    server.send(200, "text/html", SETUP_HTML);
    return;
  }

  sendSecurityHeaders();
  server.send(200, "text/html", APP_HTML);
}

static void handleSessionInfo() {
  if (!isAuthenticated()) {
    sendSecurityHeaders();
    server.send(401, "text/plain", "No autorizado");
    return;
  }

  String token;
  if (!getSessionCookie(token)) {
    sendSecurityHeaders();
    server.send(401, "text/plain", "No autorizado");
    return;
  }

  WebSession *session = getSessionByToken(token.c_str());
  if (session == nullptr) {
    sendSecurityHeaders();
    server.send(401, "text/plain", "No autorizado");
    return;
  }

  sendJson(200, "{\"csrf\":\"" + String(session->csrf) + "\"}");
}

static void handleStyles() {
  sendSecurityHeaders();
  server.send(200, "text/css", STYLES_CSS);
}

static void handleScripts() {
  sendSecurityHeaders();
  server.send(200, "application/javascript", SCRIPTS_JS);
}

static void handleStatus() {
  if (!isAuthenticated()) {
    sendSecurityHeaders();
    server.send(401, "text/plain", "No autorizado");
    return;
  }

  String json = "{";
  json += "\"camera\":" + String(isCameraReady() ? "true" : "false") + ",";
  json += "\"sd\":" + String(isSDReady() ? "true" : "false") + ",";
  json += "\"sdLow\":" +
          String(isSDReady() && getSDFreePercent() < SD_WARN_PCT ? "true"
                                                                 : "false") +
          ",";
  json += "\"recording\":false,";
  json += "\"wifi\":" + String(isWiFiConnected() ? "true" : "false") + ",";
  json += "\"ap\":" + String(isApMode() ? "true" : "false") + ",";
  json += "\"ip\":\"" + getIpAddress() + "\",";
  json +=
      "\"defaultPass\":" + String(isDefaultPasswordActive() ? "true" : "false");
  json += "}";
  sendJson(200, json);
}

static void handleScan() {
  if (!isAuthenticated() && !isApMode()) {
    sendSecurityHeaders();
    server.send(401, "text/plain", "No autorizado");
    return;
  }

  String json;
  if (scanWiFiNetworks(json)) {
    sendJson(200, json);
  } else {
    sendJson(500, "{\"error\":\"escaneo fallido\"}");
  }
}

static void handleConnect() {
  if (!isAuthenticated() && !isApMode()) {
    sendSecurityHeaders();
    server.send(401, "text/plain", "No autorizado");
    return;
  }
  if (!checkCsrfHeader() && !checkCsrfQuery()) {
    sendSecurityHeaders();
    server.send(403, "text/plain", "CSRF invalido");
    return;
  }

  if (!server.hasArg("ssid")) {
    sendJson(400, "{\"error\":\"SSID requerido\"}");
    return;
  }

  String ssid = server.arg("ssid");
  String pass = server.hasArg("pass") ? server.arg("pass") : "";

  if (connectAndSaveWiFi(ssid.c_str(), pass.c_str())) {
    sendJson(200, "{\"success\":true}");
    delay(500);
    restartDevice();
  } else {
    sendJson(400, "{\"error\":\"no se pudo conectar\"}");
  }
}

static void handleNotFound() {
  sendSecurityHeaders();
  server.send(404, "text/plain", "Not found");
}

// ---------------------------------------------------------------------------
// API publica
// ---------------------------------------------------------------------------
bool initWebServer() {
  if (webServerRunning) {
    return true;
  }

  // WebServer de Arduino-ESP32 solo expone los headers registrados aqui.
  // Sin esto, server.header("Cookie") siempre devuelve vacio y la
  // autenticacion por cookie falla en todos los endpoints.
  const char *headerKeys[] = {"Cookie", "X-CSRF-Token",     "Origin",
                              "Host",   "X-Requested-With", "Accept"};
  server.collectHeaders(headerKeys, sizeof(headerKeys) / sizeof(headerKeys[0]));

  server.on("/login", HTTP_GET, handleLoginGet);
  server.on("/login", HTTP_POST, handleLoginPost);
  server.on("/logout", HTTP_POST, handleLogout);
  server.on("/api/session", HTTP_GET, handleSessionInfo);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.on("/api/connect", HTTP_POST, handleConnect);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/styles.css", HTTP_GET, handleStyles);
  server.on("/script.js", HTTP_GET, handleScripts);
  server.on("/", HTTP_GET, handleRoot);
  server.onNotFound(handleNotFound);

  server.begin();
  webServerRunning = true;

  BaseType_t result = xTaskCreatePinnedToCore(webServerTask, "web_server", 8192,
                                              nullptr, 1, &webTaskHandle, 1);
  if (result != pdPASS) {
    sysLogError("No se pudo crear tarea del servidor web");
    webServerRunning = false;
    return false;
  }

  sysLogf(LogLevel::INFO, "Servidor web iniciado en puerto %d",
          STREAM_HTTP_PORT);
  return true;
}

void webServerTask(void *parameter) {
  (void)parameter;
  registerTaskForWatchdog();
  while (webServerRunning) {
    feedWatchdog();
    server.handleClient();
    delay(2);
  }
  unregisterTaskFromWatchdog();
  vTaskDelete(nullptr);
}

void webServerLoop() {
  if (webServerRunning) {
    server.handleClient();
  }
}
