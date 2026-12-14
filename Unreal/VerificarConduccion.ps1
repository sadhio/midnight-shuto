param([string]$Engine="$env:USERPROFILE\Epic Games\UE_5.9",[switch]$SoloRegistro)
$ErrorActionPreference='Stop'
$log="$PSScriptRoot\Saved\Logs\Shoto.log"
if (!$SoloRegistro) {
    & "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Shoto.uproject" /Game/Shoto/Matsukage_Drive -game -ShotoTest -dx12 -sm6 -unattended -RenderOffscreen -ResX=1440 -ResY=810 -windowed -nosound -NoP4 -nosplash
    if ($LASTEXITCODE -ne 0) { throw "Unreal fallo con codigo $LASTEXITCODE" }
}
$data=Get-Content -LiteralPath $log -Raw
if ($data -match 'missing usage flag Nanite|Fatal error|Assertion failed') { throw "Revisar materiales o errores en $log" }
if ($data -notmatch 'KITSUNE_ATTACHED 49 LIGHTS 2') { throw 'Faltan piezas o luces' }
foreach ($sample in @('2\.80 speed=1[89]\d\d','4\.55 speed=0\.0','5\.95 speed=-5\d\d','11\.10 speed=2450.*Y=-[67]\d{3}','14\.40 .*X=100\.000 Y=-[23]\d{3}','16\.10 speed=2450.*Y=\d+\.')) {
    if ($data -notmatch "KITSUNE_SAMPLE $sample") { throw "Muestra fuera del rango esperado en $sample" }
}
if ($data -notmatch 'SHOTO_DRIVE_DONE Pos=X=100\.000 Y=[23]\d{3}\..*Speed=2450') { throw 'No se completo el regreso' }
'OK - piezas, luces, Nanite, aceleracion, frenado, reversa y regreso junto al Akira'
