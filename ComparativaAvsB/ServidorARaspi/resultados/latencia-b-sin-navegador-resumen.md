# Latencia B — segunda pasada, sin navegador (23-12-2026)

Condiciones: servidor B en AP propio VBT-AMG, powerbank de 65 W.
Sensor ping-pong, 1000 mensajes cada 100 ms, payload ~50 bytes.
Sin abrir el navegador en ningun momento.

- Enviados: 1000, recibidos: 1000, perdidos: 0
- Media ida y vuelta: 11.999 ms
- Mediana: 10.617 ms
- p95: 21.872 ms
- Minimo: 6.105 ms
- Maximo: 76.189 ms
- Latencia estimada un sentido (media/2): 5.999 ms

Comparacion con la primera pasada (navegador abierto un momento):
media 13.086 -> 11.999 ms; maximo 451.286 -> 76.189 ms; p95 similar.
La racha de ~450 ms no se repitio sin navegador: compatible con que
servir la PWA y abrir el WebSocket compite con el broker por la CPU.
