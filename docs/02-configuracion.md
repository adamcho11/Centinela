# Configuración

## Archivo `secrets.h`

`centinela/secrets.h` contiene credenciales y valores sensibles. **No se versiona**.

Para crearlo:

```bash
cp centinela/secrets.example.h centinela/secrets.h
```

Edita las siguientes variables:

| Variable | Descripción |
|---|---|
| `OTA_PASSWORD` | Contraseña para actualizaciones OTA (mínimo 16 caracteres). |
| `DEFAULT_WIFI_SSID` | Red Wi-Fi por defecto (opcional). |
| `DEFAULT_WIFI_PASS` | Contraseña de la red por defecto (opcional). |

Deja `DEFAULT_WIFI_SSID` vacío para forzar el portal AP en el primer arranque.

## Parámetros almacenados en NVS

| Clave | Tipo | Rango | Descripción |
|---|---|---|---|
| `login_user` | string | no vacío | Usuario de acceso web. |
| `login_salt` | string | — | Salt para el hash de contraseña. |
| `login_hash` | string | — | Hash SHA-256 de la contraseña. |
| `wifi_ssid` | string | ≤ 32 chars | Red Wi-Fi guardada. |
| `wifi_pass` | string | ≤ 63 chars | Contraseña Wi-Fi guardada. |
| `duration` | uint16 | 5–300 s | Duración máxima de clip. |
| `min_duration` | uint16 | 1–máx | Duración mínima por detección. |
| `fps` | uint8 | 1–30 | FPS de grabación. |
| `quality` | uint8 | 4–63 | Calidad JPEG. |
| `resolution` | uint8 | 0–5 | Resolución (CIF, VGA, SVGA, XGA, SXGA, UXGA). |
| `configured` | bool | — | Indica si ya se configuró el dispositivo. |

## Restablecer configuración de fábrica

Desde el código se puede llamar a:

```cpp
DeviceConfig config;
loadConfig(config);
resetConfig(config);
```

Esto dejará usuario `admin`, contraseña por defecto y configuración de grabación inicial.
