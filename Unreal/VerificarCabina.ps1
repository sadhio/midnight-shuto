param([string]$Engine="$env:USERPROFILE\Epic Games\UE_5.9",[switch]$SoloRegistro)
$ErrorActionPreference='Stop'
if (!$SoloRegistro) {
    & "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Shoto.uproject" /Game/Shoto/Matsukage_Tokyo -game -ShotoCabin -benchmark -fps=30 -dx12 -sm6 -unattended -RenderOffscreen -ResX=1440 -ResY=810 -windowed -nosound -NoP4 -nosplash
    if ($LASTEXITCODE -ne 0) { throw "Unreal fallo con codigo $LASTEXITCODE" }
}
$log=Get-Content -Raw -LiteralPath "$PSScriptRoot/Saved/Logs/Shoto.log"
if ($log -match 'missing usage flag|Fatal error|Assertion failed|Failed to compile Material|Ensure condition failed') { throw 'Revisar el registro de Unreal' }
foreach ($sample in @('CABIN_READY dials=4 wipers=2','CABIN_SAMPLE 0\.85 view=4 .*wheel=[1-9]',
    'CABIN_SAMPLE 1\.90 view=4 kmh=[1-9]',
    'CABIN_SAMPLE 3\.30 view=4 .*sweep=(0\.[1-9]|1\.)',
    'CABIN_SAMPLE 5\.80 view=4 .*sweep=0\.0[2-9]',
    'CABIN_SAMPLE 6\.80 view=0','CABIN_SAMPLE 7\.80 view=4 .*sweep=0\.02')) {
    if ($log -notmatch $sample) { throw "Falta la muestra $sample" }
}
'OK - instrumentos, volante, barrido, reposo y cambio de camara'
