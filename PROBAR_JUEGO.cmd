@echo off
setlocal
set "GODOT_CONSOLE=C:\Users\sadhi\.codex\tools\godot-4.8\Godot_v4.8-stable_win64_console.exe"
if not exist "%GODOT_CONSOLE%" (
  echo No se encontro Godot 4.8.
  pause
  exit /b 1
)
"%GODOT_CONSOLE%" --headless --fixed-fps 60 --path "%~dp0." --script "res://tests/smoke_test.gd" -- --test-mode
if errorlevel 1 (
  echo.
  echo Las pruebas encontraron un problema.
) else (
  echo.
  echo Todas las pruebas terminaron correctamente.
)
pause
endlocal
