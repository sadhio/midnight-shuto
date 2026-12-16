# Matsukage · 松影

Abre **[CONDUCIR.cmd](CONDUCIR.cmd)** para salir a Matsukage. La red mide unos 1,86 km. El anillo exterior recorre 1,34 km y las dos vías interiores suman otros 520 m. El Akira sigue estacionado. El progreso en Unreal es independiente de Godot.

Desde la salida, sigue recto por el túnel y toma la curva a la derecha. En el primer paso de peatones después de la curva, sigue recto para rodear el distrito o gira a la derecha para entrar en la avenida central. Desde ahí puedes girar a la izquierda para cruzar hasta el lado este. El minimapa mantiene el norte arriba. La flecha naranja indica tu orientación.

## Taller Aoba

En la avenida que conecta Aoba con Kiba, busca la **K azul** del minimapa. La entrada queda en el lado norte, a mitad de camino entre los dos cruces. También puedes detenerte y pulsar **K** para ir directamente al taller. El atajo deja la caja en neutro. Sal en reversa o pulsa **T** para volver a la avenida.

- **I** con el auto detenido en Aoba alterna entre el parabrisas y la rueda delantera derecha. Mantén el botón derecho y mueve el ratón para girar. Usa la rueda para ajustar la distancia.
- **U** con el Kitsune detenido cambia el acabado entre índigo, perla, ciruela, jade y titanio. Es gratuito. Se guarda cada selección con el progreso del conductor. Las partidas antiguas empiezan con índigo.
- **O** alterna los encuadres trasero, delantero y de seguimiento. En los dos primeros, con el auto detenido dentro del taller, mantén el botón derecho y arrastra para girar la cámara. La rueda acerca o aleja la vista. También puedes girar con el stick derecho.
- **H** oculta los indicadores y **L** conmuta los faros. Los cajones y herramientas son decorativos.

## Trabajos nocturnos

Usa **J** o **RB** con el auto detenido. Las dos actividades se hacen desde el asiento del conductor.

- **Repartos**. Al arrancar, acepta el paquete de Haru con J. Sigue el cuadrado amarillo del mapa y vuelve a pulsar J junto al cliente. El contador de metros indica distancia en línea recta. Vuelve a Matsukage para el siguiente encargo. Rin, Ken y Yui pagan respectivamente 1.500, 2.000 y 2.500 yenes más 50 XP por viaje.
- **Turno de Hikari**. Aparca en las líneas amarillas junto a Aki, en la F verde. Pulsa J para empezar a servir y otra vez cuando la aguja amarilla entre en la franja verde. El pedido rota entre 12, 16, 20 y 24 litros. Si cortas a un litro o menos del objetivo ganas 800 yenes y 25 XP. Si te mueves se cancela. Para cargar tu propio tanque usa F fuera del turno.
- **Progreso**. Cada 100 XP subes de nivel. El juego guarda saldo, XP, servicios, entregas y paquete pendiente en Saved/SaveGames/Matsukage.txt. Los turnos a medias y la posición del auto no se guardan. Todavía no hay tiendas para gastar el saldo en Unreal.

Los 28 transeúntes siguen recorridos de acera y usan paraguas con lluvia. Hay cinco personajes de trabajo. Todos son modelos articulados sencillos, sin colisión ni conversación libre.

Ejecuta **./VerificarTrabajos.ps1** desde Unreal para probar los encargos, la cancelación, la precisión del surtidor y el guardado de prueba en Saved/Tests/ShiftTest.txt. La prueba coloca el auto en cada parada y genera capturas de la partida.

## Noche de lluvia

Circula por la **izquierda**. En el anillo exterior hay 18 vehículos en ambos sentidos. Los taxis, sedanes y furgonetas siguen el anillo y frenan si tienen otro vehículo delante. Las dos calles interiores quedan libres para practicar.

