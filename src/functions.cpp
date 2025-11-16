#include "functions.h"
#include "web_page.h"
#include "wifi_portal.h"
#include <ArduinoJson.h> 
#include <WiFi.h>
#include <DNSServer.h>
#include <esp_system.h>  // Para esp_reset_reason()
#include <esp_err.h>
#include "driver/temp_sensor.h"
// --- Variables globales ---
LogLevel currentLogLevel = LOG_INFO;
DHT dht(DHT_PIN, DHT_TYPE);
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");
Preferences preferences;
SensorData dataBuffer[BUFFER_SIZE];
volatile int bufferIndex = 0;

unsigned long lastReadTime = 0;
unsigned long lastWiFiCheck = 0;
unsigned long lastCpuCalcTime = 0;

volatile uint64_t idleCounter = 0;
uint64_t lastIdleCounter = 0;
float cpuUsage = 0.0;
float maxIdleCountPerSec = 0;
portMUX_TYPE idleCounterMux = portMUX_INITIALIZER_UNLOCKED;
// NUEVO: Variables para CPU Core 0
volatile uint64_t idleCounter0 = 0;
uint64_t lastIdleCounter0 = 0;
float cpuUsage0 = 0.0;
float maxIdleCountPerSec0 = 0;

char wifi_ssid[32] = "";
char wifi_password[64] = "";


// --- Logging ---
void logMsg(LogLevel level, const char* tag, const String& msg) {
  if (level < currentLogLevel) return;
  const char* levelStr[] = {"DEBUG", "INFO", "WARN", "ERROR"};
  Serial.printf("[%s] (%s): %s\n", levelStr[level], tag, msg.c_str());
}

// --- Watchdog ---


void setupWatchdog() {
    // API compatible con Core 2.x.x (ESP-IDF 4.4)
    if (esp_task_wdt_status(NULL) != ESP_OK) {
        esp_task_wdt_init(WDT_TIMEOUT_SEC, true); // (timeout_sec, panic_on_timeout)
        esp_task_wdt_add(NULL); // Añadir la tarea actual (loop)
        LOG_I("WDT", "Watchdog configurado correctamente");
    } else {
        LOG_W("WDT", "Watchdog ya estaba activo, se mantiene configuración previa");
    }
}
// --- WiFi ---
bool cargarCredenciales() {
  preferences.begin("wifi", true);
  String ssid = preferences.getString("ssid", "");
  String pass = preferences.getString("pass", "");
  preferences.end();
  if (ssid.isEmpty()) return false;
  ssid.toCharArray(wifi_ssid, sizeof(wifi_ssid));
  pass.toCharArray(wifi_password, sizeof(wifi_password));
  return true;
}

void guardarCredenciales(const char* ssid, const char* password) {
  preferences.begin("wifi", false);
  preferences.putString("ssid", ssid);
  preferences.putString("pass", password);
  preferences.end();
  LOG_I("WiFi", "Credenciales guardadas");
}

bool conectarWiFi() {
  LOG_I("WiFi", "Conectando a " + String(wifi_ssid));
  WiFi.mode(WIFI_STA);
  WiFi.begin(wifi_ssid, wifi_password);

  unsigned long startAttemptTime = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 15000) {
    delay(500);
    Serial.print(".");
    esp_task_wdt_reset();
  }

  if (WiFi.status() == WL_CONNECTED) {
    LOG_I("WiFi", "Conectado exitosamente a " + String(wifi_ssid));
    LOG_I("WiFi", "IP: " + WiFi.localIP().toString());
    LOG_I("WiFi", "RSSI: " + String(WiFi.RSSI()) + " dBm");
    return true;
  } else {
    LOG_E("WiFi", "No se pudo conectar al WiFi");
    return false;
  }
}

// En functions.cpp
void verificarWiFi() {
  if (millis() - lastWiFiCheck < WIFI_RECONNECT_INTERVAL) return;
  lastWiFiCheck = millis();

  // if (!apMode && WiFi.status() != WL_CONNECTED) { // <-- LÍNEA ANTIGUA
  if (WiFi.status() != WL_CONNECTED) { // <-- LÍNEA NUEVA
    LOG_W("WiFi", "Reconectando WiFi...");
    if (!conectarWiFi()) {
      LOG_E("WiFi", "Reconexión falló. Reiniciando para activar portal...");
      delay(1000);
      ESP.restart(); // <-- Reinicia. No llames a setupAPMode()
    }
  }
}

