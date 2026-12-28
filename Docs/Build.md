# Building Protisvit on Windows

The repository includes 148 ready-to-cook Unreal packages under `Content/Optics`, the Windows icon and the splash bitmap. Building the game requires a licensed Unreal Engine installation. The regular build does not download assets or require Blender, npm or Python.

## 1. Compile and cook

The verified toolchain is Unreal Engine 5.9.0, changelist 61469031, the MSVC x64 14.52 toolchain and Windows SDK 10.0.26100.0. Unreal printed a non-preferred compiler warning on this machine. Compilation and the packaged tests completed. The machine had the Visual C++ runtime already installed.

Run the following from the project directory in a Visual Studio x64 developer PowerShell session. Use a short local checkout path, the real path to your installed Engine folder and an unused directory outside the checkout for the release.

```powershell
$Engine = Read-Host 'Full path to the UE 5.9 Engine directory'
$Work = Read-Host 'New local release directory'
if (Test-Path -LiteralPath $Work) { throw 'Choose an unused directory.' }
$Work = (New-Item -ItemType Directory -Path $Work).FullName
$Project = (Resolve-Path -LiteralPath './Protisvit.uproject').Path
$Build = Join-Path $Engine 'Build/BatchFiles/Build.bat'
$Uat = Join-Path $Engine 'Build/BatchFiles/RunUAT.bat'

& $Build ProtisvitEditor Win64 Development "-Project=$Project" -WaitMutex `
    -NoHotReloadFromIDE -MaxParallelActions=4 -NoUBA
if ($LASTEXITCODE) { throw 'Editor build failed' }

& $Uat -WaitForUATMutex BuildCookRun "-project=$Project" -noP4 -platform=Win64 `
    -clientconfig=Shipping -build -cook -map=/Engine/Maps/Entry -stage -pak `
    -iostore -compressed -archive "-archivedirectory=$Work/Archive" -unattended `
    -NoCompileEditor -utf8output -nocompileuat -nodebuginfo `
    '-UbtArgs="-MaxParallelActions=4 -NoUBA"' `
    '-AdditionalCookerOptions="-CoreLimit=6 -NumShaderCompileWorkers=4 -NoSplash -Unattended -NoSound"'
if ($LASTEXITCODE) { throw 'BuildCookRun failed' }
```

The game uses the engine's blank Entry map. Starting the game instantiates `AOpticGameMode` and the museum. An empty level before Play is expected. The packaging config always cooks the Optics directory. The editor commandlet is separate from the runtime module.

The first package is under `$Work/Archive/Windows`. Keep its UBT intermediates until the next step. See Epic's [packaging guide](https://dev.epicgames.com/documentation/unreal-engine/packaging-your-project).

## 2. Prepare a portable build and verify it

These tools use the Python standard library, tested with Python 3.15.3. The working developer shell needs `cl.exe` and the MSVC `link.exe` on PATH. The release-specific linker step reads UE 5.9's existing response files. It rebuilds three units in a fresh directory, omits local debug mappings, uses a relative engine reference and leaves the original build and engine installation untouched.

```powershell
python -I -B ./Tests/TestCore.py "$Work/Core"
if ($LASTEXITCODE) { throw 'Simulation tests failed' }
python -I -B ./Tests/Portable.py $Engine "$Work/Portable"
if ($LASTEXITCODE) { throw 'Relink failed' }
python -I -B ./Tests/LicenseFiles.py $Engine "$Work/LicenseCache" "$Work/Runtime" --fetch
if ($LASTEXITCODE) { throw 'Review third-party notices' }
python -I -B ./Tests/Pack.py "$Work/Archive/Windows" "$Work/Portable" `
    "$Work/Runtime" "$Work/Check" "$Work/Release"
