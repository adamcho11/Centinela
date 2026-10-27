/*
  core/wifi_manager.h
  Gestion de Wi-Fi: STA, AP, scan, mDNS y NTP.
*/

#ifndef CENTINELA_WIFI_MANAGER_H
#define CENTINELA_WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>

enum class WiFiMode { NONE, STA, AP, AP_STA };

// Inicializa Wi-Fi: intenta STA con credenciales de NVS o secrets,
// y si falla levanta un punto de acceso.
bool initWiFi();

// Tarea periodica de mantenimiento: reconexion, watchdog, etc.
void loopWiFi();

// Indica si hay conexion STA activa.
bool isWiFiConnected();

// Devuelve la IP actual como cadena.
String getIpAddress();

// Devuelve el modo actual.
WiFiMode getCurrentWiFiMode();

// Devuelve true si estamos en modo AP.
bool isApMode();

// Obtiene los ultimos 4 caracteres hexadecimales de la MAC.
void getMacSuffix(char *out, size_t outLen);

// Construye el SSID del AP: Centinela-XXXX.
void getApSsid(char *out, size_t outLen);

// Escanea redes Wi-Fi y devuelve un JSON con resultados.
bool scanWiFiNetworks(String &jsonOutput);

// Conecta a una red y guarda las credenciales en NVS.
bool connectAndSaveWiFi(const char *ssid, const char *pass);

// Inicializa mDNS (centinela.local).
bool initMDNS();

// Sincroniza la hora por NTP (UTC-4).
bool initNTP();

// Indica si la hora es valida.
bool isTimeValid();

// Obtiene la fecha/hora actual formateada.
void getFormattedTime(char *out, size_t outLen);

#endif // CENTINELA_WIFI_MANAGER_H
