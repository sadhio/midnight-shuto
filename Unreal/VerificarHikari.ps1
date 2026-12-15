param([string]$Engine="$env:USERPROFILE\Epic Games\UE_5.9",[switch]$SoloRegistro)
$ErrorActionPreference='Stop'
if (!$SoloRegistro) {
    & "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Shoto.uproject" /Game/Shoto/Matsukage_Tokyo -game -ShotoService -benchmark -fps=30 -dx12 -sm6 -unattended -RenderOffscreen -ResX=1440 -ResY=810 -windowed -nosound -NoP4 -nosplash
    if ($LASTEXITCODE -ne 0) { throw "Unreal fallo con codigo $LASTEXITCODE" }
}
$log=Get-ChildItem "$PSScriptRoot\Saved\Logs\Shoto*.log" | Sort-Object LastWriteTime -Descending |
    Where-Object { Select-String -LiteralPath $_.FullName -Pattern 'NIGHT_TEST' -Quiet } | Select-Object -First 1
if (!$log) { throw 'Falta el registro de ShotoService' }
if (!$SoloRegistro -and $log.Name -ne 'Shoto.log') { throw 'Fallo la prueba actual' }
$data=Get-Content -LiteralPath $log.FullName -Raw
if ($data -match 'missing usage flag|Fatal error|Assertion failed|Failed to compile Material') { throw "Revisar $log" }
foreach ($sample in @('NIGHT_READY cars=18 rain=1950 paint=M_K2Paint','K2_PANEL Coach','K2_PANEL Glazing','K2_PANEL Seals','K2_PANEL Tyres','K2_PANEL Windows','K2_PANEL Dash','K2_PANEL Buckets','K2_PANEL Stitch','K2_PANEL Driver','K2_PANEL Helmet','K2_PANEL Lip','K2_PANEL Spokes',
    'NIGHT_TEST 1\.8 .*fuel=30\.9\d added=0\.00',
    'NIGHT_TEST 4\.2 .*speed=[1-9].*added=0\.00',
    'NIGHT_TEST 11\.0 .*speed=0\.0 fuel=38\.\d+ added=8\.00',
    'NIGHT_TEST 15\.0 .*speed=0\.0 fuel=50\.00 added=19\.\d+')) {
    if ($data -notmatch $sample) { throw "Muestra inesperada en $sample" }
}
if ([regex]::Matches($data,'K2_PANEL Rolling ').Count -ne 4 -or $data -match 'K2_MISSING') {throw 'Falta una pieza del Kitsune'}
"OK - trafico, lluvia, pintura, consumo y repostaje en $($log.Name)"
