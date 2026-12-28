# Latencia A — tercera pasada, con navegador abierto (24-12-2026)

Condiciones: Raspberry  IP local de la Raspberry, sensor IP local del sensor en WiFi de
casa, ping-pong 1000 mensajes cada 100 ms, navegador abierto en la PWA
de la Raspberry durante toda la pasada.

- Enviados: 1000, recibidos: 1000, perdidos: 0
- Media ida y vuelta: 37.007 ms
- Mediana: 15.238 ms
- p95: 32.222 ms
- Minimo: 7.788 ms
- Maximo: 1857.054 ms
- Latencia estimada un sentido (media/2): 18.503 ms

Observaciones:
- Una parada larga en seq 793-812 (1857->90 ms), resto sin rachas
  grandes; p95 mucho mejor que en las pasadas sin navegador (32 frente
  a 114-118 ms), pero mediana algo peor (15,2 frente a 13,4-13,6 ms).
- Las paradas aparecen con y sin navegador: no dependen del cliente
  web, sino del tramo WiFi domestico.
- Resumen A (3 pasadas): medianas 13,4-15,2 ms, medias 37-51 ms por
  las paradas, 0 perdidos en 3000 mensajes.
- Resumen B (3 pasadas): medianas 10,1-10,6 ms, medias 12,0-13,1 ms,
  p95 21-23 ms, 0 perdidos. Unica parada de 451 ms al abrir la PWA.
