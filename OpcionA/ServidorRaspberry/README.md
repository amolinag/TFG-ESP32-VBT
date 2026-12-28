# Servidor Raspberry Pi · Opción A

Código original desplegado en la Raspberry Pi:

- `backend/server.py`: FastAPI/Uvicorn, cliente MQTT con paho-mqtt,
  SQLite (`vbt.db`), `/api/historico`, WebSocket `/ws` y servicio de los
  archivos de la PWA.
- `pwa`: `index.html`, `manifest.json`, `sw.js` e `icon.svg`.
- `config/mosquitto-vbt.conf`: broker MQTT local en el puerto 1883.
- `config/nginx-vbt.conf`: Nginx en el puerto 80 como proxy hacia Uvicorn.
- `config/vbt-server.service`: servicio systemd original.

En el despliegue, `server.py` y los archivos de `pwa` conviven en
`~/vbt-server`, porque el backend los sirve con rutas relativas. La base de
datos `vbt.db` y el entorno virtual `venv` no se incluyen en el repositorio.

Instalación orientativa:

```bash
sudo apt install mosquitto mosquitto-clients nginx python3-venv
sudo cp config/mosquitto-vbt.conf /etc/mosquitto/conf.d/vbt.conf
sudo systemctl restart mosquitto

mkdir -p ~/vbt-server
cp backend/server.py backend/requirements.txt ~/vbt-server/
cp pwa/index.html pwa/manifest.json pwa/sw.js pwa/icon.svg ~/vbt-server/
python3 -m venv ~/vbt-server/venv
~/vbt-server/venv/bin/pip install -r ~/vbt-server/requirements.txt

sudo cp config/nginx-vbt.conf /etc/nginx/sites-available/vbt
sudo ln -sf /etc/nginx/sites-available/vbt /etc/nginx/sites-enabled/vbt
sudo nginx -t && sudo systemctl restart nginx

sudo cp config/vbt-server.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now vbt-server
```

Ajustar usuario y rutas del servicio si se despliega en otra cuenta. El
sensor debe apuntar a la IP local de la Raspberry; conviene reservarla en el
router para que no cambie por DHCP.
