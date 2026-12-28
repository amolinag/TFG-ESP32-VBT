# Latencia B — tercera pasada, con navegador abierto (23-12-2026)

Condiciones: servidor B en AP propio VBT-AMG, powerbank de 65 W.
Sensor ping-pong, 1000 mensajes cada 100 ms, payload ~50 bytes.
Navegador del movil abierto en la PWA durante toda la pasada.
El sensor no emitia datos del MPU6050: solo el ping-pong.

- Enviados: 1000, recibidos: 1000, perdidos: 0
- Media ida y vuelta: 11.997 ms
- Mediana: 10.176 ms
- p95: 23.402 ms
- Minimo: 6.296 ms
- Maximo: 60.049 ms
- Latencia estimada un sentido (media/2): 5.999 ms

Lectura: con el navegador ya conectado y en reposo, la latencia es
practicamente identica a sin navegador (media 11.997 frente a 11.999 ms).
El coste no esta en mantener el WebSocket, sino en el momento de servir
la pagina y abrir la conexion, como sugiere la racha de 451 ms de la
primera pasada. Pendiente: pasada con trafico raw a 20 Hz y reps reales,
que es la carga completa de uso.