**Hikari Oil** queda a la izquierda tras la primera curva, antes del cruce. La F verde marca la gasolinera. El tablero muestra la distancia en línea recta. Entra por el lateral abierto y detente entre las líneas amarillas. Mantén F o X del mando para repostar. El depósito admite 50 L y se llena a 4 L/s. Por ahora es gratis, con consumo acelerado para probar el circuito. Si se agota, pulsa R para recibir asistencia en el surtidor.

Kiba tiene almacenes y muelles de carga, Sumire tiene locales de comida con faroles y Aoba tiene torres de luz fría. P alterna la lluvia y su sonido. El asfalto conserva su acabado mojado y la adherencia permanece igual.

| Tecla | Acción |
|---|---|
| W / S | Acelerar / frenar y luego retroceder |
| A / D | Girar. También sirven las flechas |
| Espacio | Freno de mano |
| C | Cambiar entre seguimiento, vista alta, capó, tres cuartos y conductor |
| O | Vista baja trasera, tres cuartos frontal y regreso a seguimiento. H oculta los indicadores |
| V | Entrar a la cabina o volver a la vista anterior |
| G | Alternar entre automática y manual con el coche detenido |
| Shift | Mantener pisado el embrague en manual |
| 1 a 5 / N / 6 | Seleccionar marcha, neutro o reversa con el embrague pisado |
| Q / E | Bajar o subir de marcha con el embrague pisado |
| B | Cambiar el limpiaparabrisas entre automático, rápido y apagado |
| T / R | Dar media vuelta instantánea / volver a la salida |
| L / M / H | Alternar faros, sonido del motor y lluvia, o interfaz |
| F / P | Mantener para repostar / alternar lluvia |
| Esc | Salir de la partida independiente |

Con mando se asignaron gatillos, palanca izquierda, A para frenar, Y para cambiar de cámara, B para entrar o salir de la cabina y cruceta arriba para controlar el limpiaparabrisas.

## Puesto de conducción

Pulsa **V** y después **H** para conducir sin superposiciones. El velocímetro, el tacómetro, el nivel de gasolina y la marcha siguen los valores del Kitsune. El reloj de temperatura simula el calentamiento desde el arranque. La radio es decorativa. La posición del conductor está a la derecha y el tráfico circula por la izquierda.

La mano izquierda deja el volante para cambiar de marcha y vuelve al aro. La palanca sigue la H del pomo. El indicador verde muestra la marcha engranada. SHIFT avisa al acercarse al límite de revoluciones.

### Primera salida en manual

1. El juego arranca en automático. Detente y pulsa **G** para pasar a MT5 en punto muerto.
2. Mantén **Shift**, pulsa **1**, empieza a acelerar con **W** y suelta Shift. El embrague se acopla progresivamente. La barra EMB indica cuánto está pisado.
3. Para cambiar, suelta W, mantén Shift, pulsa **2** y vuelve a acelerar al soltar Shift. Puedes seleccionar las cinco marchas directamente o usar Q y E.
4. Frena con **S** y pisa Shift antes de detenerte para evitar que se cale. Si se cala, vuelve a pisar Shift para arrancar con asistencia. Para retroceder, detente, selecciona **Shift + 6** y acelera con **W**.

En mando usa cruceta abajo para cambiar de modo, LB para el embrague y cruceta izquierda o derecha para bajar o subir una posición en la secuencia R, N, 1, 2, 3, 4, 5. En manual, el gatillo izquierdo solo frena. Los cambios sin embrague, la reversa en marcha y las reducciones con exceso de RPM se bloquean. El embrague es digital con acople gradual y la velocidad máxima sigue siendo 88 km/h.

El modo AUTO responde a la lluvia y a las zonas cubiertas. HI mantiene el barrido y OFF deja que se acumulen gotas. Al apagarlo las escobillas completan el ciclo y vuelven a la base. Pulsa P para cambiar el clima. El cristal y las gotas emplean refracción de pantalla. AcabadoInterior.py genera los materiales de vidrio, gotas y cuero.