if ($LASTEXITCODE) { throw 'Package verification failed' }
```

`LicenseFiles.py` reads legal notices from the local installation. With `--fetch` it also requests public license text from the named upstream projects on GitHub, checking the recorded SHA-256 values. Remove that option to use an existing local cache. No game files are uploaded. Projects can change license filenames between engine releases, so re-check the files and the actual linked libraries before changing versions.

`Pack.py` includes the portable executable, game files, instructions, original font notices, runtime notices and an internal checksum list. It excludes manifests, saves, logs, PDBs, test outputs and editor binaries. It checks the ZIP directory and CRCs, extracts a new copy, and compares SHA-256 for each entry. Only the ZIP and sidecar checksum in `$Work/Release` are distribution files.

For a separate review of packaged contents, run against your own unsigned build and new directories.

```powershell
$Pak = Join-Path $Engine 'Binaries/Win64/UnrealPak.exe'
$Data = Join-Path $Work 'Check/Extracted/Protisvit/Content/Paks/Protisvit-Windows'
& $Pak "$Data.pak" -Test -Unattended -NoTrace
if ($LASTEXITCODE) { throw 'Pak test failed' }
& $Pak "$Data.pak" -Extract "$Work/PakContents" -Unattended -NoTrace
if ($LASTEXITCODE) { throw 'Pak extraction failed' }
& $Pak "$Data.utoc" -Extract "$Work/StoreContents" -Unattended -NoTrace
if ($LASTEXITCODE) { throw 'IoStore extraction failed' }
python -I -B ./Tests/Audit.py "$Work/PakContents" "$Work/StoreContents" "$Work/Check/Extracted"
if ($LASTEXITCODE) { throw 'Inspect the listed findings' }
```

The audit is a pattern check. Inspect screenshots, legal files and project metadata separately. Do not distribute the temporary compiler responses, PDBs, expanded containers or logs.

## 3. Test through the extracted launcher

```powershell
$Windows = Join-Path $Work 'Check/Extracted'
& ./Tests/Replay.ps1 -Windows $Windows -Output "$Work/FirstVisit" `
    -Trial Challenge -Width 1920 -Height 1080 -Quality 3 -Native
& ./Tests/Replay.ps1 -Windows $Windows -Output "$Work/Restart" `
    -Trial Checkpoint -Width 1366 -Height 768 -Language en
```

Each output directory must be new. The checkpoint trial starts a second process against the same isolated test saves. No Windows pointer automation, simulated desktop keystrokes or microphone input are involved. The game receives input events internally. [Test cases and limits](Verification.md) cover the remaining modes.

## 4. Optional art workshop

To rebuild editable art, work on a disposable checkout. A fresh export of the original surfaces needs the [Poly Haven API](https://polyhaven.com/our-api) and [Google Fonts](https://github.com/google/fonts) first. Review their usage terms. The default game build already contains the required packages.

The tested art tools are Blender 5.3.1, Node.js 24.22 and `@napi-rs/canvas` 1.2.1. Make that Node module available through a local dependency directory or `NODE_PATH`. Run the scripts from the checkout root.

```powershell
$Blender = Read-Host 'Full path to blender.exe'
$Art = Join-Path $Work 'Workshop'
python -I -B ./Art/Acquire.py "$Art/Textures"
if ($LASTEXITCODE) { throw 'CC0 acquisition failed' }
python -I -B ./Art/Typefaces.py "$Art/Fonts"
if ($LASTEXITCODE) { throw 'Typeface acquisition failed' }

foreach ($Script in 'Letterpress','Finishes') {
    node "./Art/$Script.cjs" $Art
    if ($LASTEXITCODE) { throw $Script }
}
node ./Art/Marque.cjs $Art (Get-Location).Path
if ($LASTEXITCODE) { throw 'Check Windows artwork' }

foreach ($Script in 'Parts','Projector','Instruments','Constructs','Garden','Works') {
    $InputFile = (Resolve-Path -LiteralPath "./Art/$Script.py").Path
    & $Blender --background --factory-startup --disable-autoexec --threads 3 `
        --python-exit-code 1 --python $InputFile -- "$Art/Meshes"
    if ($LASTEXITCODE) { throw $Script }
}
python -I -B ./Art/Verify.py $Art
if ($LASTEXITCODE) { throw 'Review art sources' }
```

`Verify.py` checks the 44 recorded file digests, the glyph metrics and PBG1 geometry. The compact workshop mesh interchange uses centimetres, indexed positions, material slot names, per-corner normals and UVs. Blender triangulation and Unreal asset serialization can change byte layouts across runs. Keep the supplied packages when a matching source release is needed.

```powershell
$Editor = Join-Path $Engine 'Binaries/Win64/UnrealEditor-Cmd.exe'
& $Editor $Project -run=GalleryBake "-Work=$Art" -Unattended -NoP4 `
    -NoSplash -NoSound -NoLiveCoding -NullRHI -CoreLimit=6 -DDC=NoShared
if ($LASTEXITCODE) { throw 'GalleryBake failed' }
```

The commandlet keeps existing packages by default. On an isolated working copy, use an explicit `-RebuildGenerated`, a pass such as `-Pass=Textures` and a filter such as `-Only=T_Banner*` to regenerate selected assets. Inspect the result in play mode and repeat the build and runtime checks.

## Slovenčina

Na bežné zostavenie stačí prvý oddiel a lokálna inštalácia Unreal Engine s nástrojmi Visual Studio. Obsah je už pripravený. Druhý oddiel vytvorí prenosný balík bez lokálnych ciest a rozbalí ho na kontrolu. Tretí oddiel testuje spúšťač z tohto balíka. Posledný oddiel je určený pre úpravy modelov, tlačovín a materiálov. Pred každým zostavením si zvoľ nový pracovný priečinok.
