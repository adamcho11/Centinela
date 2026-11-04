/*
  web/web_page.h
  HTML embebido: login, portal AP y panel SPA.
*/

#ifndef CENTINELA_WEB_PAGE_H
#define CENTINELA_WEB_PAGE_H

#include <Arduino.h>

const char LOGIN_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Centinela Vigía - Login</title>
  <link rel="stylesheet" href="/styles.css">
</head>
<body>
  <main class="login-container">
    <div class="card">
      <h1>Centinela Vigía</h1>
      <p class="subtitle">Inicio de sesión</p>
      <form id="login-form" method="POST" action="/login">
        <input type="hidden" name="ajax" value="1">
        <label for="username">Usuario</label>
        <input type="text" id="username" name="username" value="admin" autocomplete="username" required>
        <label for="password">Contraseña</label>
        <input type="password" id="password" name="password" autocomplete="current-password" required>
        <button type="submit">Ingresar</button>
      </form>
      <p id="error" class="error hidden">Credenciales inválidas</p>
    </div>
  </main>
  <script src="/script.js"></script>
</body>
</html>
)rawliteral";

const char APP_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Centinela Vigía - Panel</title>
  <link rel="stylesheet" href="/styles.css">
</head>
<body>
  <header class="top-bar">
    <div class="brand">Centinela Vigía</div>
    <div class="status">
      <span id="status-cam" class="badge">Cámara</span>
      <span id="status-sd" class="badge">SD</span>
      <span id="status-wifi" class="badge">Wi-Fi</span>
      <button id="logout-btn" class="btn-small">Cerrar sesión</button>
    </div>
  </header>
  <main class="app-container">
    <section class="view" id="view-home">
      <h2>Transmisión en vivo</h2>
      <div id="default-pass-banner" class="banner hidden">
        La contraseña por defecto sigue activa. Cambiala en Configuraciones.
      </div>
      <div class="stream-wrapper">
        <img id="stream" src="" alt="Stream en vivo" loading="eager">
        <div id="stream-overlay" class="overlay hidden">Pausado por inactividad</div>
      </div>
      <div class="actions">
        <button id="btn-reconnect" class="hidden">Reanudar stream</button>
      </div>
    </section>
  </main>
  <script src="/script.js"></script>
</body>
</html>
)rawliteral";

const char SETUP_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Centinela Vigía - Configuración Wi-Fi</title>
  <link rel="stylesheet" href="/styles.css">
</head>
<body>
  <main class="login-container">
    <div class="card">
      <h1>Configurar Wi-Fi</h1>
      <p class="subtitle">Selecciona tu red</p>
      <ul id="network-list"></ul>
      <form id="setup-form">
        <label for="ssid">Red Wi-Fi</label>
        <input type="text" id="ssid" name="ssid" required>
        <label for="pass">Contraseña</label>
        <input type="password" id="pass" name="pass" autocomplete="off">
        <button type="submit">Conectar</button>
      </form>
    </div>
  </main>
  <script src="/script.js"></script>
</body>
</html>
)rawliteral";

#endif // CENTINELA_WEB_PAGE_H
