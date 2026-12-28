import asyncio
import json
import sqlite3
from contextlib import asynccontextmanager
from datetime import datetime
from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.responses import FileResponse
import paho.mqtt.client as mqtt

DB_PATH = "vbt.db"
clientes_ws: set[WebSocket] = set()
loop_principal = None
sesion_actual_id = None

def init_db():
    conn = sqlite3.connect(DB_PATH)
    c = conn.cursor()
    c.execute("""
        CREATE TABLE IF NOT EXISTS sesion (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            inicio TEXT NOT NULL
        )
    """)
    c.execute("""
        CREATE TABLE IF NOT EXISTS serie (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            sesion_id INTEGER NOT NULL,
            num_serie INTEGER NOT NULL,
            reps_totales INTEGER DEFAULT 0,
            FOREIGN KEY (sesion_id) REFERENCES sesion(id)
        )
    """)
    c.execute("""
        CREATE TABLE IF NOT EXISTS repeticion (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            serie_id INTEGER NOT NULL,
            num_rep INTEGER NOT NULL,
            v_media REAL NOT NULL,
            v_pico REAL NOT NULL,
            timestamp TEXT NOT NULL,
            FOREIGN KEY (serie_id) REFERENCES serie(id)
        )
    """)
    conn.commit()
    conn.close()

def crear_sesion() -> int:
    conn = sqlite3.connect(DB_PATH)
    c = conn.cursor()
    c.execute("INSERT INTO sesion (inicio) VALUES (?)", (datetime.now().isoformat(),))
    sid = c.lastrowid
    conn.commit()
    conn.close()
    return sid

def obtener_o_crear_serie(conn, sesion_id: int, num_serie: int) -> int:
    c = conn.cursor()
    c.execute("SELECT id FROM serie WHERE sesion_id = ? AND num_serie = ?", (sesion_id, num_serie))
    row = c.fetchone()
    if row:
        return row[0]
    c.execute("INSERT INTO serie (sesion_id, num_serie, reps_totales) VALUES (?, ?, 0)", (sesion_id, num_serie))
    return c.lastrowid

def guardar_rep_db(data: dict):
    conn = sqlite3.connect(DB_PATH)
    serie_id = obtener_o_crear_serie(conn, sesion_actual_id, data["serie"])
    c = conn.cursor()
    c.execute(
        "INSERT INTO repeticion (serie_id, num_rep, v_media, v_pico, timestamp) VALUES (?, ?, ?, ?, ?)",
        (serie_id, data["rep"], data["v_media"], data["v_pico"], datetime.now().isoformat())
    )
    c.execute("UPDATE serie SET reps_totales = ? WHERE id = ?", (data["rep"], serie_id))
    conn.commit()
    conn.close()

def actualizar_serie_db(data: dict):
    conn = sqlite3.connect(DB_PATH)
    serie_id = obtener_o_crear_serie(conn, sesion_actual_id, data["serie"])
    c = conn.cursor()
    c.execute("UPDATE serie SET reps_totales = ? WHERE id = ?", (data["reps_totales"], serie_id))
    conn.commit()
    conn.close()

async def difundir(mensaje: str):
    desconectados = []
    for ws in list(clientes_ws):
        try:
            await ws.send_text(mensaje)
        except Exception:
            desconectados.append(ws)
    for ws in desconectados:
        clientes_ws.discard(ws)

def on_connect(client, userdata, flags, reason_code, properties=None):
    print("Conectado a Mosquitto local")
    client.subscribe("vbt/amg/#")

def on_message(client, userdata, msg):
    try:
        payload = json.loads(msg.payload.decode("utf-8"))
        if msg.topic == "vbt/amg/rep":
            guardar_rep_db(payload)
        elif msg.topic == "vbt/amg/serie":
            actualizar_serie_db(payload)

        if loop_principal and clientes_ws:
            paquete = json.dumps({"topic": msg.topic, "data": payload})
            asyncio.run_coroutine_threadsafe(difundir(paquete), loop_principal)
    except Exception as e:
        print(f"Error procesando mensaje MQTT: {e}")

mqtt_client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
mqtt_client.on_connect = on_connect
mqtt_client.on_message = on_message

@asynccontextmanager
async def lifespan(app: FastAPI):
    global loop_principal, sesion_actual_id
    init_db()
    sesion_actual_id = crear_sesion()
    print(f"Base de datos SQLite lista · Sesión #{sesion_actual_id} iniciada")
    loop_principal = asyncio.get_running_loop()
    mqtt_client.connect("127.0.0.1", 1883, 60)
    mqtt_client.loop_start()
    yield
    mqtt_client.loop_stop()
    mqtt_client.disconnect()

app = FastAPI(lifespan=lifespan)

@app.get("/")
async def servir_html():
    return FileResponse("index.html")

@app.get("/manifest.json")
async def servir_manifest():
    return FileResponse("manifest.json", media_type="application/manifest+json")

@app.get("/sw.js")
async def servir_sw():
    return FileResponse("sw.js", media_type="application/javascript")

@app.get("/icon.svg")
async def servir_icon():
    return FileResponse("icon.svg", media_type="image/svg+xml")

@app.get("/api/historico")
async def obtener_historico(limite: int = 30):
    conn = sqlite3.connect(DB_PATH)
    c = conn.cursor()
    c.execute("""
        SELECT s.sesion_id, s.num_serie, r.num_rep, r.v_media, r.v_pico, r.timestamp
        FROM repeticion r
        JOIN serie s ON r.serie_id = s.id
        ORDER BY r.id DESC
        LIMIT ?
    """, (limite,))
    filas = [
        {
            "sesion": row[0],
            "serie": row[1],
            "rep": row[2],
            "v_media": row[3],
            "v_pico": row[4],
            "timestamp": row[5]
        }
        for row in c.fetchall()
    ]
    conn.close()
    return filas

@app.websocket("/ws")
async def websocket_endpoint(ws: WebSocket):
    await ws.accept()
    clientes_ws.add(ws)
    try:
        while True:
            await ws.receive_text()
    except WebSocketDisconnect:
        clientes_ws.discard(ws)
