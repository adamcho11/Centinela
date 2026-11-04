/*
  stream_manager.cpp
  Implementacion del servidor MJPEG en puerto 81.
  Arquitectura asincrona: productor de frames en Core 0,
  aceptador y clientes de streaming en Core 1.
*/

#include "core/stream_manager.h"
#include "config.h"
#include "core/auth_manager.h"
#include "core/camera_manager.h"
#include "core/log_manager.h"
#include "core/system_core.h"

#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiServer.h>

// ---------------------------------------------------------------------------
// Buffer compartido de frame
// ---------------------------------------------------------------------------
struct SharedFrame {
  SemaphoreHandle_t mutex;
  uint8_t *data;
  size_t len;
  uint32_t seq;
  bool ready;
};

static SharedFrame sharedFrame = {nullptr, nullptr, 0, 0, false};

// ---------------------------------------------------------------------------
// Clientes de streaming
// ---------------------------------------------------------------------------
struct StreamClient {
  WiFiClient client;
  TaskHandle_t task;
  bool active;
  uint32_t lastSeq;
};

static StreamClient streamClients[MAX_STREAM_CLIENTS];
static SemaphoreHandle_t clientsMutex = nullptr;

// ---------------------------------------------------------------------------
// Estado del servidor
// ---------------------------------------------------------------------------
static WiFiServer *streamServer = nullptr;
static TaskHandle_t acceptTaskHandle = nullptr;
static TaskHandle_t producerTaskHandle = nullptr;
static volatile bool streamPaused = false;
static volatile bool managerRunning = false;

// ---------------------------------------------------------------------------
// Helpers HTTP
// ---------------------------------------------------------------------------
static bool readLine(WiFiClient &client, char *buffer, size_t maxLen,
                     unsigned long timeoutMs) {
  size_t i = 0;
  unsigned long start = millis();
  while (client.connected() && (millis() - start) < timeoutMs) {
    feedWatchdog();
    if (!client.available()) {
      delay(1);
      continue;
    }
    char c = client.read();
    if (c == '\n') {
      if (i > 0 && buffer[i - 1] == '\r') {
        buffer[i - 1] = '\0';
      } else {
        buffer[i] = '\0';
      }
      return true;
    }
    if (i < maxLen - 1) {
      buffer[i++] = c;
    }
  }
  buffer[i] = '\0';
  return i > 0;
}

static bool findHeaderValue(const char *line, const char *headerName, char *out,
                            size_t outLen) {
  size_t nameLen = strlen(headerName);
  if (strncasecmp(line, headerName, nameLen) != 0) {
    return false;
  }
  const char *value = strchr(line, ':');
  if (value == nullptr) {
    return false;
  }
  value++;
  while (*value == ' ' || *value == '\t') {
    value++;
  }
  strncpy(out, value, outLen - 1);
  out[outLen - 1] = '\0';
  return true;
}

static bool extractCookieSession(const char *cookieHeader, char *out,
                                 size_t outLen) {
  if (cookieHeader == nullptr || cookieHeader[0] == '\0') {
    return false;
  }
  const char *pos = strstr(cookieHeader, SESSION_COOKIE_NAME "=");
  if (pos == nullptr) {
    return false;
  }
  pos += strlen(SESSION_COOKIE_NAME "=");
  size_t i = 0;
  while (pos[i] != '\0' && pos[i] != ';' && pos[i] != ' ' && i < outLen - 1) {
    out[i] = pos[i];
    i++;
  }
  out[i] = '\0';
  return i > 0;
}

static bool parseUrlToken(const char *requestLine, char *out, size_t outLen) {
  const char *token = strstr(requestLine, "token=");
  if (token == nullptr) {
    return false;
  }
  token += 6;
  size_t i = 0;
  while (token[i] != '\0' && token[i] != ' ' && token[i] != '&' &&
         i < outLen - 1) {
    out[i] = token[i];
    i++;
  }
  out[i] = '\0';
  return i > 0;
}