void escanearRedesYEnviar(AsyncWebServerRequest *request) {
  LOG_I("WiFi", "Escaneando redes...");
  
  // Limpiar escaneos anteriores
  WiFi.scanDelete();
  
  // Iniciar escaneo asíncrono (no bloqueante)
  int n = WiFi.scanNetworks(false, true); // async=true, hidden=false
  
  // Esperar un poco para que el escaneo comience
  delay(100);
  
  // Esperar hasta que termine el escaneo (máximo 15 segundos)
  unsigned long startTime = millis();
  while (WiFi.scanComplete() < 0 && (millis() - startTime < 15000)) {
    delay(100);
    esp_task_wdt_reset(); // Alimentar watchdog durante la espera
  }
  
  n = WiFi.scanComplete();
  
  if (n < 0) {
    LOG_E("WiFi", "Error en el escaneo de redes");
    request->send(500, "application/json", "{\"error\":\"Escaneo falló\"}");
    WiFi.scanDelete();
    return;
  }
  
  if (n == 0) {
    LOG_W("WiFi", "No se encontraron redes");
    request->send(200, "application/json", "[]");
    WiFi.scanDelete();
    return;
  }

  LOG_I("WiFi", "Encontradas " + String(n) + " redes");

  // Usar StaticJsonDocument con tamaño suficiente
  StaticJsonDocument<4096> doc;
  JsonArray arr = doc.to<JsonArray>();

  for (int i = 0; i < n; ++i) {
    JsonObject net = arr.createNestedObject();
    String ssid = WiFi.SSID(i);
    net["ssid"] = ssid;
    net["rssi"] = WiFi.RSSI(i);
    net["open"] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
  }

  String json;
  serializeJson(doc, json);
  request->send(200, "application/json", json);
  WiFi.scanDelete();
  LOG_I("WiFi", "Escaneo completado y enviado");
}

// --- OTA ---
void setupOTA() {
  ArduinoOTA.setHostname("ESP32-Monitor");
  ArduinoOTA.onStart([]() { LOG_I("OTA", "Inicio de actualización"); });
  ArduinoOTA.onEnd([]() { LOG_I("OTA", "Actualización completa"); });
  ArduinoOTA.begin();
  LOG_I("OTA", "OTA listo");
}

// --- Sensores ---
void setupSensors() {
  dht.begin();
  analogReadResolution(12);
  LOG_I("Sensors", "Sensores inicializados");
}

void setupTempSensor() {
#if TEMP_SENSOR_DISPONIBLE
  LOG_I("Sensors", "Iniciando sensor de temp. interna...");
  temp_sensor_config_t temp_sensor = TSENS_CONFIG_DEFAULT();
  temp_sensor_set_config(temp_sensor);
  temp_sensor_start();
#else
  LOG_W("Sensors", "Sensor de temp. interna no disponible en este chip.");
#endif
}

bool leerDHTConReintentos(float &temp, float &hum, uint8_t &retries) {
  for (uint8_t i = 0; i < DHT_READ_RETRIES; i++) {
    temp = dht.readTemperature();
    hum  = dht.readHumidity();
    if (!isnan(temp) && !isnan(hum)) {
      retries = i;
      return true;
    }
    delay(DHT_RETRY_DELAY_MS);
  }
  return false;
}

SensorData tomarLecturaCompleta() {
  SensorData data = {};
  unsigned long start;
  static unsigned long lastRSSICheck = 0;
  static int16_t cachedRSSI = 0;

  data.timestamp = millis();
  data.ram_free = ESP.getFreeHeap();
  data.ram_min_free = ESP.getMinFreeHeap();

  data.cpu_temp = getEsp32TemperatureSafe();
  data.cpu_usage = cpuUsage;
  data.cpu_usage_0 = cpuUsage0;

  // Cachear RSSI (solo actualizar cada 5 segundos para ahorrar CPU)
  if (millis() - lastRSSICheck >= 5000) {
    cachedRSSI = WiFi.RSSI();
    lastRSSICheck = millis();
  }
  data.wifi_rssi = cachedRSSI;

  start = micros();
  float t, h;
  uint8_t retries = 0;
  bool ok = leerDHTConReintentos(t, h, retries);
  data.lat_dht = micros() - start;
  data.dht_temp = ok ? t : -999;
  data.dht_hum = ok ? h : -999;
  data.dht_retries = retries;

  start = micros();
  data.mq135_raw = analogRead(MQ135_PIN);
  data.lat_mq135 = micros() - start;

  start = micros();
  data.guva_raw = analogRead(UV_PIN);
  data.lat_guva = micros() - start;

  data.data_valid = ok;
  return data;
}

