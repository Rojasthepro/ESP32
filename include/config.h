
/*
 * ======================================================================
 * ARCHIVO: config.h
 * DESCRIPCIÓN: Configuración global del sistema ESP32
 * VERSIÓN: 2.0.2 (corregida)
 * ======================================================================
 */

#ifndef CONFIG_H
#define CONFIG_H

// --- 1. LIBRERÍAS ---
#include <WiFi.h>
#include <DHT.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <ArduinoOTA.h>
#include <esp_task_wdt.h>
#include <esp_sntp.h>

// ✅ NUEVO: Librería moderna para temperatura del chip
// Evitar error "cannot open source file" comprobando con __has_include si está disponible.
// Si el compilador no soporta __has_include pero ESP_IDF_VERSION_MAJOR está definido,
// intentamos incluir (entorno ESP-IDF típico), en caso contrario desactivamos.
#if defined(__has_include)
    #if __has_include("driver/temp_sensor.h")
        #ifdef __cplusplus
        extern "C" { // <-- AVISO DE QUE ESTO ES C
        #endif
        #include "driver/temp_sensor.h"
        #ifdef __cplusplus
        } // <-- FIN DEL AVISO
        #endif
        #define TEMP_SENSOR_DISPONIBLE true
    #else
        #define TEMP_SENSOR_DISPONIBLE false
    #endif
#elif defined(ESP_IDF_VERSION_MAJOR)
    // No hay __has_include pero parece ESP-IDF; hacer intento de inclusión (mejor esfuerzo).
    #ifdef __cplusplus
    extern "C" { // <-- AVISO DE QUE ESTO ES C
    #endif
    #include "driver/temp_sensor.h"
    #ifdef __cplusplus
    } // <-- FIN DEL AVISO
    #endif
    #define TEMP_SENSOR_DISPONIBLE true
#else
    #define TEMP_SENSOR_DISPONIBLE false
#endif

// --- 2. SISTEMA DE LOGGING ---
enum LogLevel { LOG_DEBUG, LOG_INFO, LOG_WARN, LOG_ERROR };
extern LogLevel currentLogLevel;

// Declaración de la función de logging
void logMsg(LogLevel level, const char* tag, const String& msg);

#define LOG_D(tag, msg) logMsg(LOG_DEBUG, tag, msg)
#define LOG_I(tag, msg) logMsg(LOG_INFO, tag, msg)
#define LOG_W(tag, msg) logMsg(LOG_WARN, tag, msg)
#define LOG_E(tag, msg) logMsg(LOG_ERROR, tag, msg)

// --- 3. CONFIGURACIÓN Y PINES ---
#define FIRMWARE_VERSION "2.0.2"
#define WDT_TIMEOUT_SEC 240

// Credenciales WiFi
extern char wifi_ssid[32];
extern char wifi_password[64];

// Pines de sensores
#define DHT_PIN 4
#define DHT_TYPE DHT22
#define MQ135_PIN 32
#define UV_PIN    35

// Configuración del buffer y tiempos
#define BUFFER_SIZE 20
#define READ_INTERVAL_MS 2500
#define DHT_READ_RETRIES 3
#define DHT_RETRY_DELAY_MS 2000
#define WIFI_RECONNECT_INTERVAL 30000
#define MAX_RUNTIME_MS 180000

// --- 4. OBJETOS GLOBALES ---
extern DHT dht;
extern AsyncWebServer server;
extern AsyncWebSocket ws;
extern Preferences preferences;

// ✅ Variables de control de medición
extern bool medicionActiva;

// --- 5. FUNCIÓN DE TEMPERATURA DEL CHIP ---

// ✅ Función moderna y compatible con todas las versiones
inline float getEsp32TemperatureC() {
    #if TEMP_SENSOR_DISPONIBLE
        // Método moderno (ESP-IDF 4.x+)
        float tsens_value = -999; // Valor por defecto en caso de error
        temp_sensor_read_celsius(&tsens_value); // <-- SOLO LEEMOS
        return tsens_value;
    #else
        // Método legacy no implementado: devolver un valor sentinela
        return -999.0f;
    #endif
}

