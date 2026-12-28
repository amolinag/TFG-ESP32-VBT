# Latencia B — primera pasada (23-12-2026)

Condiciones: servidor B en AP propio VBT-AMG, alimentado con powerbank de 65 W.
Sensor con sketch ping-pong, 1000 mensajes, uno cada 100 ms, payload ~50 bytes.
Navegador del movil abierto en 192.168.4.1 solo un momento durante la pasada, segun Angel.

- Enviados: 1000, recibidos: 1000, perdidos: 0
- Media ida y vuelta: 13.086 ms
- Mediana: 10.105 ms
- p95: 21.128 ms
- Minimo: 5.989 ms
- Maximo: 451.286 ms
- Latencia estimada un sentido (media/2): 6.543 ms

Observaciones:
- Racha anomala en seq 261-265: 451, 359, 308, 209, 111 ms, decreciente.
  Patron compatible con una parada temporal del broker/servidor de ~0,45 s
  que se recupera drenando la cola. A vigilar en pasadas siguientes.
- Otros picos aislados: 68.9 ms (698), 66.4 ms (828), 64.2 ms (233), 60.3 ms (448).
- Sin perdidas pese a los picos: QoS 0 pero red local propia sin interferencias.
