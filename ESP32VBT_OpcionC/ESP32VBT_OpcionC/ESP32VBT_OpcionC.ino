// ESP32VBT_OpcionC - Opcion C del TFG VBT (estudio de limites)
// UN solo ESP32 lo hace todo a la vez:
//   - Lee el MPU6050 por I2C (SDA GPIO21, SCL GPIO22, direccion 0x68)
//   - Detecta repeticiones e integra la velocidad
//   - Broker MQTT con PicoMQTT (QoS 0)
//   - Servidor web con ESPAsyncWebServer, PWA desde LittleFS (data/)
//   - WebSocket /ws que empuja raw/rep/serie al navegador
//   - AP propio VBT-AMG (192.168.4.1), como la opcion B
//
// OJO: es la opcion anadida / estudio de limites, no la arquitectura
// final. Muestreo, broker, WebSocket y servir la pagina compiten por
// la misma CPU y la misma RAM: eso es justo lo que se quiere observar.
//
// La logica de deteccion sigue los umbrales del sensor original
// (inicio mag > 10,8 ; fin mag < 10,2 durante 10 muestras ; fin de
// serie por timeout de 10 s ; muestreo ~20 Hz). La integracion aqui es
// rectangular (Euler): verificar contra el sketch del sensor original
// antes de afirmar nada en la memoria.
//
// Librerias: PicoMQTT, ESPAsyncWebServer (ESP32Async), AsyncTCP.
// Placa: ESP32 Dev Module. Serie a 115200.
// Alimentacion: powerbank o USB bueno; con alimentacion justa puede
// saltar el brownout como en la opcion B.
// parece ser que el cable de datos a veces no suministra los suficientes W de potencia
// pero me pasa con todos

#include <WiFi.h>
#include <Wire.h>
#include <LittleFS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <PicoMQTT.h>

const char* AP_SSID = "VBT-AMG";
const char* AP_PASS = "vbt12345";  // minimo 8 caracteres

// --- MPU6050 ---
const uint8_t MPU_ADDR = 0x68;
const float LSB_POR_G = 16384.0f;  // fondo de escala +-2 g
const float G = 9.81f;

// --- Deteccion de repeticiones ---
const float UMBRAL_INICIO = 10.8f;   // m/s2
const float UMBRAL_FIN = 10.2f;      // m/s2
const int MUESTRAS_FIN = 10;
const unsigned long TIMEOUT_SERIE_MS = 10000;
const unsigned long PERIODO_MUESTREO_MS = 50;  // ~20 Hz

PicoMQTT::Server mqtt;
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

String ultimoRep = "";

int serieActual = 1;
int repActual = 0;
bool enRep = false;
int contadorFin = 0;
float velocidad = 0.0f;
float vPico = 0.0f;
float sumaVelocidad = 0.0f;
int muestrasRep = 0;
unsigned long ultimaMuestraMs = 0;
unsigned long ultimaRepMs = 0;
bool serieEnCurso = false;

void reenviar(const char* topic, const String& payload) {
  String msg = "{\"topic\":\"";
  msg += topic;
  msg += "\",\"data\":";
  msg += payload;
  msg += "}";
  ws.textAll(msg);
}

void publicar(const char* topic, const String& payload) {
  // Se publica en el broker local (para que la arquitectura siga
  // siendo MQTT) y se empuja al navegador por WebSocket.
  mqtt.publish(topic, payload.c_str());
  reenviar(topic, payload);
}

bool leerMPU(float& ax, float& ay, float& az) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);  // ACCEL_XOUT_H
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)MPU_ADDR, 6) != 6) return false;
  int16_t rx = (Wire.read() << 8) | Wire.read();
  int16_t ry = (Wire.read() << 8) | Wire.read();
  int16_t rz = (Wire.read() << 8) | Wire.read();
  ax = rx / LSB_POR_G * G;
  ay = ry / LSB_POR_G * G;
  az = rz / LSB_POR_G * G;
  return true;
}

void finDeRep() {
  repActual++;
  float vMedia = muestrasRep > 0 ? sumaVelocidad / muestrasRep : 0.0f;
  char payload[96];
  snprintf(payload, sizeof(payload),
           "{\"serie\":%d,\"rep\":%d,\"v_media\":%.2f,\"v_pico\":%.2f}",
           serieActual, repActual, vMedia, vPico);
  ultimoRep = payload;
  Serial.printf("[rep] %s\n", payload);
  publicar("vbt/amg/rep", payload);
  enRep = false;
  contadorFin = 0;
  velocidad = 0.0f;
  vPico = 0.0f;
  sumaVelocidad = 0.0f;
  muestrasRep = 0;
  ultimaRepMs = millis();
  serieEnCurso = true;
}

void finDeSerie() {
  char payload[64];
  snprintf(payload, sizeof(payload),
           "{\"serie\":%d,\"reps_totales\":%d}", serieActual, repActual);
  Serial.printf("[serie] %s\n", payload);
  publicar("vbt/amg/serie", payload);
  serieActual++;
  repActual = 0;
  serieEnCurso = false;
}

void muestrear() {
  float ax, ay, az;
  if (!leerMPU(ax, ay, az)) {
    Serial.println("Error leyendo MPU6050");
    return;
  }
  float mag = sqrtf(ax * ax + ay * ay + az * az);

  char raw[48];
  snprintf(raw, sizeof(raw), "{\"mag\":%.2f}", mag);
  publicar("vbt/amg/raw", raw);

  if (!enRep && mag > UMBRAL_INICIO) {
    enRep = true;
    contadorFin = 0;
    velocidad = 0.0f;
    vPico = 0.0f;
    sumaVelocidad = 0.0f;
    muestrasRep = 0;
  }

  if (enRep) {
    float aMov = mag - G;
    velocidad += aMov * (PERIODO_MUESTREO_MS / 1000.0f);
    if (velocidad < 0.0f) velocidad = 0.0f;
    if (velocidad > vPico) vPico = velocidad;
    sumaVelocidad += velocidad;
    muestrasRep++;

    if (mag < UMBRAL_FIN) {
      if (++contadorFin >= MUESTRAS_FIN) finDeRep();
    } else {
      contadorFin = 0;
    }
  }

  if (serieEnCurso && !enRep &&
      millis() - ultimaRepMs > TIMEOUT_SERIE_MS) {
    finDeSerie();
  }
}

void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);  // PWR_MGMT_1
  Wire.write(0);     // despertar el MPU6050
  if (Wire.endTransmission() != 0) {
    Serial.println("MPU6050 no responde en 0x68: revisa SDA/SCL y alimentacion");
  } else {
    Serial.println("MPU6050 OK");
  }

  if (!LittleFS.begin(true)) {
    Serial.println("Error montando LittleFS");
  }

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("AP creado. IP: ");
  Serial.println(WiFi.softAPIP());  // 192.168.4.1

  mqtt.subscribe("vbt/amg/ping", [](const char* topic, const char* payload) {
    mqtt.publish("vbt/amg/pong", payload);
  });
  mqtt.begin();
  Serial.println("Broker MQTT en marcha (1883)");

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

  server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");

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
  Serial.println("Servidor web en marcha (80). Opcion C lista.");
}

void loop() {
  mqtt.loop();
  ws.cleanupClients();

  unsigned long ahora = millis();
  if (ahora - ultimaMuestraMs >= PERIODO_MUESTREO_MS) {
    ultimaMuestraMs = ahora;
    muestrear();
  }
}