[Escuchar una muestra estéreo de lluvia](Saved/Lluvia.wav). El primer segundo representa la vista exterior, los dos siguientes la cabina, después se simula el paso bajo techo y al final se apaga la lluvia. La muestra usa el sintetizador del juego sin mezclar el motor.

El retrovisor usa una cámara orientada hacia atrás. Se actualiza únicamente en la vista del conductor, hasta 20 veces por segundo y con una resolución de 512 × 144. El modelo de la cabina sustituye a la carrocería opaca solo mientras estás dentro.

![Interior del Kitsune en Matsukage](Saved/Shots/Cabina.png)

![Kitsune en Hikari](Saved/Shots/Hikari.png)

## Abrir el proyecto

1. Este equipo ya tiene Unreal Engine 5.9. En otro equipo, instálalo desde la biblioteca de Epic Games Launcher.
2. Con el editor cerrado, ejecuta ABRIR.cmd. Para una instalación personalizada también puedes arrastrar UnrealEditor.exe sobre ABRIR.cmd.
3. El acceso abre `/Game/Shoto/Matsukage_Tokyo` con DirectX 12 y Shader Model 6. Pulsa Play y haz clic en la vista para conducir. Las calles nuevas aparecen al iniciar la partida. Para compilar el módulo C++ se necesitan las herramientas de Visual Studio para Unreal, Windows SDK y .NET Framework Developer Pack 4.8.1. Ambos accesos compilan si falta la DLL. Se conserva Matsukage_Drive con la avenida original de 160 m.
4. Tokyo.cpp define los tramos, las curvas de 36 m de radio y la decoración. Kitsune.cpp consulta esa misma red para el minimapa y los límites arcade. Conectar.py genera el nivel desde Drive y cambia las mallas del fondo. Ejecutarlo de nuevo sobrescribe Tokyo. Materiales.py habilita Nanite y las mallas instanciadas.

## Capturas de Unreal

[Galería de conducción y vistas del distrito](Galeria.html). Con el editor cerrado y el módulo compilado, ejecuta desde esta carpeta en PowerShell:

- `./VerificarManual.ps1` conduce en Aoba, prueba el embrague, calado, rearranque, cinco relaciones, bloqueos y reversa. Genera Quinta y Manual.
- `./VerificarCabina.ps1` comprueba volante, relojes, retorno de las escobillas, cámara y niveles de lluvia. Actualiza cinco capturas y el WAV de muestra. Cabina.py reconstruye los materiales de cabina y retrovisor. Guante.py genera la malla de las palmas.
- `./VerificarHikari.ps1` comprueba la carga de tráfico, lluvia y pintura. Conduce en Matsukage, coloca el auto en la aproximación a Hikari y prueba la entrada, el frenado y la carga. Reemplaza las cuatro capturas siguientes.
- `./VerificarTokyo.ps1` recorre el anillo sin tráfico y tres giros interiores. Reemplaza las ocho capturas siguientes.
- `./VerificarConduccion.ps1` prueba el tramo original. Con `-SoloRegistro` se revisan los registros existentes.

Night.cpp controla el tráfico, la lluvia y los acabados del auto. Nocturno.py reconstruye los tres materiales locales desde Unreal. No hace falta ejecutarlo para jugar.

Con el editor cerrado, abre PowerShell dentro de esta carpeta y ejecuta

```powershell
& "$env:USERPROFILE\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\Shoto.uproject" "-ExecutePythonScript=$PWD\Captura.py" -dx12 -sm6 -RenderOffscreen -unattended -nosound -NoP4
```

Las siete vistas de 1920 × 1080 se guardan en `Saved/Shots`. La cámara cambia temporalmente sin guardar sus posiciones. El registro `Saved/Logs/Shoto.log` muestra el mapa, las variables de Lumen y el resultado de la captura. Para validar los mapas en vez de tomar imágenes, sustituye Captura.py por Verificar.py.

