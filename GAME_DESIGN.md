# Documento de diseño — Midnight Shōtō

## Visión

Un RPG 3D de autos en un Japón alternativo de 1996. El jugador empieza con un auto económico y pocos yenes. Puede ganarse la vida de manera legal, entrar a la escena callejera, formar reputación, construir una colección y dominar distintos distritos de la ciudad.

No será una simulación rígida ni un menú de carreras. La fantasía central es **vivir dentro de la cultura automotriz**: conducir hasta el taller, conocer rivales, trabajar para pagar mejoras, descubrir reuniones nocturnas y arriesgar lo ganado en una carrera.

## Pilares

1. **El auto es tu personaje.** Sus piezas, estilo, sonido, desgaste y reputación cuentan su historia.
2. **La ciudad es un lugar, no un menú.** Talleres, trabajos, tiendas y carreras se encuentran conduciendo.
3. **Riesgo con consecuencias claras.** Apostar puede acelerar el progreso o dejar al jugador trabajando para recuperarse.
4. **Progresión social.** Nivel, reputación por clubes y relaciones con rivales abren eventos distintos.
5. **Japón de los 90 con influencias globales.** Kei cars, deportivos y sedanes japoneses conviven con modelos inspirados en Europa, Estados Unidos y otros mercados.

## Ciclo principal

```text
Explorar → trabajar o competir → ganar dinero y XP → mejorar/comprar autos
    ↑                                                    ↓
    └──────── desbloquear distritos, clubes y rivales ───┘
```

## Progresión propuesta

- **Nivel de conductor:** desbloquea distritos, trabajos y categorías de eventos.
- **Reputación:** separada por clubes (drift, grip, drag, montaña y exhibición).
- **Dinero:** compra autos, piezas, combustible, reparaciones y apuestas.
- **Garaje:** colección de autos con configuraciones guardadas por separado.
- **Licencias de trabajo:** mecánico, gasolinera, reparto, taxi y remolque.

El jugador nunca debería quedar bloqueado por perder apuestas: siempre debe existir un trabajo gratuito que permita recuperarse.

## Mundo inicial

El primer distrito completo debería incluir:

- Un taller de rendimiento y uno de carrocería.
- Una gasolinera con trabajo y punto de reunión.
- Un concesionario de usados.
- Un estacionamiento para encuentros.
- Cuatro recorridos callejeros con tráfico.
- Un tramo de autopista, un barrio comercial y una zona industrial.
- Doce rivales con personalidad, auto y dificultad propios.

## Autos

Para el prototipo se usarán marcas ficticias. Familias iniciales:

- Coupé ligero de tracción trasera: **Kitsune S13**.
- Deportivo rotativo: **Hibana R7**.
- Gran turismo de seis cilindros: **Raijin GT**.
- Tracción integral de rally: **Yamaoka R4**.
- Compacto europeo: **Kronen 16V**.
- Muscle car americano: **Liberty Fox**.

Cada auto tendrá masa, potencia, relación de cambios, agarre, reparto de peso y compatibilidad de piezas. El modelo actual usa física arcade sencilla; el siguiente paso técnico será incorporar suspensión por ruedas y caja de cambios.

## Carreras y apuestas

- Circuito urbano, sprint, drag, drift, touge y persecución punto a punto.
- Apuesta acordada antes de salir; ambos participantes depositan el dinero.
- Categorías por potencia para evitar carreras imposibles.
- Rivales que recuerdan victorias y derrotas.
- Eventos de historia sin apuesta obligatoria.

En multijugador, el servidor deberá ser la autoridad sobre dinero, inventario, resultados y posición válida para reducir trampas.

## Trabajos

- **Gasolinera:** precisión y rapidez atendiendo clientes.
- **Mecánico:** diagnóstico, reparación y preparación de autos.
- **Reparto:** cuidar una carga y llegar dentro del tiempo.
- **Taxi:** conducción limpia y conocimiento de la ciudad.
- **Remolque:** recuperar vehículos dañados.

Los trabajos no deben sentirse como castigo. Cada uno puede desarrollar su propia progresión y abrir beneficios relacionados con autos.

## Fases recomendadas

### Fase 1 — Prototipo de concepto (actual)

Conducción 3D, ciudad de prueba, carrera, apuesta, dos trabajos, taller, nivel y guardado.

### Fase 2 — Sensación de conducción

- Suspensión y ruedas independientes.
- Caja automática/manual, torque y derrape controlable.
- Sonido de motor por RPM.
- Primer auto 3D detallado con interior simple.
- Control con teclado y mando.

### Fase 3 — Vertical slice de un distrito

- Mapa artístico de 1–2 km².
- Garaje, inventario de piezas y concesionario.
- Cuatro tipos de carrera, policía y daños ligeros.
- Historia inicial y doce rivales.
- Música y ambientación completa.

### Fase 4 — Multijugador pequeño

- Sesiones de 8–16 jugadores.
- Carreras privadas, reuniones y economía de prueba.
- Servidor autoritativo, cuentas y herramientas contra trampas.

### Fase 5 — Mundo persistente

Solo después de validar que el juego base es divertido: servidores persistentes, clubes, mercado entre jugadores, eventos globales y expansión de distritos. Un MMORPG completo es un proyecto grande; construirlo por capas evita rehacer los sistemas más caros.

## Próximo bloque de desarrollo

La prioridad recomendada es mejorar la sensación del auto: suspensión visible, derrape más natural, caja de cambios, sonido por RPM y soporte para mando. Después se incorpora un modelo 3D original del Kitsune y se diseña el primer recorrido con identidad propia.
