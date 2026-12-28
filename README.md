# TFG · Sistema distribuido de Velocity Based Training sobre ESP32

Sistema local y configurable de captación, transmisión y visualización en
tiempo real de métricas de Velocity Based Training. Un ESP32 con MPU6050
detecta repeticiones y publica velocidad media y pico por MQTT; el servidor
reparte los datos por WebSocket a una PWA.

## Arquitecturas

- `Previos`: sketches usados durante el desarrollo: conexión MQTT, envío
  raw del MPU6050 y escaneo I2C.
- `OpcionA`: sensor ESP32 y servidor en Raspberry Pi con Mosquitto,
  FastAPI, SQLite, Nginx y PWA con histórico.
- `OpcionB`: sensor y servidor en dos ESP32. El servidor crea el AP
  `VBT-AMG`, actúa como broker PicoMQTT y sirve la PWA desde LittleFS.
- `ESP32VBT_OpcionC`: un único ESP32 sensa, crea el AP, actúa como broker y
  sirve la PWA.
- `ComparativaAvsB`: sketches y resultados de la comparativa de latencia.

## Coste de la electrónica principal

Precios pagados: opción A 82,92 €, opción B 12,18 € y opción C 6,93 €.
La impresión 3D se considera despreciable y la alimentación se reutilizó.

## Diferencias de firmware

El sensor de A/B integra en rectangular y atenúa la velocidad por 0,95
cuando la aceleración neta no es positiva; su topic raw envía `ax`, `ay`,
`az` y `mag`. La opción C integra en rectangular sin atenuación 0,95,
limita la velocidad a cero por abajo y envía solo `mag` en raw.

## Entorno

Arduino IDE 2.x, core ESP32 3.3.12, placa ESP32 Dev Module y serie a
115200. Librerías: MPU6050 de Electronic Cats, PubSubClient, ArduinoJson,
PicoMQTT, ESP32Async ESPAsyncWebServer 3.12.1, AsyncTCP 3.6.1 y plugin
arduino-littlefs-upload 1.6.4.

En B y C hay que subir el sketch y, aparte, la carpeta `data/` a LittleFS.

## Seguridad y alcance

El sistema trabaja en red local o AP propio, sin nube ni datos personales.
MQTT va sin cifrar en ese alcance; TLS y autenticación quedan para una
posible versión en red compartida o nube. No se incluyen credenciales WiFi
personales. La clave `vbt12345` es la clave de demostración del AP propio.

Quedan fuera la validación de precisión frente a encoder, el procesado
avanzado y la estimación de RM, la nube y el multiusuario.

## Modelos 3D de terceros

No se redistribuyen archivos STL. Carcasa ESP32 de i-BoxIt, clip para barra
de Nickomode (CC BY) y carcasa MPU6050 GY-521 de Hrutvik Owal
(CC BY-NC-ND).
