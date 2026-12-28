# Run the Protisvit 1.0 game module in the editor executable, using an isolated profile.
# The editor module must already be built. Keep the full editor log and all profiling output private. Export numbers with ReviewFrames.py.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Editor,
    [Parameter(Mandatory)][string]$Project,
    [Parameter(Mandatory)][string]$Output,
    [ValidateSet(0,1,2,3)][int]$Quality = 2,
    [ValidateSet(1280,1600,1920,2560)][int]$Width = 1600,
    [switch]$WriteImages
)
$ErrorActionPreference = 'Stop'
$EngineExe = (Resolve-Path -LiteralPath $Editor).Path
$GameFile = (Resolve-Path -LiteralPath $Project).Path
if ((Split-Path -Leaf $EngineExe) -ne 'UnrealEditor.exe' -or
    (Split-Path -Leaf $GameFile) -ne 'Protisvit.uproject') { throw 'Expected UnrealEditor.exe and Protisvit.uproject' }
$Folder = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if ((Test-Path -LiteralPath $Folder) -or $Folder.StartsWith((Split-Path -Parent $GameFile) + '\',[StringComparison]::OrdinalIgnoreCase)) {
  throw 'Use an unused folder outside the game project.'
}
$Height = $Width * 9 / 16
$Profile = (New-Item -ItemType Directory -Path $Folder).FullName
$Arguments = @(
    ('"' + $GameFile + '"'), '-game', '-windowed', '-RenderOffscreen', '-Unattended',
    '-NoSplash', '-NoTrace', '-NoLiveCoding', '-NoP4', '-NoSound', '-NoAnalytics',
    '-CoreLimit=6', '-NumShaderCompileWorkers=4', '-dx12', '-NoVSync',
    "-ResX=$Width", "-ResY=$Height", ('-UserDir="' + $Profile + '"'),
    ('-Abslog="' + $Profile + '\run.log"'), '-V6Native', '-V6Proof=Quick', "-V6Quality=$Quality",
    '-V6Measure', '-csvCaptureFrames=3180', '-csvGpuStats'
)
if ($WriteImages) { $Arguments += '-V6WriteImages' }
$Clock = [Diagnostics.Stopwatch]::StartNew()
$Run = Start-Process -FilePath $EngineExe -ArgumentList $Arguments -WindowStyle Hidden -PassThru
if (-not $Run.WaitForExit(900000)) { throw "Still running, inspect editor PID $($Run.Id)" }
$Clock.Stop()
if ($Run.ExitCode -ne 0) { throw "Editor exit code $($Run.ExitCode). Inspect local log." }
$Final = Import-Csv -LiteralPath (Join-Path $Profile 'Saved\Proof\Quick.csv') | Select-Object -Last 1
if ($Final.event -ne 'PASS' -or $Final.kills -ne '37' -or $Final.salon -ne 6) { throw 'Unexpected route.' }
$Shots = @(Get-ChildItem -LiteralPath (Join-Path $Profile 'Saved\Proof') -File -Filter 'Quick*.png')
if ([bool]$Shots.Count -ne [bool]$WriteImages) { throw 'Unexpected screenshot output.' }
$Captures = @(Get-ChildItem -LiteralPath $Profile -File -Recurse -Filter '*.csv' | Where-Object { $_.Name -ne 'Quick.csv' })
[pscustomobject]@{
  Screens = $Shots.Count
  EditorExit = $Run.ExitCode
  Graphics = $Quality
  Size = "$Width x $Height"
  Result = $Final.event
  Frames = [int]$Final.frame
  Kills = [int]$Final.kills
  Seconds = [Math]::Round($Clock.Elapsed.TotalSeconds,2)
  Files = $Captures.Count
  Bytes = ($Captures | Measure-Object -Property Length -Sum).Sum
}
