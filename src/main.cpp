#include <Arduino.h>

/*
 * ======================================================================
 * ARCHIVO: main.cpp
 * DESCRIPCIÓN: Archivo principal del ESP32 con portal cautivo
 * ======================================================================
 */

#include "config.h"
#include "functions.h"
#include "web_page.h"
#include "wifi_portal.h"

// --- Variables globales ---
bool medicionActiva = true;

#define LED_STATUS 2  // LED integrado del ESP32
int brillo = 0;
int direccion = 5;
unsigned long ultimoBlink = 0;
bool ledBlink = false;
bool ultimoEstadoMedicion = false;
bool ultimoEstadoWiFi = false;

// ✅ Variables del portal (se definen en wifi_portal.cpp)
// Las declaraciones están en wifi_portal.h

// ✅ Variable para saber si estamos en modo portal
bool enModoPortal = false;
unsigned long cicloInicio = 0;

// ========================================
// FUNCIÓN: Actualizar LED según estado
// ========================================
void actualizarLED() {
  bool wifiOk = (WiFi.status() == WL_CONNECTED);
  bool medicionOk = medicionActiva;
  
  // Reiniciar animación si cambia el estado
  if (medicionOk != ultimoEstadoMedicion || wifiOk != ultimoEstadoWiFi) {
    if (medicionOk && wifiOk) {
      brillo = 128;
      direccion = 5;
    } else if (!wifiOk) {
      brillo = 0;
      ledBlink = false;
      ultimoBlink = 0;
    }
    ultimoEstadoMedicion = medicionOk;
    ultimoEstadoWiFi = wifiOk;
  }
  
  if (medicionOk && wifiOk) {
    // 🟢 Fade suave (conectado y midiendo)
    brillo += direccion;
    if (brillo <= 0) {
      brillo = 0;
      direccion = -direccion;
    } else if (brillo >= 255) {
      brillo = 255;
      direccion = -direccion;
    }
    analogWrite(LED_STATUS, brillo);
  }
  else if (!wifiOk) {
    // 🔴 Parpadeo rápido (sin WiFi o en modo portal)
    if (millis() - ultimoBlink >= 200) {
      ultimoBlink = millis();
      ledBlink = !ledBlink;
      analogWrite(LED_STATUS, ledBlink ? 255 : 0);
    }
  }
  else {
    // ⚫ Medición detenida, pero WiFi OK → LED apagado
    analogWrite(LED_STATUS, 0);
  }
}

// ========================================
// SETUP
// ========================================
void setup() {
  Serial.begin(115200);
  delay(500);
  
  Serial.println("\n╔════════════════════════════════════════╗");
  Serial.println("║  ESP32 Monitor de Infraestructura     ║");
  Serial.println("║  Firmware v" FIRMWARE_VERSION "                      ║");
  Serial.println("╚════════════════════════════════════════╝\n");
  
  LOG_I("MAIN", "Iniciando sistema...");
  
  // --- Configurar watchdog ---
  setupWatchdog();
  
  // --- Configurar sensores ---
  setupSensors();
  setupTempSensor();
  
  // --- Configurar monitor de CPU ---
  setupCpuMonitor();
  
  // --- Configurar LED integrado ---
  pinMode(LED_STATUS, OUTPUT);
  analogWrite(LED_STATUS, 0);  // Apagado al inicio
  
  // --- Intentar conectar WiFi ---
  bool wifiOk = false;
  
  if (cargarCredenciales()) {
    LOG_I("WiFi", "Credenciales encontradas, intentando conectar...");
    wifiOk = conectarWiFi();
  } else {
    LOG_W("WiFi", "No hay credenciales guardadas");
  }
  
  // --- Si no hay WiFi, iniciar portal cautivo ---
  if (!wifiOk) {
    LOG_W("WiFi", "Falló conexión → iniciando portal cautivo");
    iniciarPortalConfiguracion();
    enModoPortal = true;
    
    Serial.println("\n╔════════════════════════════════════╗");
    Serial.println("║   PORTAL CAUTIVO ACTIVO           ║");
    Serial.println("╠════════════════════════════════════╣");
    Serial.println("║  1. Conecta tu teléfono a:        ║");
    Serial.println("║     ESP32-Config (pass: 12345678) ║");
    Serial.println("║  2. Abre cualquier página web     ║");
    Serial.println("║  3. Configura tu WiFi             ║");
    Serial.println("╚════════════════════════════════════╝\n");
  } else {
    // --- WiFi conectado: configurar servicios normales ---
    setupWebServer();  // Servidor del dashboard
    setupOTA();        // Over-The-Air updates
    enModoPortal = false;
    
    Serial.println("\n╔════════════════════════════════════════╗");
    Serial.println("║  ✓ CONECTADO - Dashboard Disponible  ║");
    Serial.print("║    http://");
    Serial.print(WiFi.localIP());
    
    // Rellenar espacios para alinear
    String ip = WiFi.localIP().toString();
    for(int i = 0; i < 22 - ip.length(); i++) {
      Serial.print(" ");
    }
    Serial.println("║");
    Serial.println("╚════════════════════════════════════════╝\n");
  }
  
  LOG_I("MAIN", "Setup completo ✅");
  
  // Inicializar lastReadTime para que la primera lectura ocurra después del intervalo
  // Esto evita tomar una lectura inmediatamente al inicio
  lastReadTime = millis();
  cicloInicio = millis();
}

// ========================================
// LOOP
// ========================================
void loop() {
  // Alimentar watchdog
  esp_task_wdt_reset();
  
  // --- Procesar DNS si estamos en modo portal ---
  if (enModoPortal) {
    dnsServer.processNextRequest();
  }
  
  // --- Servicios normales (solo si NO estamos en modo portal) ---
  if (!enModoPortal) {
    ArduinoOTA.handle();
    
    // Verificar WiFi cada 30 segundos (ya está optimizado en la función)
    verificarWiFi();
    
    // Actualizar métricas CPU cada segundo (ya está optimizado en la función)
    actualizarMetricasCPU();
    
    // 📊 Lectura de sensores (solo si medición activa)
    if (medicionActiva && millis() - lastReadTime >= READ_INTERVAL_MS) {
      lastReadTime = millis();
      dataBuffer[bufferIndex] = tomarLecturaCompleta();
      bufferIndex = (bufferIndex + 1) % BUFFER_SIZE;
      // Solo enviar si hay clientes conectados
      if (ws.count() > 0) {
        enviarDatosDelBuffer();
      }
    }
  }
  
  // --- Actualizar LED cada 50ms (optimizado) ---
  static unsigned long lastLEDUpdate = 0;
  if (millis() - lastLEDUpdate >= 50) {
    lastLEDUpdate = millis();
    actualizarLED();
  }
  
  // --- ✅ Reinicio seguro tras guardar credenciales en el portal ---
  if (portalReiniciar) {
    LOG_I("Portal", "Reinicio programado tras guardar credenciales");
    
    if (!enModoPortal) {
      server.end();  // Detener servidor principal
    }
    portalServer.end();  // Detener servidor del portal
    dnsServer.stop();    // Detener DNS
    
    WiFi.softAPdisconnect(true);
    WiFi.disconnect(true);
    
    delay(1000);
    ESP.restart();
  }

  if (millis() - cicloInicio >= MAX_RUNTIME_MS) {
    LOG_I("MAIN", "Reinicio automático tras 3 minutos de operación");
    ESP.restart();
  }

  // Pequeño delay para no saturar el CPU
  vTaskDelay(10 / portTICK_PERIOD_MS); // Reducido de 20ms a 10ms
}