// --- CPU Monitor ---
void IRAM_ATTR idleTask(void *pvParameters) {
  for (;;) {
    portENTER_CRITICAL_ISR(&idleCounterMux);
    idleCounter++;
    portEXIT_CRITICAL_ISR(&idleCounterMux);
  }
}

void IRAM_ATTR idleTask0(void *pvParameters) {
  for (;;) {
    portENTER_CRITICAL_ISR(&idleCounterMux);
    idleCounter0++;
    portEXIT_CRITICAL_ISR(&idleCounterMux);
  }
}
// --- CPU Monitor Setup ---
void setupCpuMonitor() {
    TaskHandle_t idleTaskHandle = NULL;
    TaskHandle_t idleTask0Handle = NULL;
    
    // 1. Crear las tareas para el monitoreo de CPU y guardar los handles
    xTaskCreatePinnedToCore(idleTask, "IdleTask", 2048, NULL, 1, &idleTaskHandle, CPU_CORE_APP);
    xTaskCreatePinnedToCore(idleTask0, "IdleTask0", 2048, NULL, 1, &idleTask0Handle, CPU_CORE_SYS);
    
    // 2. Pequeño delay para asegurar que las tareas se hayan iniciado
    vTaskDelay(10 / portTICK_PERIOD_MS);
    
    // 3. CRÍTICO: Excluir las tareas de medición de la vigilancia del WDT.
    // Si no se eliminan, el WDT las reiniciará porque nunca ejecutan esp_task_wdt_reset().
    
    if (idleTaskHandle != NULL) {
        esp_err_t err = esp_task_wdt_delete(idleTaskHandle);
        if (err == ESP_OK) {
            LOG_I("WDT", "IdleTask excluida del watchdog");
        } else if (err == ESP_ERR_NOT_FOUND) {
            LOG_I("WDT", "IdleTask no estaba registrada en el watchdog");
        } else {
            LOG_W("WDT", "No se pudo excluir IdleTask del WDT (código: " + String(err) + ")");
        }
    }
    
    if (idleTask0Handle != NULL) {
        esp_err_t err = esp_task_wdt_delete(idleTask0Handle);
        if (err == ESP_OK) {
            LOG_I("WDT", "IdleTask0 excluida del watchdog");
        } else if (err == ESP_ERR_NOT_FOUND) {
            LOG_I("WDT", "IdleTask0 no estaba registrada en el watchdog");
        } else {
            LOG_W("WDT", "No se pudo excluir IdleTask0 del WDT (código: " + String(err) + ")");
        }
    }
    
    LOG_I("CPU", "Monitores de CPU (Core 0 y 1) iniciados");
}

void actualizarMetricasCPU() {
  if (millis() - lastCpuCalcTime < 1000) return;
  lastCpuCalcTime = millis();

  // Core 1 (App)
  uint64_t current = idleCounter;
  uint64_t delta = current - lastIdleCounter;
  lastIdleCounter = current;
  if (maxIdleCountPerSec < delta) maxIdleCountPerSec = delta;
  if (maxIdleCountPerSec > 0) {
    cpuUsage = 100.0 - ((float)delta / maxIdleCountPerSec * 100.0);
  } else {
    cpuUsage = 0.0; // Aún no hay datos suficientes
  }

  // Core 0 (Sys)
  portENTER_CRITICAL(&idleCounterMux);
  uint64_t current0 = idleCounter0;
  portEXIT_CRITICAL(&idleCounterMux);

  uint64_t delta0 = current0 - lastIdleCounter0;
  lastIdleCounter0 = current0;
  if (maxIdleCountPerSec0 < delta0) maxIdleCountPerSec0 = delta0;
  if (maxIdleCountPerSec0 > 0) {
    cpuUsage0 = 100.0 - ((float)delta0 / maxIdleCountPerSec0 * 100.0);
  } else {
    cpuUsage0 = 0.0; // Aún no hay datos suficientes
  }
}

