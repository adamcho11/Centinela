# Centinela Vigía

Cámara de seguridad autónoma basada en **ESP32-CAM (AI Thinker)**.

- Detección de movimiento por sensor PIR.
- Grabación de clips AVI/MJPEG en tarjeta microSD.
- Streaming MJPEG en vivo por red local.
- Panel web SPA para visualización, gestión y configuración.
- Portal Wi-Fi cautivo para aprovisionamiento.
- Actualización de firmware por OTA.

> Proyecto del **Laboratorio de Robótica USFX**. Desarrollador: **adamcho**.

## Estructura del repositorio

```text
Centinela-Cam/
├── centinela/          ← Sketch de Arduino IDE
│   ├── centinela.ino   ← Punto de entrada
│   ├── config.h        ← Constantes y límites
│   ├── secrets.example.h
│   ├── core/           ← Módulos C++
│   └── web/            ← Interfaz web embebida
├── docs/               ← Documentación
├── tests/              ← Pruebas (curl, Postman, scripts)
├── README.md
└── AGENTS.md
```

## Requisitos de hardware

- Placa **AI Thinker ESP32-CAM**.
- Sensor PIR conectado a **GPIO 13**.
- LED indicador en **GPIO 33**.
- Tarjeta microSD **FAT32**.
- Fuente de alimentación **5 V ≥ 2 A**.

## Requisitos de software

- [Arduino IDE](https://www.arduino.cc/en/software) configurado para ESP32.
- Placa seleccionada: **"AI Thinker ESP32-CAM"** a 240 MHz.
- `arduino-cli` (opcional, para tests estáticos).
- `clang-format` y `cppcheck` (opcional, para análisis estático).

## Instalación rápida

1. Clona el repositorio y cambia a la rama `dev`.
2. Copia `centinela/secrets.example.h` a `centinela/secrets.h` y ajusta tus credenciales.
3. Abre `centinela/centinela.ino` en Arduino IDE.
4. Selecciona la placa **AI Thinker ESP32-CAM** y el puerto correcto.
5. Compila y sube el firmware.
6. Conecta a la red `Centinela-XXXX` si no hay Wi-Fi configurado, o accede a `http://centinela.local`.

Para más detalles consulta la carpeta [`docs/`](docs/).

## Licencia

Uso interno del Laboratorio de Robótica USFX.