Los scripts CrearCalle, Noche, Distrito, Acabados y Llantas son herramientas de construcción por etapas. Materiales crea copias locales compatibles con Nanite. PrepararConduccion genera Drive a partir del mapa estático Matsukage_96. No hace falta volver a ejecutarlos para jugar.

Preview.png es una referencia renderizada en Godot. Para regenerar los archivos de SourceArt desde la raíz se usa Godot 4.8 con --path . --script res://tests/matsukage.gd. Esto sobrescribe el GLB, las luces y la referencia, sin sustituir los activos ya importados.

Procedencia de edificios, auto y superficies en [créditos](../assets/ATTRIBUTIONS.md). El nivel tiene colisión básica de calzada y no incluye todavía colisiones individuales de edificios.

## Carrocería del Kitsune II

Matsukage_Tokyo utiliza la carrocería nueva al jugar. La galería conserva tomas históricas y los mapas anteriores conservan la malla original. Cambié la silueta por la de un cupé más anguloso, manteniendo ejes, radio de rueda y controles. Las llantas de cinco radios dobles y aro de aluminio giran con cada rueda. Los pasos de rueda tienen un reborde plegado y los proyectores delanteros llevan lentes convexas. El capó baja suavemente hacia el paragolpes y las esquinas se curvan hacia los faros. Los cristales ligeramente ahumados permiten ver el volante a la derecha, las butacas y la consola. Las cámaras exterior e interior comparten el volante, la palanca y los guantes. Al cambiar de marcha, la mano izquierda sigue el recorrido de la palanca y vuelve al aro. La derecha mantiene el giro. El casco y el torso permanecen fijos. Los limpiaparabrisas exteriores están en reposo. Los de la cámara interior conservan su animación.

La pintura combina una base metálica con partículas finas y una capa de barniz de rugosidad variable. La goma lleva un dibujo de ranuras diagonales y anillos laterales que gira con la rueda. Las pinzas rojas acompañan la dirección mientras los discos giran dentro de ellas.

Para regenerar el modelo, ejecuta KitsuneBody.py con el intérprete de Python de Unreal. Escribe Saved/KitsuneII.glb y al ejecutarse dentro del editor también importa las trece piezas en Content/Shoto/K2. CheckKitsune.py comprueba índices, normales, superficie de los triángulos del GLB, posición del piloto y dimensiones de las ruedas. K2Finishes.py y K2Windows.py generan los materiales con -AllowCommandletRendering. Los activos ya están incluidos y puedes jugar sin regenerarlos.

## Comparar versiones

Abre [Galería](Galeria.html) y elige Frente para comparar la nariz del Kitsune, Cristales para mirar dentro del cupé, Cambio de marcha para comparar la posición de las manos con Giro del volante, Frenos para ver la pinza delantera, Ciruela para comparar la geometría en el taller, Kiba para comparar la calle o Turno para comparar el Kitsune en Hikari. Mueve el control bajo la foto. A la izquierda se muestra la versión actual completa. Al desplazarlo hacia la derecha aparece la captura anterior desde la misma cámara. El clic amplía la versión actual.

Los materiales de Superficies.py están incluidos en Content/Shoto/Acabados. El asfalto usa coordenadas del mundo en centímetros para mantener la escala en curvas e intersecciones. Las zonas de agua alteran el brillo y el relieve, y se conservan al apagar las partículas de lluvia. Las vitrinas simulan estanterías con paralaje según la cámara. No contienen interiores transitables.

Para regenerar esos cuatro materiales desde la carpeta Unreal usa UnrealEditor-Cmd.exe con Shoto.uproject y los argumentos -run=pythonscript -AllowCommandletRendering -script=Superficies.py (ruta absoluta al script). VerificarTrabajos.ps1 comprueba que se carguen los cuatro en la escena.
