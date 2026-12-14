@echo off
setlocal
set "EDITOR=%~1"
if not defined EDITOR for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.9" /v InstalledDirectory 2^>nul') do set "EDITOR=%%B\Engine\Binaries\Win64\UnrealEditor.exe"
if not defined EDITOR if exist "%USERPROFILE%\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" set "EDITOR=%USERPROFILE%\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
if not defined EDITOR set "EDITOR=%ProgramFiles%\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%EDITOR%" (
 echo Instala Unreal Engine 5.9 desde Epic Games o arrastra UnrealEditor.exe sobre este archivo.
 pause
 exit /b 1
)
if not exist "%~dp0Binaries\Win64\UnrealEditor-Shoto.dll" (
 for %%I in ("%EDITOR%") do call "%%~dpI..\..\Build\BatchFiles\Build.bat" ShotoEditor Win64 Development "-Project=%~dp0Shoto.uproject" -WaitMutex
 if errorlevel 1 goto failed
)
if not exist "%~dp0Content\Shoto\Matsukage.umap" (
 "%EDITOR%" "%~dp0Shoto.uproject" -ExecutePythonScript="%~dp0CrearCalle.py" -log
 if errorlevel 1 goto failed
)
if not exist "%~dp0Content\Shoto\Matsukage.umap" goto failed
set "MAP=Matsukage"
if exist "%~dp0Content\Shoto\Matsukage_Noche.umap" set "MAP=Matsukage_Noche"
if exist "%~dp0Content\Shoto\Matsukage_96.umap" set "MAP=Matsukage_96"
if exist "%~dp0Content\Shoto\Matsukage_Drive.umap" set "MAP=Matsukage_Drive"
if exist "%~dp0Content\Shoto\Matsukage_Tokyo.umap" set "MAP=Matsukage_Tokyo"
start "" "%EDITOR%" "%~dp0Shoto.uproject" /Game/Shoto/%MAP% -dx12 -sm6
exit /b 0
:failed
echo Revisa Saved\Logs\Shoto.log antes de volver a abrir el proyecto.
pause
exit /b 1
