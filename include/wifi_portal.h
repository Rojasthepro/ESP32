#ifndef WIFI_PORTAL_H
#define WIFI_PORTAL_H

#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <DNSServer.h>
#include "config.h"
#include "functions.h"

// ✅ Solo DECLARACIONES (con 'extern')
// La definición real estará en wifi_portal.cpp
extern AsyncWebServer portalServer;
extern bool portalReiniciar;

// ✅ Declaración de las funciones
void iniciarPortalConfiguracion();
void detenerPortalConfiguracion();

// ✅ Declaración de DNSServer
extern DNSServer dnsServer;

#endif // WIFI_PORTAL_H