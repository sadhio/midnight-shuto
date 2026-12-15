param([string]$Engine="$env:USERPROFILE\Epic Games\UE_5.9",[switch]$SoloRegistro)
$ErrorActionPreference='Stop'
if (!$SoloRegistro) {
    & "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Shoto.uproject" /Game/Shoto/Matsukage_Tokyo -game -ShotoCabin -benchmark -fps=30 -dx12 -sm6 -unattended -RenderOffscreen -ResX=1440 -ResY=810 -windowed -nosound -NoP4 -nosplash
    if ($LASTEXITCODE -ne 0) { throw "Unreal fallo con codigo $LASTEXITCODE" }
}
$log=Get-Content -Raw -LiteralPath "$PSScriptRoot/Saved/Logs/Shoto.log"
if ($log -match 'missing usage flag|Fatal error|Assertion failed|Failed to compile Material|Ensure condition failed') { throw 'Revisar el registro de Unreal' }
foreach ($sample in @('CABIN_READY dials=4 wipers=2','CABIN_SAMPLE 0\.85 view=4 .*wheel=[1-9]',
    'CABIN_SAMPLE 1\.60 view=4 kmh=39',
    'CABIN_SAMPLE 1\.90 view=4 kmh=[1-9]',
    'CABIN_SAMPLE 3\.30 view=4 .*sweep=(0\.[1-9]|1\.)',
    'CABIN_SAMPLE 5\.80 view=4 .*sweep=0\.0[2-9]',
    'CABIN_SAMPLE 6\.80 view=0','CABIN_SAMPLE 7\.80 view=4 .*sweep=0\.02',
    'GRIP_LOCK wheel=14[7-8] left=0\.0[0-2] right=0\.0[0-2]')) {
    if ($log -notmatch $sample) { throw "Falta la muestra $sample" }
}
$samples=[regex]::Matches($log,'RAIN_AUDIO sec=\d+ rms=([0-9.]+)')
if ($samples.Count -ne 6) {throw 'Faltan muestras de lluvia'}
$levels=foreach ($s in $samples) { [double]::Parse($s.Groups[1].Value,[CultureInfo]::InvariantCulture) }
if ($levels[2] -lt 50 -or $levels[4] -ge $levels[2]*0.2 -or $levels[5] -gt 1) { throw 'Nivel de lluvia inesperado' }
$pcm=[IO.File]::ReadAllBytes("$PSScriptRoot/Saved/Lluvia.pcm")
if ($pcm.Length -ne 576000) { throw 'Muestra de lluvia incompleta' }
$writer=[IO.BinaryWriter]::new([IO.File]::Create("$PSScriptRoot/Saved/Lluvia.wav"))
try {
    $writer.Write([Text.Encoding]::ASCII.GetBytes('RIFF'))
    $writer.Write([int](36+$pcm.Length))
    $writer.Write([Text.Encoding]::ASCII.GetBytes('WAVEfmt '))
    $writer.Write([int]16)
    $writer.Write([int16]1)
    $writer.Write([int16]2)
    $writer.Write([int]24000)
    $writer.Write([int]96000)
    $writer.Write([int16]4)
    $writer.Write([int16]16)
    $writer.Write([Text.Encoding]::ASCII.GetBytes('data'))
    $writer.Write([int]$pcm.Length)
    $writer.Write($pcm)
} finally { $writer.Dispose() }
'OK - instrumentos, volante, cambio, barrido, camara y atenuacion de lluvia'
