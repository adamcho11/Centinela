# AGENTS.md — Notas para agentes de código

## Información general

- **Proyecto:** Centinela Vigía (cámara ESP32-CAM).
- **Lenguaje del sistema y documentación:** Español.
- **Dueño del código:** adamcho / Laboratorio de Robótica USFX.
- **Entorno:** Arduino IDE, placa "AI Thinker ESP32-CAM", frecuencia 240 MHz.

## Convenciones

- Cada módulo vive en `centinela/core/` o `centinela/web/`.
- El punto de entrada es `centinela/centinela.ino`.
- Usa `clang-format` con estilo simple (LLVM por defecto) antes de entregar código.
- No dupliques lógica: utilidades comunes van en un único lugar.
- Evita emojis en el código y documentación, salvo que el usuario lo pida.

## Flujo de trabajo git

- Rama principal de trabajo: `dev`.
- Nunca se hace push directo a `main`.
- Cada fase se desarrolla en `feature/fase-X-nombre`.
- Los commits los hacemos junto con el usuario; el agente solo sugiere mensajes.
- Tags semver (`v0.1.0`, `v0.2.0`…) sobre `dev` al cerrar fases.

## Archivos sensibles

- `centinela/secrets.h` nunca se versiona.
- Siempre existe `centinela/secrets.example.h` como plantilla.

## Tests

- Tests estáticos: `clang-format`, `cppcheck`, `arduino-cli compile`.
- Tests dinámicos: scripts `curl` y colección Postman en `tests/`.

## Contacto

Para dudas de arquitectura, consulta el SRS (`docs/SRS.md`) o pregunta a adamcho.
