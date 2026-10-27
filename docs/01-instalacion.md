# Instalación

## 1. Requisitos previos

- Arduino IDE 2.x o superior.
- Soporte para ESP32 instalado en el Board Manager:
  - URL: `https://dl.espressif.com/dl/package_esp32_index.json`
- Placa seleccionada: **AI Thinker ESP32-CAM**.
- Frecuencia de CPU: **240 MHz**.
- Partition Scheme: **Huge APP** o similar que deje espacio para OTA.

## 2. Preparar credenciales

```bash
cp centinela/secrets.example.h centinela/secrets.h
```

Edita `centinela/secrets.h` con tus credenciales. Nunca subas este archivo a git.

## 3. Conexión del hardware

| Señal | Pin ESP32-CAM |
|---|---|
| PIR | GPIO 13 |
| LED indicador | GPIO 33 |
| Tarjeta SD | Slot interno (SD_MMC 1-bit) |

Asegúrate de usar una fuente de 5 V con al menos 2 A.

## 4. Subir el firmware

1. Abre `centinela/centinela.ino` en Arduino IDE.
2. Conecta el programador USB-TTL a los pines U0TXD/U0RXD/GND.
3. Puentea GPIO 0 a GND para entrar en modo descarga.
4. Selecciona el puerto COM correcto.
5. Presiona **Subir**.
6. Retira el puente GPIO 0–GND y reinicia.

## 5. Primer arranque

Si no hay credenciales Wi-Fi válidas, el dispositivo levanta el AP:

```text
SSID: Centinela-XXXX
Contraseña: Centinela-XXXX
```

Conéctate y accede a `http://192.168.4.1` para configurar la red.

Si ya hay red configurada, accede a `http://centinela.local`.

## 6. Credenciales por defecto

- **Usuario:** `admin`
- **Contraseña:** `centinela-<últimos 4 hex de la MAC>`

Cambia la contraseña en la primera sesión.
