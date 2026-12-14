@echo off
setlocal
set "GODOT_EXE=C:\Users\sadhi\.codex\tools\godot-4.8\Godot_v4.8-stable_win64.exe"
if not exist "%GODOT_EXE%" (
  echo No se encontro Godot 4.8 en:
  echo %GODOT_EXE%
  echo.
  echo Descargalo desde https://godotengine.org/download/windows/
  pause
  exit /b 1
)
start "Godot - Midnight Shoto" "%GODOT_EXE%" --editor --path "%~dp0."
endlocal
