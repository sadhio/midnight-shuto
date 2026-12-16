param([string]$Engine="$env:USERPROFILE\Epic Games\UE_5.9",[switch]$SoloRegistro)
$ErrorActionPreference='Stop'
if (!$SoloRegistro) {
    & "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Shoto.uproject" /Game/Shoto/Matsukage_Tokyo -game -ShotoJobs -benchmark -fps=30 -dx12 -sm6 -unattended -RenderOffscreen -ResX=1440 -ResY=810 -windowed -nosound -NoP4 -nosplash
    if ($LASTEXITCODE -ne 0) { throw "Unreal fallo con codigo $LASTEXITCODE" }
}
$log=Get-ChildItem "$PSScriptRoot\Saved\Logs\Shoto*.log" | Sort-Object LastWriteTime -Descending |
    Where-Object { Select-String -LiteralPath $_.FullName -Pattern 'JOBS_END' -Quiet } | Select-Object -First 1
if (!$log) { throw 'Falta el registro de ShotoJobs' }
if (!$SoloRegistro -and $log.Name -ne 'Shoto.log') { throw 'Fallo la prueba actual' }
$data=Get-Content -LiteralPath $log.FullName -Raw
if ($data -match 'missing usage flag|Fatal error|Assertion failed|Failed to compile Material') { throw "Revisar $log" }
foreach ($sample in @('TOKYO_MAT 3 M_Ame','TOKYO_MAT 7 M_Mosaic','TOKYO_MAT 9 M_Shutter','TOKYO_MAT 13 M_Showcase',
    'EXTERIOR_DRIVER gear=1 turn=[1-9][0-9]\.[0-9] reach=0\.00 calipers=4',
    'EXTERIOR_DRIVER gear=2 turn=[1-9][0-9]\.[0-9] reach=1\.00 calipers=4',
    'AOBA_FINAL paint=4','AOBA_CHECK paint=1 cash=7600 xp=200 covered=1','JOBS_PEOPLE 33','JOBS_LOAD parcel=1','JOBS_CANCEL pumping=0 yen=0','JOBS_LOOP deliveries=3 yen=7600 xp=200','JOBS_MISS yen=1500 served=0',
    'JOBS_END yen=3100 xp=100 level=2 served=2 deliveries=1 parcel=0')) {
    if ($data -notmatch $sample) { throw "Muestra inesperada en $sample" }
}
"OK - peatones, reparto, surtidor, nivel y guardado en $($log.Name)"