void enviarDatosDelBuffer() {
  if (ws.count() == 0) return;

  // Obtener la última medición válida
  int lastIdx = (bufferIndex - 1 + BUFFER_SIZE) % BUFFER_SIZE;
  SensorData &d = dataBuffer[lastIdx];

  if (d.timestamp == 0) {
    return; // Aún no hay datos
  }

  // Usar StaticJsonDocument para mejor rendimiento (tamaño fijo)
  StaticJsonDocument<400> doc;
  JsonObject o = doc.to<JsonObject>();

  o["ts"] = d.timestamp;
  o["ram_free"] = d.ram_free;
  o["cpu_temp"] = d.cpu_temp;
  o["cpu_usage"] = d.cpu_usage;
  o["cpu_usage_0"] = d.cpu_usage_0;
  o["rssi"] = d.wifi_rssi;
  o["dht_t"] = d.dht_temp;
  o["dht_h"] = d.dht_hum;
  o["mq135"] = d.mq135_raw;
  o["guva"] = d.guva_raw;
  o["lat_dht"] = d.lat_dht;
  o["lat_adc"] = d.lat_mq135;
  o["retries"] = d.dht_retries;
  o["valid"] = d.data_valid;
  o["uptime"] = millis() - cicloInicio;

  // Serializar directamente al WebSocket sin String intermedio
  size_t len = measureJson(doc);
  char* buffer = (char*)malloc(len + 1);
  if (buffer) {
    serializeJson(doc, buffer, len + 1);
    ws.textAll(buffer);
    free(buffer);
  } else {
    // Fallback a String si falla malloc
    String json;
    serializeJson(doc, json);
    ws.textAll(json);
  }
}

// --- WebSocket ---
void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
               AwsEventType type, void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
      LOG_I("WebSocket", "Cliente conectado");
      // Enviar el estado actual de medición al cliente
      if (medicionActiva) {
        client->text("{\"status\":\"running\"}");
      } else {
        client->text("{\"status\":\"paused\"}");
      }
      // Enviar datos inmediatamente al conectar (solo si está activo)
      if (medicionActiva) {
        enviarDatosDelBuffer();
      }
      break;

    case WS_EVT_DISCONNECT:
      LOG_I("WebSocket", "Cliente desconectado");
      break;

    case WS_EVT_DATA: {
      AwsFrameInfo *info = (AwsFrameInfo*)arg;
      if (info->final && info->index == 0 && info->opcode == WS_TEXT) {
        String message = String((char*)data, len);

        DynamicJsonDocument doc(512);
        DeserializationError error = deserializeJson(doc, message);
        
        if (error) {
          LOG_W("WS", "JSON inválido: " + message);
          return;
        }

        if (doc.containsKey("cmd")) {
          const char* cmd = doc["cmd"];
          
          if (strcmp(cmd, "pause") == 0) {
            medicionActiva = false;
            LOG_I("WS", "🟡 Medición pausada por WebSocket");
            ws.textAll("{\"status\":\"paused\"}");
          }
          else if (strcmp(cmd, "resume") == 0) {
            medicionActiva = true;
            LOG_I("WS", "🟢 Medición reanudada por WebSocket");
            ws.textAll("{\"status\":\"running\"}");
          }
          else if (strcmp(cmd, "scan_wifi") == 0) {
            LOG_I("WS", "📡 Solicitud de escaneo WiFi vía WebSocket");
            int n = WiFi.scanNetworks();
            DynamicJsonDocument response(1024);
            JsonArray networks = response.createNestedArray("networks");
            
            for (int i = 0; i < n; i++) {
              JsonObject net = networks.createNestedObject();
              net["ssid"] = WiFi.SSID(i).c_str();
              net["rssi"] = WiFi.RSSI(i);
              net["open"] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
            }
            
            String json;
            serializeJson(response, json);
            client->text(json);
            WiFi.scanDelete();
          }
          else if (strcmp(cmd, "connect_wifi") == 0) {
            if (doc.containsKey("ssid")) {
              String ssid = doc["ssid"].as<String>();
              String pass = doc.containsKey("pass") ? doc["pass"].as<String>() : "";
              
              LOG_I("WS", "🔌 Conectando a: " + ssid);
              guardarCredenciales(ssid.c_str(), pass.c_str());
              
              WiFi.mode(WIFI_STA);
              WiFi.begin(ssid.c_str(), pass.c_str());
              
              client->text("{\"status\":\"connecting\",\"ssid\":\"" + ssid + "\"}");
            }
          }
          else {
            LOG_W("WS", "Comando desconocido: " + String(cmd));
          }
        }
      }
      break;
    }

    default:
      break;
  }
}

