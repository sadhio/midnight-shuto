# Midnight Shōtō

**Unreal Engine 5.9** · Abre [CONDUCIR.cmd](Unreal/CONDUCIR.cmd) para conducir el Kitsune en Matsukage. [Controles y requisitos](Unreal/README.md). JUGAR.cmd sigue abriendo la versión Godot.

Prototipo 3D de un RPG de conducción callejera ambientado en el Japón de los años 90. La meta es construir un mundo abierto donde conducir, trabajar, mejorar autos, aumentar la reputación y apostar contra otros corredores.

## Cómo jugar

1. Haz doble clic en `JUGAR.cmd`.
2. Pulsa **Entrar al distrito**.
3. Recorre la ciudad y acércate a los letreros de colores.
4. Pulsa **E** para interactuar.

Godot 4.8 portátil ya está preparado en este equipo. Para abrir el proyecto y aprender cómo funciona, usa `EDITAR_JUEGO.cmd`.

## Controles

Para probar tu primera carrera, avanza hasta el cruce, gira a la izquierda y sigue hasta la última avenida. Gira otra vez a la izquierda y detente en el punto rosa. Con E puedes desafiar a Akira. La apuesta más baja es de ¥1000.

- **WASD** o **flechas:** acelerar, frenar y girar.
- **Espacio:** freno de mano.
- **E:** interactuar con talleres, trabajos y carreras.
- **R:** activar o desactivar la lluvia.
- **F** alterna el filtro analógico con grano, viñeta y separación de color en los bordes.
- **H** oculta o muestra los indicadores de conducción. Los avisos de interacción siguen visibles.

Para recorrer el paso bajo nivel, gira a la derecha en el primer cruce y luego a la izquierda en la última avenida del este. El circuito de Akira también pasa por allí.
- **Mando:** stick izquierdo para girar, gatillos para acelerar/frenar, A para freno de mano, X para interactuar y Y para la lluvia.

## Qué incluye esta primera versión

- Ciudad 3D nocturna explorable con edificios japoneses detallados, calles, luces, lluvia y tráfico ambiental.
- Render Forward+ con iluminación global, reflejos, oclusión ambiental y materiales PBR.
- Auto tuner de los 90 y rival de drift con modelos 3D detallados.
- Auto jugable con conducción arcade, luces nocturnas, marchas/RPM visibles, soporte para mando y cámara en tercera persona.
- Carrera callejera contra un rival controlado por el juego.
- Apuestas de ¥1000, ¥3000 o ¥5000; el ganador se lleva el pozo.
- Dinero, experiencia, niveles y victorias.
- Taller con mejoras permanentes de motor, neumáticos y turbo.
- Trabajo en gasolinera con minijuego de precisión.
- Trabajo de mecánico con minijuego de diagnóstico.
- Guardado automático local.
- Motor con tono variable según las RPM simuladas y luces de freno dinámicas.
- Tacómetro de aguja y lluvia con ondas en el asfalto mojado.
- Nueve cruces con semáforos coordinados. El tráfico ambiental respeta las luces y guarda distancia en fila. El jugador y Akira pueden atravesar el tráfico ambiental.

Puedes ejecutar las pruebas con `PROBAR_JUEGO.cmd`. Usan una partida temporal y simulan una carrera completa contra Akira.

El distrito sigue siendo una maqueta temprana, pero los autos principales, los materiales de calle y dos edificios emblemáticos ya usan activos PBR. La arquitectura procedural se reemplazará progresivamente por módulos japoneses de mayor detalle.

## Estructura del proyecto

- `project.godot`: configuración principal.
- `main.tscn`: escena de entrada.
- `src/main.gd`: ciudad, interfaz, economía, carreras, trabajos y guardado.
- `src/player_car.gd`: conducción, cámara y auto del jugador.
- `src/rival_car.gd`: inteligencia de conducción del rival.
- `GAME_DESIGN.md`: visión completa y fases recomendadas.

## Nota sobre autos reales

Para un lanzamiento comercial no conviene usar nombres, logotipos ni diseños exactos de fabricantes sin revisar licencias. Durante el desarrollo podemos usar marcas ficticias inspiradas en la cultura automotriz de los 90 y evaluar acuerdos de licencia más adelante.

## Tecnología

El proyecto usa [Godot 4.8](https://godotengine.org/download/windows/), un motor gratuito y de código abierto. Se eligió porque permite aprender, modificar cada sistema y exportar a Windows sin pagar una suscripción.
