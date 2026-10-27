/*
  secrets.example.h
  Plantilla de credenciales y configuracion sensible.
  Copia este archivo a secrets.h y ajusta los valores.
  NUNCA subas secrets.h a git.
*/

#ifndef CENTINELA_SECRETS_H
#define CENTINELA_SECRETS_H

#define CENTINELA_SECRETS_CONFIGURED 1

// Contrasena para actualizaciones OTA (minimo 16 caracteres).
#define OTA_PASSWORD "CentinelaOTA-2026!"

// Credenciales Wi-Fi por defecto.
// Deja SSID vacio para forzar el portal AP en el primer arranque.
#define DEFAULT_WIFI_SSID ""
#define DEFAULT_WIFI_PASS ""

#endif // CENTINELA_SECRETS_H
