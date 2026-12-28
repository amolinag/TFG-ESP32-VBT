# Latencia A — primera pasada, sin navegador (24-12-2026)

Condiciones: Raspberry en IP local de la Raspberry, Mosquitto + pong-raspberry.py.
Sensor en WiFi de casa con IP  IP local del senso, ping-pong 1000 mensajes
cada 100 ms, payload ~50 bytes. Sin navegador abierto, segun Angel.

- Enviados: 1000, recibidos: 1000, perdidos: 0
- Media ida y vuelta: 43.077 ms
- Mediana: 13.559 ms
- p95: 114.157 ms
- Minimo: 7.060 ms
- Maximo: 1371.715 ms
- Latencia estimada un sentido (media/2): 21.539 ms

Observaciones:
- Varias paradas temporales con drenaje de cola, patron decreciente:
  seq 21-26 (411->113 ms), 191-196 (404->113), 479-494 (1372->29),
  532-537 (508->71), 540-557 (1269->65), 780-784 (387->112).
- La mediana (13,6 ms) es parecida a la B (10,1-10,6 ms), pero la cola
  es mucho peor: p95 114 ms frente a 21-23 ms en B.
- Hipotesis: el tramo por el router de casa (WiFi compartida, ahorro de
  energia del cliente, interferencias) introduce paradas que en la B,
  con AP propio dedicado, no aparecen salvo al conectar un cliente.
  Repetir pasadas para ver si las paradas son sistematicas.