// ---------------------------------------------------------------------------
// Autenticacion del stream
// ---------------------------------------------------------------------------
static bool authenticateStreamClient(WiFiClient &client) {
  char requestLine[128];
  if (!readLine(client, requestLine, sizeof(requestLine), 2000)) {
    return false;
  }

  char cookieHeader[256] = {0};
  char line[256];
  bool endOfHeaders = false;

  while (client.connected() && !endOfHeaders) {
    feedWatchdog();
    if (!readLine(client, line, sizeof(line), 1000)) {
      break;
    }
    if (line[0] == '\0') {
      endOfHeaders = true;
      break;
    }
    char value[256];
    if (findHeaderValue(line, "Cookie", value, sizeof(value))) {
      strncpy(cookieHeader, value, sizeof(cookieHeader) - 1);
      cookieHeader[sizeof(cookieHeader) - 1] = '\0';
    }
  }

  char sessionToken[64] = {0};
  if (extractCookieSession(cookieHeader, sessionToken, sizeof(sessionToken))) {
    if (validateSession(sessionToken)) {
      return true;
    }
  }

  char urlToken[64] = {0};
  if (parseUrlToken(requestLine, urlToken, sizeof(urlToken))) {
    if (validateCsrfToken(urlToken)) {
      return true;
    }
  }

  return false;
}

// ---------------------------------------------------------------------------
// Envio MJPEG a un cliente
// ---------------------------------------------------------------------------
static void sendStreamHeaders(WiFiClient &client) {
  client.print("HTTP/1.1 200 OK\r\n");
  client.print(
      "Content-Type: multipart/x-mixed-replace; boundary=" PART_BOUNDARY
      "\r\n");
  client.print("Cache-Control: no-store\r\n");
  client.print("X-Content-Type-Options: nosniff\r\n");
  client.print("\r\n");
}

static bool sendFrameToClient(WiFiClient &client, uint32_t seq, size_t len,
                              const uint8_t *data) {
  client.print("--" PART_BOUNDARY "\r\n");
  client.print("Content-Type: image/jpeg\r\n");
  client.print("Content-Length: ");
  client.print(String(len));
  client.print("\r\n\r\n");
  size_t sent = client.write(data, len);
  client.print("\r\n");
  return sent == len;
}

