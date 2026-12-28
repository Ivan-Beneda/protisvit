# Protisvit 1.0.0 verification

**28 December 2026** · Windows x64 Shipping · Unreal Engine 5.9.0 CL 61469031

The release under test was `Protisvit-1.0.0-Windows-x64.zip`, 244,287,083 bytes. The ZIP SHA-256 is

```text
c6432855e9666f1c7be4477288d6c79852ae157fcb80732c99816f04d610e734
```

This digest identifies this release only. A local rebuild can contain different package identifiers, timestamps and compiler output. To check a downloaded copy, run the following in its folder and compare with the digest above.

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath './Protisvit-1.0.0-Windows-x64.zip'
```

## From the Windows launcher to the credits

The following 15 launches used `Protisvit.exe` in a new extraction of the ZIP. Each row passed. The two rows with two runs reuse one isolated profile each. All other profiles start empty. All dimensions below describe the captured output. Render scale and overall quality are separate options.

| Replay option | Output and language | Observed result |
|---|---|---|
| Audio | 1280 × 720 SK | The engine master mix recorded 12.8 s of stereo PCM at 48 kHz, including the first encounter. Measured mean level was −31.1 dB and peak −8.2 dB. |
| Desk | 1920 × 1080 SK | Language switch, settings tabs, controls and photograph archive opened. Returned to title with a saved preference. |
| Pointer | 1024 × 768 SK | Menu hit testing, controller navigation, analogue movement, trigger, pause and map. |
| Challenge | 1920 × 1080 SK | Full route and a second process using the newly unlocked Inversion mode. Both reached the credits with all six photos and 37 machines down. |
| Full | 1920 × 1080 EN | Six photos, 37 machines, 101 pulses and 16 successful banked hits. |
| Checkpoint | 1366 × 768 EN | The first process closed at room four. The next loaded save revision eight with three photos, 13 machines down and 34 pulses spent. It finished with six photos and 37 machines down. |
| Loss | 1280 × 720 SK | Waited for defeat in room two, retried and completed the story with one recorded fall and 37 machines down. |
| Choice | 1024 × 768 SK | Increased text size, selected high contrast and Restoration, used X and V for pulse and focus. Reached the complete ending. |
| Quick | 2520 × 1080 EN | Ultrawide route without photographs, second ending and credits. |
| Quick | 1280 × 720 EN | DirectX 11, quality 1, second ending and credits. |
| Quick | 960 × 540 SK | Quality 0, second ending and credits. |
| Desk | 3840 × 2160 EN | Settings, input, language, controls, contact sheet and title. |
| Full | 1024 × 768 SK | Quality 2 with native scene resolution, all photos and credits. Used to review finder text on bright glass, floor and ceiling. |

The default graphics API was DirectX 12. The two 1920 × 1080 gallery runs used quality 3 and 100% render scale. The full route produced 49 reference frames per language. The [atrium](Images/atrium.webp), [first reflection](Images/reflection.webp), [winter garden](Images/winter-garden.webp), [court](Images/rain.webp), [archive](Images/archive.webp) and [dome](Images/orrery.webp) images are WebP encodings of the complete Slovak game frames.

### What these runs exercise

[Replay.ps1](../Tests/Replay.ps1) launches the game offscreen with a separate user directory. The [replay driver](../Source/Protisvit/Machinist.cpp) sends key events, mouse axes and button states through the game controller. The pointer test takes positions from the actual menu hit regions. The [visitor](../Source/Protisvit/Glasshouse/Rehearsal.cpp) reads the current simulation to choose actions. It uses movement, focus, rotation, firing and the passage command to progress through the public game flow.

The driver advances game time at 30 steps per simulated second, with shorter substeps for gameplay. It records room transitions, film mask, shots, banked hits, falls, save revision and completion state. The outer script checks the process exit code, the event log, the expected ending and image dimensions. The full runs also check the in-game plan and pause flow. The optional Film mode records every image after its lead-in and a synchronised stream from the game’s sound generator. Audio mode records a separate sample of the actual engine mixer.

Automated times reflect the test strategy and fixed simulation step. They do not predict frame rates or the time a player will spend exploring.

## Rules and media

[TestCore.py](../Tests/TestCore.py) compiles the gameplay code independently with MSVC, C++20, `/W4` and `/WX`. The test matrix passed all 30 campaigns and 180 room traversals across three difficulties, both photograph routes and update rates of 30, 45, 60, 90 and 120 Hz. A further pass used the slower camera path for footage.

- [Optics](../Tests/OpticTests.cpp) and [interaction](../Tests/InteractionTests.cpp) exercise finite reflectors, cover, movement, camera handling, thermal lock, recovery, both endings and the record book.
- [Media tests](../Tests/MediaTests.cpp) passed a save round-trip. All 141 single-bit changes and 141 truncations of the fixture were rejected, along with invalid room and field-of-view values.
- The sound generator returned identical samples across different buffer divisions. The 576,000 stereo frames had a normalised RMS of 0.0765126 and an absolute peak of 18,038 in signed 16-bit samples. Muted output passed.
- [Verify.py](../Art/Verify.py) checked 44 map, typeface and license digests, glyph metrics, mesh data and surface inputs. The art set has 85 textures, 52 meshes and 11 Unreal materials. The source meshes contain 326,554 indexed positions and 567,058 triangles before engine processing. Six models request Nanite.

## Distribution checks

The [packager](../Tests/Pack.py) verified the ZIP directory, every entry’s CRC and SHA-256 against the prepared files. The extracted copy contains 77 files and 379,800,261 bytes. It includes a list of individual file digests, the player guide, game credits, engine terms and third-party notices.

The UnrealPak test passed. The expanded Pak contained 1,941 files. The expanded IoStore contained 1,506 files, including all 148 Optics package headers. The [audit](../Tests/Audit.py) found no matches for its local account, host path, excluded file and credential patterns in the distribution or expanded data. Visual inspection covered the selected images. A pattern scan cannot guarantee the absence of all identifying data.

## Limits

The test host ran Windows 11 Pro x64 with an NVIDIA GeForce RTX 5090 Laptop GPU and the Visual C++ runtime already installed. No independent minimum hardware target has been established. The DirectX 11 pass used the same host. Preparing pipeline states can take noticeably longer on a new driver.

These checks used internal controller events with no physical gamepad, desktop cursor movement or keystrokes. Window focus, display-mode changes, operating-system scaling, sound at physical speakers, other graphics hardware and a clean Windows installation remain unverified. The game has no complete input remapping or screen-reader support. The [design review](Research.md) explains the visual accessibility choices and their limits.

## Slovenčina

Rozbalená distribúcia prešla 15 spusteniami cez hlavný súbor `Protisvit.exe`. Overili sa oba konce príbehu, návrat zo štvrtej sály v novom procese, opakovanie po prehre, odomknutie Inverzie, nastavenia, dva jazyky a zvukový výstup enginu. Samostatný test pravidiel prešiel všetkými 30 kombináciami.

Vstupy do hry posielal testovací ovládač. Fyzický gamepad, reproduktory, zmenu režimu okna na skutočnom monitore, iné grafické karty a čistú inštaláciu Windows treba ešte overiť. Časy testov nepredpovedajú dĺžku hrania ani výkon na inom počítači.
