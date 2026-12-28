// ESP32VBT_ServidorB - Opcion B del TFG VBT
// Segundo ESP32 como servidor completo, sin Raspberry Pi:
//   - Broker MQTT con PicoMQTT (QoS 0)
//   - Servidor web con ESPAsyncWebServer
//   - PWA servida desde LittleFS (carpeta data/)
//   - WebSocket /ws que empuja al navegador lo que llega por MQTT
//
// Topics que escucha (los que publica el sensor):
//   vbt/amg/raw    telemetria en bruto (~20 Hz)
//   vbt/amg/rep    una repeticion: {"serie":1,"rep":3,"v_media":0.82,"v_pico":1.15}
//   vbt/amg/serie  fin de serie
//
// Librerias (Gestor de librerias de Arduino IDE):
//   PicoMQTT, ESPAsyncWebServer, AsyncTCP
// Placa: ESP32 Dev Module. Particion: Default 4MB with spiffs (o una con LittleFS).

#include <WiFi.h>
#include <LittleFS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <PicoMQTT.h>

// --- Red: elige UNA de las dos opciones ---
// Opcion 1 (demo/gimnasio): el ESP32 crea su propia red. IP: 192.168.4.1
#define MODO_AP 1
const char* AP_SSID = "VBT-AMG";
const char* AP_PASS = "vbt12345";  // minimo 8 caracteres

// Opcion 2 (depurar en casa): se conecta a tu WiFi. Pon MODO_AP a 0.
// Opcion para depurar desde casa no seleccionada
const char* WIFI_SSID = "TU_WIFI";
const char* WIFI_PASS = "TU_CLAVE";

PicoMQTT::Server mqtt;
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

// Ultimo mensaje de cada topic, para mandarselo a quien se conecte tarde
String ultimoRep = "";
String ultimoSerie = "";

void reenviar(const char* topic, const char* payload) {
  // Envuelve el mensaje MQTT en un JSON para el navegador:
  // {"topic":"vbt/amg/rep","data":{...lo que mando el sensor...}}
  String msg = "{\"topic\":\"";
  msg += topic;
  msg += "\",\"data\":";
  msg += payload;  // el sensor ya publica JSON
  msg += "}";
  ws.textAll(msg);
}

void setup() {
  Serial.begin(115200);

  if (!LittleFS.begin(true)) {
    Serial.println("Error montando LittleFS");
  }

#if MODO_AP
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("AP creado. IP: ");
  Serial.println(WiFi.softAPIP());  // 192.168.4.1
#else
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.print("WiFi conectado. IP: ");
  Serial.println(WiFi.localIP());
#endif

  // --- Suscripciones MQTT ---
  // El broker recibe lo del sensor y lo reenvia por WebSocket.
  mqtt.subscribe("vbt/amg/raw", [](const char* topic, const char* payload) {
    reenviar(topic, payload);
  });
  mqtt.subscribe("vbt/amg/rep", [](const char* topic, const char* payload) {
    ultimoRep = payload;
    Serial.printf("[rep] %s\n", payload);
    reenviar(topic, payload);
  });
  mqtt.subscribe("vbt/amg/serie", [](const char* topic, const char* payload) {
    ultimoSerie = payload;
    Serial.printf("[serie] %s\n", payload);
    reenviar(topic, payload);
  });

  // Medida de latencia (comparativa): devuelve el ping tal cual
  mqtt.subscribe("vbt/amg/ping", [](const char* topic, const char* payload) {
    mqtt.publish("vbt/amg/pong", payload);
  });

  mqtt.begin();  // broker en el puerto 1883
  Serial.println("Broker MQTT en marcha (1883)");

  // --- WebSocket ---
  ws.onEvent([](AsyncWebSocket* s, AsyncWebSocketClient* c,
                AwsEventType type, void* arg, uint8_t* data, size_t len) {
    if (type == WS_EVT_CONNECT) {
      Serial.printf("Navegador conectado (id %u)\n", c->id());
      if (ultimoRep.length()) {
        String msg = "{\"topic\":\"vbt/amg/rep\",\"data\":" + ultimoRep + "}";
        c->text(msg);
      }
    } else if (type == WS_EVT_DISCONNECT) {
      Serial.printf("Navegador desconectado (id %u)\n", c->id());
    }
  });
  server.addHandler(&ws);

  // --- PWA desde LittleFS ---
  server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");

  // Endpoint de estado, util para las medidas de memoria
  server.on("/api/estado", HTTP_GET, [](AsyncWebServerRequest* req) {
    String json = "{\"heap_libre\":";
    json += ESP.getFreeHeap();
    json += ",\"heap_minimo\":";
    json += ESP.getMinFreeHeap();
    json += ",\"clientes_ws\":";
    json += ws.count();
    json += "}";
    req->send(200, "application/json", json);
  });

  server.begin();
  Serial.println("Servidor web en marcha (80). Abre la IP en el navegador.");
}

void loop() {
  mqtt.loop();
  ws.cleanupClients();
}