// ---------------------------------------------------------------------------
// Tarea de cliente de streaming
// ---------------------------------------------------------------------------
static void streamClientTask(void *parameter) {
  registerTaskForWatchdog();

  int slotIndex = reinterpret_cast<intptr_t>(parameter);
  if (slotIndex < 0 || slotIndex >= MAX_STREAM_CLIENTS) {
    unregisterTaskFromWatchdog();
    vTaskDelete(nullptr);
    return;
  }

  StreamClient *sc = &streamClients[slotIndex];
  sysLogf(LogLevel::INFO, "Cliente de stream %d conectado", slotIndex);

  sendStreamHeaders(sc->client);

  while (sc->active && sc->client.connected()) {
    feedWatchdog();

    if (streamPaused) {
      delay(100);
      continue;
    }

    bool hasNewFrame = false;
    uint32_t currentSeq = 0;
    size_t currentLen = 0;
    uint8_t *frameData = nullptr;

    if (xSemaphoreTake(sharedFrame.mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
      if (sharedFrame.ready && sharedFrame.seq != sc->lastSeq) {
        hasNewFrame = true;
        currentSeq = sharedFrame.seq;
        currentLen = sharedFrame.len;
        if (currentLen > 0 && currentLen <= MAX_FRAME_SIZE) {
          frameData = static_cast<uint8_t *>(malloc(currentLen));
          if (frameData != nullptr) {
            memcpy(frameData, sharedFrame.data, currentLen);
          } else {
            hasNewFrame = false;
            sysLogError("No hay memoria para copiar frame al cliente");
          }
        } else {
          hasNewFrame = false;
        }
      }
      xSemaphoreGive(sharedFrame.mutex);
    }

    if (hasNewFrame && frameData != nullptr) {
      if (!sendFrameToClient(sc->client, currentSeq, currentLen, frameData)) {
        free(frameData);
        break;
      }
      sc->lastSeq = currentSeq;
      free(frameData);
    }

    delay(5);
  }

  if (sc->client.connected()) {
    sc->client.stop();
  }
  sc->active = false;
  sc->task = nullptr;

  sysLogf(LogLevel::INFO, "Cliente de stream %d desconectado", slotIndex);
  unregisterTaskFromWatchdog();
  vTaskDelete(nullptr);
}

// ---------------------------------------------------------------------------
// Tarea aceptadora de conexiones
// ---------------------------------------------------------------------------
void streamAcceptTask(void *parameter) {
  (void)parameter;
  registerTaskForWatchdog();

  while (managerRunning) {
    feedWatchdog();

    if (streamServer == nullptr) {
      delay(100);
      continue;
    }

    WiFiClient client = streamServer->available();
    if (!client) {
      delay(10);
      continue;
    }

    sysLogInfo("Nueva conexion de stream recibida");

    if (!authenticateStreamClient(client)) {
      client.print("HTTP/1.1 401 Unauthorized\r\n");
      client.print("Content-Length: 0\r\n");
      client.print("\r\n");
      client.stop();
      sysLogWarn("Conexion de stream rechazada por autenticacion");
      continue;
    }

    int slotIndex = -1;
    if (xSemaphoreTake(clientsMutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
      for (int i = 0; i < MAX_STREAM_CLIENTS; ++i) {
        if (!streamClients[i].active) {
          slotIndex = i;
          streamClients[i].client = client;
          streamClients[i].active = true;
          streamClients[i].lastSeq = 0;
          streamClients[i].task = nullptr;
          break;
        }
      }
      xSemaphoreGive(clientsMutex);
    }

    if (slotIndex < 0) {
      client.print("HTTP/1.1 503 Service Unavailable\r\n");
      client.print("Content-Length: 0\r\n");
      client.print("\r\n");
      client.stop();
      sysLogWarn("Conexion de stream rechazada: limite de clientes alcanzado");
      continue;
    }

    BaseType_t result =
        xTaskCreatePinnedToCore(streamClientTask, "stream_client", 4096,
                                reinterpret_cast<void *>(slotIndex), 1,
                                &streamClients[slotIndex].task, 1);
    if (result != pdPASS) {
      streamClients[slotIndex].active = false;
      streamClients[slotIndex].client.stop();
      sysLogError("No se pudo crear tarea para cliente de stream");
    }
  }

  unregisterTaskFromWatchdog();
  vTaskDelete(nullptr);
}

// ---------------------------------------------------------------------------
// Tarea productora de frames
// ---------------------------------------------------------------------------
void cameraProducerTask(void *parameter) {
  (void)parameter;
  registerTaskForWatchdog();

  while (managerRunning) {
    feedWatchdog();

    if (streamPaused || !isCameraReady()) {
      delay(100);
      continue;
    }

    camera_fb_t *fb = nullptr;
    if (!captureFrame(&fb)) {
      delay(100);
      continue;
    }

    if (fb->len > MAX_FRAME_SIZE) {
      sysLogWarn("Frame demasiado grande, descartado");
      freeFrame(fb);
      continue;
    }

    if (xSemaphoreTake(sharedFrame.mutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
      if (sharedFrame.data != nullptr && fb->len <= MAX_FRAME_SIZE) {
        memcpy(sharedFrame.data, fb->buf, fb->len);
        sharedFrame.len = fb->len;
        sharedFrame.seq++;
        sharedFrame.ready = true;
      }
      xSemaphoreGive(sharedFrame.mutex);
    } else {
      sysLogWarn("No se pudo adquirir mutex para actualizar frame");
    }

    freeFrame(fb);

    // Limita la tasa de captura segun FPS configurado.
    uint32_t frameDelayMs = (MAX_FPS > 0) ? (1000 / MAX_FPS) : 33;
    delay(frameDelayMs);
  }

  unregisterTaskFromWatchdog();
  vTaskDelete(nullptr);
}

// ---------------------------------------------------------------------------
// API publica
// ---------------------------------------------------------------------------
bool initStreamManager() {
  if (managerRunning) {
    return true;
  }

  for (int i = 0; i < MAX_STREAM_CLIENTS; ++i) {
    streamClients[i].active = false;
    streamClients[i].task = nullptr;
    streamClients[i].lastSeq = 0;
  }

  sharedFrame.mutex = xSemaphoreCreateMutex();
  if (sharedFrame.mutex == nullptr) {
    sysLogError("No se pudo crear mutex para frame compartido");
    return false;
  }

  sharedFrame.data = static_cast<uint8_t *>(
      heap_caps_malloc(MAX_FRAME_SIZE, MALLOC_CAP_SPIRAM));
  if (sharedFrame.data == nullptr) {
    sharedFrame.data = static_cast<uint8_t *>(malloc(MAX_FRAME_SIZE));
    if (sharedFrame.data == nullptr) {
      sysLogError("No se pudo reservar buffer de frame compartido");
      vSemaphoreDelete(sharedFrame.mutex);
      sharedFrame.mutex = nullptr;
      return false;
    }
    sysLogWarn("Buffer de frame compartido en DRAM (PSRAM no disponible)");
  } else {
    sysLogInfo("Buffer de frame compartido en PSRAM");
  }
  sharedFrame.len = 0;
  sharedFrame.seq = 0;
  sharedFrame.ready = false;

  clientsMutex = xSemaphoreCreateMutex();
  if (clientsMutex == nullptr) {
    sysLogError("No se pudo crear mutex para clientes de stream");
    free(sharedFrame.data);
    sharedFrame.data = nullptr;
    vSemaphoreDelete(sharedFrame.mutex);
    sharedFrame.mutex = nullptr;
    return false;
  }

  streamServer = new WiFiServer(STREAM_PORT);
  streamServer->begin();
  managerRunning = true;

  BaseType_t result =
      xTaskCreatePinnedToCore(streamAcceptTask, "stream_accept", 4096, nullptr,
                              2, &acceptTaskHandle, 1);
  if (result != pdPASS) {
    sysLogError("No se pudo crear tarea aceptadora de stream");
    managerRunning = false;
    delete streamServer;
    streamServer = nullptr;
    free(sharedFrame.data);
    sharedFrame.data = nullptr;
    vSemaphoreDelete(clientsMutex);
    clientsMutex = nullptr;
    vSemaphoreDelete(sharedFrame.mutex);
    sharedFrame.mutex = nullptr;
    return false;
  }

  result = xTaskCreatePinnedToCore(cameraProducerTask, "stream_producer", 4096,
                                   nullptr, 3, &producerTaskHandle, 0);
  if (result != pdPASS) {
    sysLogError("No se pudo crear tarea productora de stream");
    managerRunning = false;
    if (acceptTaskHandle != nullptr) {
      vTaskDelete(acceptTaskHandle);
      acceptTaskHandle = nullptr;
    }
    delete streamServer;
    streamServer = nullptr;
    free(sharedFrame.data);
    sharedFrame.data = nullptr;
    vSemaphoreDelete(clientsMutex);
    clientsMutex = nullptr;
    vSemaphoreDelete(sharedFrame.mutex);
    sharedFrame.mutex = nullptr;
    return false;
  }

  sysLogf(LogLevel::INFO, "Servidor de stream iniciado en puerto %d",
          STREAM_PORT);
  return true;
}

void setStreamPaused(bool paused) { streamPaused = paused; }

bool isStreamPaused() { return streamPaused; }

uint8_t getStreamClientCount() {
  uint8_t count = 0;
  if (xSemaphoreTake(clientsMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    for (int i = 0; i < MAX_STREAM_CLIENTS; ++i) {
      if (streamClients[i].active) {
        count++;
      }
    }
    xSemaphoreGive(clientsMutex);
  }
  return count;
}
