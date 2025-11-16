/*
 * ======================================================================
 * ARCHIVO:  functions.h
 * FUNCIÓN:  Declara todas las funciones personalizadas del proyecto.
 * VERSIÓN:  2.0.2
 * ======================================================================
 */

#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include "config.h"

// ========================================
// 1. FUNCIONES DE INICIALIZACIÓN (SETUP)
// ========================================

// Watchdog
void setupWatchdog();

// WiFi
bool cargarCredenciales();
void guardarCredenciales(const char* ssid, const char* password);
bool conectarWiFi();

// OTA (Over-The-Air Updates)
void setupOTA();

// Sensores
void setupSensors();

// CPU Monitor
void setupCpuMonitor();

// Servidor Web
void setupWebServer();

// ========================================
// 2. FUNCIONES DE LOOP PRINCIPAL
// ========================================

// WiFi
void verificarWiFi();

// CPU
void actualizarMetricasCPU();

void setupTempSensor();

// Sensores
SensorData tomarLecturaCompleta();

// WebSocket
void enviarDatosDelBuffer();

// ========================================
// 3. SISTEMA DE LOGGING
// ========================================

void logMsg(LogLevel level, const char* tag, const String& msg);

// ========================================
// 4. FUNCIONES AUXILIARES
// ========================================

// Sistema
String obtenerCausaDeReinicio();

// Sensores DHT
bool leerDHTConReintentos(float &temp, float &hum, uint8_t &retries);

// ADC
uint16_t leerPromedioADC(uint8_t pin, uint8_t muestras = 5);

// WebSocket
void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
               AwsEventType type, void *arg, uint8_t *data, size_t len);

// Notificaciones (opcional - ¿la usas?)
void notificarLectura(const SensorData &s);

// WiFi Scan
void escanearRedesYEnviar(AsyncWebServerRequest *request);

// ========================================
// 5. TAREAS DE CPU (FreeRTOS)
// ========================================

// Tarea idle para medir uso de CPU
void IRAM_ATTR idleTask(void *pvParameters);

// ✅ NUEVO: Tarea idle para core 0 (si mides ambos cores)
void IRAM_ATTR idleTask0(void *pvParameters);

// ========================================
// 6. VARIABLES GLOBALES EXTERNAS
// ========================================

// Control de medición
extern bool medicionActiva;

// Sistema de preferencias
extern Preferences preferences;

// ✅ NUEVO: Variables de control del portal cautivo
extern bool enModoPortal;
extern bool portalReiniciar;

// ========================================
// 7. FUNCIONES DEL PORTAL CAUTIVO
// ========================================
// (Estas deberían estar en wifi_portal.h, pero las declaro aquí por compatibilidad)

void iniciarPortalConfiguracion();
void detenerPortalConfiguracion();

// ========================================
// 8. UTILIDADES INLINE (OPCIONAL)
// ========================================

// Verificar si el WiFi está conectado
inline bool wifiConectado() {
    return (WiFi.status() == WL_CONNECTED);
}

// Obtener señal WiFi en porcentaje (0-100%)
inline uint8_t wifiSignalPercent() {
    int32_t rssi = WiFi.RSSI();
    if (rssi <= -100) return 0;
    if (rssi >= -50) return 100;
    return 2 * (rssi + 100);
}

// Convertir RSSI a calidad (Excelente/Buena/Regular/Mala)
inline const char* wifiSignalQuality() {
    int32_t rssi = WiFi.RSSI();
    if (rssi >= -50) return "Excelente";
    if (rssi >= -60) return "Buena";
    if (rssi >= -70) return "Regular";
    return "Mala";
}

// Verificar si hay espacio en el buffer
inline bool bufferTieneEspacio() {
    return (bufferIndex < BUFFER_SIZE - 1);
}

// Obtener uso de RAM en porcentaje
inline float ramUsagePercent() {
    uint32_t total = ESP.getHeapSize();
    uint32_t free = ESP.getFreeHeap();
    return ((float)(total - free) / total) * 100.0f;
}

// ========================================
// 9. MACROS DE DEBUG (OPCIONAL)
// ========================================

#ifdef DEBUG_SENSORS
    #define DEBUG_SENSOR(msg) LOG_D("SENSOR", msg)
#else
    #define DEBUG_SENSOR(msg) // No hace nada
#endif

#ifdef DEBUG_WIFI
    #define DEBUG_WIFI_MSG(msg) LOG_D("WiFi", msg)
#else
    #define DEBUG_WIFI_MSG(msg) // No hace nada
#endif

// ========================================
// 10. VALIDACIONES
// ========================================

// Verificar que config.h fue incluido correctamente
#ifndef CONFIG_H
    #error "config.h debe ser incluido antes de functions.h"
#endif

// Verificar que las estructuras necesarias existen
#ifndef BUFFER_SIZE
    #error "BUFFER_SIZE no está definido en config.h"
#endif

#endif // FUNCTIONS_H
