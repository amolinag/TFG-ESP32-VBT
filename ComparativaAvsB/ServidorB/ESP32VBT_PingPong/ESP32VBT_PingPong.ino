// ESP32VBT_PingPong - Medida de latencia MQTT ida y vuelta (comparativa A vs B)
// Se sube al ESP32 sensor (sin MPU6050, no lo necesita).
// Publica N mensajes en vbt/amg/ping y espera la vuelta por vbt/amg/pong.
// El servidor (Raspberry en A, ESP32 en B) debe devolver el payload tal cual.
// Al terminar imprime por serie un CSV: seq,rtt_ms  y un resumen.
//
// Configura SSID/PASSWORD/BROKER segun la opcion:
//   A: tu WiFi de casa y la IP de la Raspberry 
//   B: VBT-AMG / vbt12345 y 192.168.4.1

#include <WiFi.h>
#include <PubSubClient.h>

const char* SSID        = "VBT-AMG";
const char* PASSWORD    = "vbt12345";
const char* MQTT_BROKER = "192.168.4.1";
const int   MQTT_PORT   = 1883;
const char* TOPIC_PING  = "vbt/amg/ping";
const char* TOPIC_PONG  = "vbt/amg/pong";
const char* CLIENT_ID   = "vbt-pingpong";

const int N_MENSAJES = 1000;
const int INTERVALO_MS = 100;

WiFiClient wifi;
PubSubClient mqtt(wifi);

unsigned long t_envio[N_MENSAJES];
long rtt[N_MENSAJES];
int recibidos = 0;
int enviados = 0;
unsigned long ultimo_envio = 0;
bool terminado = false;

void callback(char* topic, byte* payload, unsigned int length) {
  char buf[64];
  unsigned int n = min(length, sizeof(buf) - 1);
  memcpy(buf, payload, n);
  buf[n] = '\0';
  int seq = atoi(buf);
  if (seq >= 0 && seq < N_MENSAJES && rtt[seq] < 0) {
    rtt[seq] = (long)(micros() - t_envio[seq]);
    recibidos++;
  }
}

void conectar() {
  WiFi.begin(SSID, PASSWORD);
  while (WiFi.status() != WL_CONNECTED) delay(250);
  Serial.print("WiFi OK: ");
  Serial.println(WiFi.localIP());
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(callback);
  while (!mqtt.connected()) {
    if (mqtt.connect(CLIENT_ID)) break;
    delay(500);
  }
  mqtt.subscribe(TOPIC_PONG);
  Serial.println("MQTT OK. Empieza la medida...");
}

void resumen() {
  long suma = 0, minimo = LONG_MAX, maximo = 0;
  int perdidos = 0;
  static long ordenados[N_MENSAJES];
  int m = 0;
  for (int i = 0; i < N_MENSAJES; i++) {
    if (rtt[i] < 0) { perdidos++; continue; }
    ordenados[m++] = rtt[i];
    suma += rtt[i];
    if (rtt[i] < minimo) minimo = rtt[i];
    if (rtt[i] > maximo) maximo = rtt[i];
  }
  // ordenacion simple (burbuja) suficiente para 1000 valores
  for (int i = 0; i < m - 1; i++)
    for (int j = 0; j < m - 1 - i; j++)
      if (ordenados[j] > ordenados[j + 1]) {
        long tmp = ordenados[j]; ordenados[j] = ordenados[j + 1]; ordenados[j + 1] = tmp;
      }
  Serial.println("seq,rtt_ms");
  for (int i = 0; i < N_MENSAJES; i++) {
    Serial.print(i); Serial.print(",");
    if (rtt[i] < 0) Serial.println("perdido");
    else Serial.println(rtt[i] / 1000.0, 3);
  }
  Serial.println("--- RESUMEN (ida y vuelta) ---");
  Serial.printf("Enviados: %d  Recibidos: %d  Perdidos: %d\n", N_MENSAJES, recibidos, perdidos);
  if (m > 0) {
    Serial.printf("Media:   %.3f ms\n", suma / 1000.0 / m);
    Serial.printf("Mediana: %.3f ms\n", ordenados[m / 2] / 1000.0);
    Serial.printf("p95:     %.3f ms\n", ordenados[(int)(m * 0.95)] / 1000.0);
    Serial.printf("Minimo:  %.3f ms\n", minimo / 1000.0);
    Serial.printf("Maximo:  %.3f ms\n", maximo / 1000.0);
    Serial.printf("Latencia estimada un sentido (media/2): %.3f ms\n", suma / 2000.0 / m);
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < N_MENSAJES; i++) rtt[i] = -1;
  conectar();
}

void loop() {
  mqtt.loop();
  if (terminado) return;
  unsigned long ahora = millis();
  if (enviados < N_MENSAJES && ahora - ultimo_envio >= INTERVALO_MS) {
    ultimo_envio = ahora;
    char payload[64];
    // Payload con tamano parecido a una rep real (~50 bytes)
    snprintf(payload, sizeof(payload), "%d,{\"serie\":1,\"rep\":1,\"v_media\":1.36,\"v_pico\":2.04}", enviados);
    t_envio[enviados] = micros();
    mqtt.publish(TOPIC_PING, payload);
    enviados++;
  }
  if (enviados >= N_MENSAJES && (recibidos >= N_MENSAJES || ahora - ultimo_envio > 5000)) {
    terminado = true;
    resumen();
  }
}
