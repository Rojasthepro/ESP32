#include "wifi_portal.h"
#include <DNSServer.h>

// ✅ Definición única del servidor y bandera
AsyncWebServer portalServer(80);
bool portalReiniciar = false;

const byte DNS_PORT = 53; 
DNSServer dnsServer;  // Puerto estándar de DNS

String htmlForm() {
  String html = R"rawliteral(
    <!DOCTYPE html>
    <html>
    <head>
      <meta charset="UTF-8">
      <title>Configuración WiFi</title>
      <style>
        body { font-family: Arial; text-align: center; margin-top: 60px; }
        input { padding: 10px; width: 250px; margin: 8px; }
        button { padding: 10px 20px; background-color: #007bff; color: white; border: none; cursor: pointer; }
        button:hover { background-color: #0056b3; }
      </style>
    </head>
    <body>
      <h2>Configuración WiFi</h2>
      <form action="/guardar" method="POST">
        <input name="ssid" placeholder="SSID" required><br>
        <input name="pass" placeholder="Contraseña" type="password"><br>
        <button type="submit">Guardar</button>
      </form>
    </body>
    </html>
  )rawliteral";
  return html;
}

void iniciarPortalConfiguracion() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  IPAddress myIP = WiFi.softAPIP();

  LOG_I("WiFi", "Portal WiFi activo -> http://" + myIP.toString());

  dnsServer.start(DNS_PORT, "*", myIP); // ¡INICIAR EL DNS!

  portalServer.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", htmlForm());
  });

  portalServer.on("/guardar", HTTP_POST, [](AsyncWebServerRequest *request) {
    String ssid = "";
    String pass = "";

    if (request->hasParam("ssid", true)) {
      ssid = request->getParam("ssid", true)->value();
    }
    if (request->hasParam("pass", true)) {
      pass = request->getParam("pass", true)->value();
    }

    if (ssid.length() > 0) {
      guardarCredenciales(ssid.c_str(), pass.c_str());
      request->send(200, "text/html", 
        "<h3>✅ Credenciales guardadas. Reiniciando...</h3>"
        "<script>setTimeout(() => window.location.href='/exit', 2000);</script>"
      );
      portalReiniciar = true; // ✅ Programar reinicio en loop()
    } else {
      request->send(400, "text/html", "<h3>❌ SSID inválido</h3>");
    }
  });

  portalServer.begin();
}

void detenerPortalConfiguracion() {
  portalServer.end();
  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  LOG_I("Portal", "Portal cautivo detenido");
}