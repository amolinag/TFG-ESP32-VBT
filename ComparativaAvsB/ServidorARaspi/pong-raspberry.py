#!/usr/bin/env python3
"""
pong-raspberry.py - Devolucion ping->pong para medir la latencia de la opcion A.

Se ejecuta en la Raspberry Pi (opcion A) mientras corre el sketch
ESP32VBT_PingPong en el ESP32 sensor. Se suscribe a vbt/amg/ping y
republica el payload tal cual en vbt/amg/pong, igual que hace el
servidor B en su sketch. No toca el backend FastAPI ni la base de datos:
es un proceso aparte que se para con Ctrl+C al terminar la medida.

Uso en la Raspberry:
    python3 pong-raspberry.py

Requiere paho-mqtt, que ya usa el backend de la opcion A.
Broker local Mosquitto en 127.0.0.1:1883, QoS 0, como el resto del sistema.
"""

import paho.mqtt.client as mqtt

BROKER = "127.0.0.1"
PUERTO = 1883
TOPIC_PING = "vbt/amg/ping"
TOPIC_PONG = "vbt/amg/pong"

contador = 0


def on_connect(client, userdata, flags, reason_code, properties=None):
    # Compatible con paho-mqtt 1.x (rc entero) y 2.x (ReasonCode)
    codigo = getattr(reason_code, "value", reason_code)
    if codigo == 0:
        client.subscribe(TOPIC_PING, qos=0)
        print(f"Conectado a Mosquitto. Escuchando {TOPIC_PING} -> {TOPIC_PONG}")
        print("Lanza el sketch PingPong en el sensor. Ctrl+C para parar.")
    else:
        print(f"Error de conexion MQTT, codigo {codigo}")


def on_message(client, userdata, msg):
    global contador
    client.publish(TOPIC_PONG, msg.payload, qos=0)
    contador += 1
    if contador % 100 == 0:
        print(f"Devueltos {contador} mensajes")


def main():
    try:
        # paho-mqtt 2.x
        client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2,
                             client_id="vbt-pong-raspberry")
    except (AttributeError, TypeError):
        # paho-mqtt 1.x
        client = mqtt.Client(client_id="vbt-pong-raspberry")
    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(BROKER, PUERTO, keepalive=60)
    try:
        client.loop_forever()
    except KeyboardInterrupt:
        print(f"\nParado. Total devueltos: {contador}")
    finally:
        client.disconnect()


if __name__ == "__main__":
    main()
