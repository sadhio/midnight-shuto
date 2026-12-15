param([string]$Engine="$env:USERPROFILE\Epic Games\UE_5.9",[switch]$SoloRegistro)
$ErrorActionPreference='Stop'
$log="$PSScriptRoot\Saved\Logs\Shoto.log"
if (!$SoloRegistro) {
    & "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Shoto.uproject" /Game/Shoto/Matsukage_Tokyo -game -ShotoTour -benchmark -fps=30 -dx12 -sm6 -unattended -RenderOffscreen -ResX=1440 -ResY=810 -windowed -nosound -NoP4 -nosplash
    if ($LASTEXITCODE -ne 0) { throw "Unreal fallo con codigo $LASTEXITCODE" }
}
$data=Get-Content -LiteralPath $log -Raw
if ($data -match 'missing usage flag|Fatal error|Assertion failed|TOKYO_MAT \d+ None') { throw "Revisar materiales o errores en $log" }
foreach ($mark in @('KITSUNE_ATTACHED 2 LIGHTS 2','K2_PANEL Coach','K2_PANEL Glazing','K2_PANEL Rolling','TOKYO_RING','TOKYO_FINISH')) {
    if (!$data.Contains($mark)) { throw "Falta $mark" }
}
foreach ($id in 0..77) {
    if (!$data.Contains("TOKYO_STEP $id ")) { throw "Falta el tramo $id" }
}
foreach ($id in 0..9) {
    if (!$data.Contains("TOKYO_TURN $id ")) { throw "Falta el punto interior $id" }
}
'OK - circuito completo, tres giros urbanos, materiales y Kitsune'
