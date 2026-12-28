# Run the final executable with a separate user directory. No desktop input.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Windows,
    [Parameter(Mandatory)][string]$Output,
    [ValidateSet('Full','Quick','Checkpoint','Challenge','Desk','Pointer','Loss','Choice','Audio','Film')]
    [string]$Trial = 'Full',
    [ValidateRange(960,3840)][int]$Width = 1600,
    [ValidateRange(540,2160)][int]$Height = 900,
    [ValidateRange(0,3)][int]$Quality = 2,
    [ValidateSet('sk','en')][string]$Language = 'sk',
    [switch]$Native,
    [switch]$Direct,
    [switch]$Dx11
)
$ErrorActionPreference = 'Stop'
$Root = (Resolve-Path -LiteralPath $Windows).Path
$File = if ($Direct) { 'Protisvit/Binaries/Win64/Protisvit-Win64-Shipping.exe' } else { 'Protisvit.exe' }
$Program = (Resolve-Path -LiteralPath (Join-Path $Root $File)).Path
if (Test-Path -LiteralPath $Output) { throw 'Select an unused output directory for this replay.' }
if ($Width/$Height -lt 1.33) { throw 'Choose a landscape resolution at least 4:3.' }
$Target = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if ($Target.StartsWith($Root.TrimEnd('\','/') + '\',[StringComparison]::OrdinalIgnoreCase)) {
    throw 'Keep test profiles outside the distribution.'
}
$State = (New-Item -ItemType Directory -Path $Target).FullName
$Folder = Join-Path $State 'Saved/Proof'
$Runs = switch ($Trial) {
    'Checkpoint' { 'Split'; 'Resume' }
    'Challenge' { 'Full'; 'Inversion' }
    default { $Trial }
}
foreach ($Part in $Runs) {
    $Settings = @(
        '-windowed', '-RenderOffscreen', '-Unattended', '-NoSplash', '-NoTrace',
        '-NoLiveCoding', '-NoP4', '-CoreLimit=6', '-NumShaderCompileWorkers=4',
        "-ResX=$Width", "-ResY=$Height", ('-UserDir="' + $State + '"'),
        "-V6Proof=$Part", "-V6Quality=$Quality"
    )
    if ($Language -eq 'en') { $Settings += '-V6English' }
    if ($Native) { $Settings += '-V6Native' }
    if ($Dx11) { $Settings += '-dx11' } else { $Settings += '-dx12' }
    if ($Part -eq 'Audio') {
        $Settings += @('-DeterministicAudio','-Deterministic','-FPS=30')
    } else {
        $Settings += '-NoSound'
    }
    $Watch = [Diagnostics.Stopwatch]::StartNew()
    $Game = Start-Process -FilePath $Program -ArgumentList $Settings -PassThru -WindowStyle Hidden -WorkingDirectory (Split-Path $Program -Parent)
    $Limit = if ($Part -eq 'Film') { 5400000 } else { 1200000 }
    if (-not $Game.WaitForExit($Limit)) { throw "Timeout for $Part, process $($Game.Id)" }
    $Watch.Stop()
    $Table = Join-Path $Folder "$Part.csv"
    if ($Game.ExitCode -ne 0 -or -not (Test-Path -LiteralPath $Table)) {
        throw "Missing $Part replay or process failed with exit code $($Game.ExitCode)"
    }
    $Events = @(Import-Csv -LiteralPath $Table)
    $Result = $Events[-1]
    if ($Result.event -cne 'PASS' -or $Events[0].event -cne 'started') {
        throw "$Part failed during $($Result.event) at frame $($Result.frame)"
    }
    if ($Part -in 'Full','Inversion','Choice','Loss','Quick','Resume','Film') {
        $Film = if ($Part -eq 'Quick') { 0 } else { 63 }
        if ($Result.page -ne '12' -or $Result.kills -ne '37' -or [int]$Result.film -ne $Film -or
            ($Events.event -notcontains 'ending') -or [int]$Result.banks -lt 10) {
            throw "$Part did not reach the expected ending."
        }
    }
    if ($Part -eq 'Audio') {
        $Wave = Get-Item -LiteralPath (Join-Path $Folder 'Output.wav')
        if ($Wave.Length -lt 1200000) { throw 'Short audio capture' }
    }
    $Still = if ($Part -eq 'Film') { 'reel_00000.png' } else { "$Part*.png" }
    $Images = @(Get-ChildItem -LiteralPath $Folder -File -Filter $Still)
    if (-not $Images.Count) { throw "No images in $Part" }
    foreach ($Image in $Images) {
        $InputStream = $Image.OpenRead()
        try {
            $Header = New-Object byte[] 24
            if ($InputStream.Read($Header,0,24) -ne 24) { throw 'Invalid PNG image.' }
            [array]::Reverse($Header,16,4)
            [array]::Reverse($Header,20,4)
            if ($Header[0] -ne 137 -or [BitConverter]::ToInt32($Header,16) -ne $Width -or
                [BitConverter]::ToInt32($Header,20) -ne $Height) { throw "Wrong size for $($Image.Name)" }
        } finally { $InputStream.Dispose() }
    }
    if ($Part -eq 'Film') {
        $Images = @(Get-ChildItem -LiteralPath $Folder -File -Filter 'reel_*.png')
        if ($Images.Count -ne ([int]$Result.frame - 45)) { throw 'Missing video frames.' }
        $Pcm = Get-Item -LiteralPath (Join-Path $Folder 'Ambience.s16')
        if ($Pcm.Length -ne [int]$Result.frame * 6400) { throw 'Unexpected PCM length.' }
    }
    [pscustomobject]@{
        Trial = $Part
        Result = $Result.event
        Images = $Images.Count
        Frames = [int]$Result.frame
        Kills = [int]$Result.kills
        Shots = [int]$Result.shots
        Banks = [int]$Result.banks
        Falls = [int]$Result.falls
        Runtime = [math]::Round($Watch.Elapsed.TotalSeconds,2)
    }
}
