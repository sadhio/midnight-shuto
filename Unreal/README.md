# Matsukage · 松影

Abre **[CONDUCIR.cmd](CONDUCIR.cmd)** para salir directamente a la avenida. En este tramo de 160 m el Kitsune tiene conducción arcade con límites de calzada. El Akira está estacionado. El RPG permanece en Godot.

| Tecla | Acción |
|---|---|
| W / S | Acelerar / frenar y luego retroceder |
| A / D | Girar. También sirven las flechas |
| Espacio | Freno de mano |
| C | Cambiar entre seguimiento, vista alta y capó |
| T / R | Dar media vuelta instantánea / volver a la salida |
| L / M / H | Alternar faros, sonido del motor o tablero |
| Esc | Salir de la partida independiente |

Con mando se asignaron gatillos, palanca izquierda, A para frenar e Y para cambiar de cámara.

![Kitsune en marcha](Saved/Shots/Marcha.png)

## Abrir el proyecto

1. Este equipo ya tiene Unreal Engine 5.9. En otro equipo, instálalo desde la biblioteca de Epic Games Launcher.
2. Con el editor cerrado, ejecuta ABRIR.cmd. Para una instalación personalizada también puedes arrastrar UnrealEditor.exe sobre ABRIR.cmd.
3. El acceso abre `/Game/Shoto/Matsukage_Drive` con DirectX 12 y Shader Model 6. Pulsa Play y haz clic en la vista para conducir. Para compilar el módulo C++ se necesitan las herramientas de Visual Studio para Unreal, Windows SDK y .NET Framework Developer Pack 4.8.1. Ambos accesos compilan si falta la DLL. Se conservan Matsukage, Matsukage_Noche y Matsukage_96 para comparar.
4. En el editor selecciona Matsukage_35mm y usa Pilot para revisar el encuadre. Para explorar libremente, mantén pulsado el botón derecho del ratón y usa WASD. El asfalto mide 10 × 160 m.

## Capturas de Unreal

[Galería de conducción y vistas del distrito](Galeria.html). Las primeras cuatro imágenes se capturan desde el juego. Para repetir la prueba, con el editor cerrado y el módulo compilado, ejecuta `./VerificarConduccion.ps1` en PowerShell desde esta carpeta. La prueba reemplaza esas cuatro capturas. Con `-SoloRegistro` revisa únicamente el último registro. Estacion.py añade el tren y el fondo urbano sobre Drive una sola vez.

Con el editor cerrado, abre PowerShell dentro de esta carpeta y ejecuta

```powershell
& "$env:USERPROFILE\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\Shoto.uproject" "-ExecutePythonScript=$PWD\Captura.py" -dx12 -sm6 -RenderOffscreen -unattended -nosound -NoP4
```

Las siete vistas de 1920 × 1080 se guardan en `Saved/Shots`. La cámara cambia temporalmente sin guardar sus posiciones. El registro `Saved/Logs/Shoto.log` muestra el mapa, las variables de Lumen y el resultado de la captura. Para validar los mapas en vez de tomar imágenes, sustituye Captura.py por Verificar.py.

Los scripts CrearCalle, Noche, Distrito, Acabados y Llantas son herramientas de construcción por etapas. Materiales crea copias locales compatibles con Nanite. PrepararConduccion genera Drive a partir del mapa estático Matsukage_96. No hace falta volver a ejecutarlos para jugar.

Preview.png es una referencia renderizada en Godot. Para regenerar los archivos de SourceArt desde la raíz se usa Godot 4.8 con --path . --script res://tests/matsukage.gd. Esto sobrescribe el GLB, las luces y la referencia, sin sustituir los activos ya importados.

Procedencia de edificios, auto y superficies en [créditos](../assets/ATTRIBUTIONS.md). El nivel tiene colisión básica de calzada y no incluye todavía colisiones individuales de edificios.
