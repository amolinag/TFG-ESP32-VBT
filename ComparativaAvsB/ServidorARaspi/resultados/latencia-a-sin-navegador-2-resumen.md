# Latencia A — segunda pasada, sin navegador (24-12-2026)

Condiciones: Raspberry IP local de la Raspberry, sensor IP local del sensor en WiFi de
casa, ping-pong 1000 mensajes cada 100 ms, sin navegador abierto.

- Enviados: 1000, recibidos: 1000, perdidos: 0
- Media ida y vuelta: 51.404 ms
- Mediana: 13.424 ms
- p95: 118.264 ms
- Minimo: 7.598 ms
- Maximo: 1837.777 ms
- Latencia estimada un sentido (media/2): 25.702 ms

Observaciones:
- Paradas temporales repetidas: seq 294-302 (360->73 ms),
  563-579 (1475->38), 793-798 (435->112), 823-842 (1838->88),
  863-867 (320->95). Patron decreciente de drenaje de cola.
- Confirma la primera pasada: mediana ~13,5 ms estable, cola muy mala
  (p95 ~115-118 ms) por el tramo WiFi domestico, no por la Raspberry.
- Comparativa B sin navegador: media 11,999 ms, mediana 10,617 ms,
  p95 21,872 ms, maximo 76,189 ms.