// ⚠️ ALTERNATIVA RECOMENDADA: Si tienes problemas con la temperatura interna,
// usa un valor fijo o desactívalo:
inline float getEsp32TemperatureSafe() {
    #if TEMP_SENSOR_DISPONIBLE
        return getEsp32TemperatureC();
    #else
        // Si falla, retornar valor inválido
        return -999.0f;
    #endif
}

// --- 6. ESTRUCTURA DE DATOS ---
struct SensorData {
    uint64_t timestamp;      // Tiempo en milisegundos
    uint32_t ram_free;       // RAM libre en bytes
    uint32_t ram_min_free;   // Mínimo de RAM libre
    float    cpu_temp;       // Temperatura del chip (°C)
    float    cpu_usage;      // Uso de CPU (%)
    float    cpu_usage_0;    // ✅ NUEVO: Uso de CPU core 0
    int16_t  wifi_rssi;      // Señal WiFi (dBm)
    float    dht_temp;       // Temperatura DHT22 (°C)
    float    dht_hum;        // Humedad DHT22 (%)
    uint16_t mq135_raw;      // Valor crudo MQ135
    uint16_t guva_raw;       // Valor crudo GUVA-S12SD
    uint32_t lat_dht;        // Latencia lectura DHT (µs)
    uint32_t lat_mq135;      // Latencia lectura MQ135 (µs)
    uint32_t lat_guva;       // Latencia lectura GUVA (µs)
    uint8_t  dht_retries;    // Número de reintentos DHT
    bool     data_valid;     // ¿Datos válidos?
};

extern SensorData dataBuffer[BUFFER_SIZE];
extern volatile int bufferIndex;

// --- 7. VARIABLES DE TEMPORIZACIÓN ---
extern unsigned long lastReadTime;
extern unsigned long lastWiFiCheck;
extern unsigned long lastCpuCalcTime;

// --- 8. MÉTRICAS DE CPU ---
#define CPU_CORE_APP 1   // Core 1 (aplicación)
#define CPU_CORE_SYS 0   // Core 0 (sistema/WiFi)

extern volatile uint64_t idleCounter;      // Contador de idle (core 1)
extern volatile uint64_t idleCounter0;     // ✅ NUEVO: Contador core 0
extern uint64_t lastIdleCounter;
extern uint64_t lastIdleCounter0;          // ✅ NUEVO
extern float cpuUsage;                     // Uso CPU core 1
extern float cpuUsage0;                    // ✅ NUEVO: Uso CPU core 0
extern float maxIdleCountPerSec;
extern float maxIdleCountPerSec0;          // ✅ NUEVO
extern portMUX_TYPE idleCounterMux;

// --- 9. CONFIGURACIÓN DEL PORTAL CAUTIVO ---
#define AP_SSID "ESP32-Config"
#define AP_PASSWORD "12345678"

// ✅ Variables del portal (se definen en wifi_portal.cpp)
// Las declaraciones están en wifi_portal.h
extern bool enModoPortal;
extern unsigned long cicloInicio;

// --- 10. VALIDACIÓN DE CONFIGURACIÓN ---
#if BUFFER_SIZE < 10
    #error "BUFFER_SIZE debe ser al menos 10"
#endif

#if READ_INTERVAL_MS < 1000
    #warning "READ_INTERVAL_MS muy bajo, puede causar problemas"
#endif

#if DHT_READ_RETRIES > 5
    #warning "DHT_READ_RETRIES muy alto, aumentará latencia"
#endif

// --- 11. UTILIDADES ---

// Macro para convertir ms a ticks de FreeRTOS
#define MS_TO_TICKS(ms) ((ms) / portTICK_PERIOD_MS)

// Macro para calcular el tamaño de un array
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

// Verificar si un valor está en rango
inline bool inRange(float val, float min, float max) {
    return (val >= min && val <= max);
}

// Verificar si un sensor DHT tiene valor válido
inline bool isDhtValid(float temp, float hum) {
    return (!isnan(temp) && !isnan(hum) && 
            inRange(temp, -40, 80) && 
            inRange(hum, 0, 100));
}

#endif   // CONFIG_H

