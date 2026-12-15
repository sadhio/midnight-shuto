param([string]$Engine="$env:USERPROFILE\Epic Games\UE_5.9",[switch]$SoloRegistro)
$ErrorActionPreference='Stop'
if (!$SoloRegistro) {
    & "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Shoto.uproject" /Game/Shoto/Matsukage_Tokyo -game -ShotoManual -benchmark -fps=30 -dx12 -sm6 -unattended -RenderOffscreen -ResX=1440 -ResY=810 -windowed -nosound -NoP4 -nosplash
    if ($LASTEXITCODE -ne 0) { throw "Unreal fallo con codigo $LASTEXITCODE" }
}
$log=Get-Content -Raw -LiteralPath "$PSScriptRoot/Saved/Logs/Shoto.log"
if ($log -match 'missing usage flag|Fatal error|Assertion failed|Failed to compile Material|Ensure condition failed') { throw 'Revisar el registro de Unreal' }
foreach ($check in @('0\.25 manual=1 gear=0','1\.40 manual=1 gear=1 .*stalled=1',
    '1\.95 manual=1 gear=1 clutch=1\.00 stalled=0 speed=0\.0',
    '3\.50 manual=1 gear=1 .*speed=[1-9]','5\.20 manual=1 gear=2',
    '7\.00 manual=1 gear=3','8\.60 manual=1 gear=4','9\.20 manual=1 gear=5',
    '10\.00 manual=1 gear=5','10\.70 manual=1 gear=5','11\.60 manual=1 gear=5',
    '12\.50 manual=1 gear=0','15\.90 manual=1 gear=-1 .*speed=-[1-9]',
    '17\.20 manual=0 gear=0')) {
    if ($log -notmatch "MT5 $check") {throw "Falta la muestra $check"}
}
'OK - embrague, calado, arranque, cinco marchas, bloqueos, reversa y vuelta a AT'
