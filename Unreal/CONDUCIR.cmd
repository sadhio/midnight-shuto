@echo off
setlocal
set "UE=%USERPROFILE%\Epic Games\UE_5.9"
if not exist "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" set "UE=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" goto failed
if not exist "%~dp0Binaries\Win64\UnrealEditor-Shoto.dll" (
 call "%UE%\Engine\Build\BatchFiles\Build.bat" ShotoEditor Win64 Development "-Project=%~dp0Shoto.uproject" -WaitMutex
 if errorlevel 1 goto failed
)
start "Matsukage" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Shoto.uproject" /Game/Shoto/Matsukage_Tokyo -game -dx12 -sm6 -windowed -ResX=1600 -ResY=900 -nosplash
exit /b 0
:failed
echo Comprueba Unreal 5.9 y las herramientas de compilacion de C++.
pause
exit /b 1