// --- Web Server ---
// --- Web Server (Modo Normal / Dashboard) ---
void setupWebServer() {
  
  // 1. Sirve el Dashboard principal (web_page.h) en la raíz
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    // Sirve el dashboard principal, ya que solo llegamos aquí si hay WiFi
    request->send(200, "text/html", index_html); // 
  });

  // 2. Adjunta el WebSocket para datos en tiempo real
  ws.onEvent(onWsEvent); // 
  server.addHandler(&ws); // 

  // 3. Endpoint para escanear redes (usado por el modal de WiFi del dashboard)
  server.on("/scan", HTTP_GET, [](AsyncWebServerRequest *request) {
    escanearRedesYEnviar(request); // 
  });

  // 4. Endpoint para cambiar de red (usado por el modal de WiFi del dashboard)
  //    CORREGIDO: Guarda las credenciales e intenta conectar, NO reinicia.
  server.on("/connect", HTTP_POST, [](AsyncWebServerRequest *request) {
    String ssid = "";
    String pass = "";

    if (request->hasParam("ssid", true)) {
      ssid = request->getParam("ssid", true)->value(); // 
    }
    if (request->hasParam("pass", true)) {
      pass = request->getParam("pass", true)->value(); // 
    }

    if (ssid.length() == 0) {
      request->send(400, "text/plain", "Error: SSID vacío");
      return;
    }

    // Guardar credenciales para el próximo reinicio
    guardarCredenciales(ssid.c_str(), pass.c_str()); // 

    LOG_I("WebServer", "Nuevas credenciales guardadas desde el Dashboard. Intentando conectar a: " + ssid);
    
    // Intenta conectar a la nueva red en segundo plano
    WiFi.begin(ssid.c_str(), pass.c_str());
    
    request->send(200, "text/plain", "Credenciales guardadas. Intentando conectar a la nueva red: " + ssid);
    // NOTA: No reiniciamos el ESP32 aquí. La lógica de 'verificarWiFi' 
    // se encargará de la reconexión o reiniciará si falla persistentemente.
  });

  // 5. Endpoint para pausar/reanudar la medición (si aún lo usas)
  server.on("/toggle", HTTP_GET, [](AsyncWebServerRequest *request) {
    medicionActiva = !medicionActiva; // [cite: 5, 7]
    String estado = medicionActiva ? "iniciada" : "detenida";
    LOG_I("Web", "Medición " + estado);
    request->send(200, "text/plain", "Medición " + estado);
  });

  // 6. Manejador 404 (Not Found) para el modo normal
  server.onNotFound([](AsyncWebServerRequest *request) {
    request->send(404, "text/plain", "Not found");
  });

  // 7. Iniciar el servidor
  server.begin();
  LOG_I("WebServer", "Servidor HTTP (Dashboard) iniciado");
}

// --- Funciones auxiliares faltantes ---

String obtenerCausaDeReinicio() {
  esp_reset_reason_t reason = esp_reset_reason();
  switch (reason) {
    case ESP_RST_POWERON:   return "Encendido";
    case ESP_RST_EXT:       return "Reset externo";
    case ESP_RST_SW:        return "Reset por software";
    case ESP_RST_PANIC:     return "Pánico (excepción)";
    case ESP_RST_INT_WDT:   return "Watchdog interno";
    case ESP_RST_TASK_WDT:  return "Watchdog de tarea";
    case ESP_RST_WDT:       return "Watchdog";
    case ESP_RST_DEEPSLEEP: return "Despertar de deep sleep";
    case ESP_RST_BROWNOUT:  return "Brownout (voltaje bajo)";
    case ESP_RST_SDIO:      return "Reset por SDIO";
    default:                return "Desconocido";
  }
}

uint16_t leerPromedioADC(uint8_t pin, uint8_t muestras) {
  if (muestras == 0) muestras = 5;
  uint32_t suma = 0;
  for (uint8_t i = 0; i < muestras; i++) {
    suma += analogRead(pin);
    delayMicroseconds(100); // Pequeño delay entre lecturas
  }
  return (uint16_t)(suma / muestras);
}

void notificarLectura(const SensorData &s) {
  // Función opcional para notificaciones (por ejemplo, enviar a un servidor externo)
  // Por ahora solo logueamos si hay datos inválidos
  if (!s.data_valid) {
    LOG_W("Sensors", "Lectura inválida detectada");
  }
}

