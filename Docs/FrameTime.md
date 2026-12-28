# Koľko stojí jedna snímka obrazovky?

**Protisvit · 28. decembra 2026 · editor Unreal Engine 5.9.0 na Windows**

V átriu vznikajú tri výrazné špičky v okamihu, keď testovací ovládač dokumentuje zrkadlo, odraz a zásah. V kroku 248 zabrala snímka s požiadavkou na obrázok 188,20 ms. Ten istý krok bez obrázka trval 9,23 ms. Čas GPU v týchto dvoch riadkoch bol 4,28 a 4,23 ms. Pri meraní preto treba evidovať aj zásahy samotného testu.

![Porovnanie krokov 212 až 286. Pri zápise obrázkov sú v krokoch 248, 251 a 267 tri špičky nad 180 ms.](Timings/atrium.svg)

Na každom z troch opakovaní je 41 miest, kde test žiada snímku. So zapnutým snímaním prekročilo hranicu 16,67 ms všetkých 123 označených okamihov. Po vypnutí snímania ju prekročil jeden. Na iných miestach ostali aj dlhšie snímky. Výsledok patrí tomuto priechodu v editore. Pri bežnom hraní sa tieto automatické snímky nevytvárajú.

## Reprodukovateľné podklady

V [číselných výstupoch](Timings) sú iba časy, číslo kroku a sály, stav hrania a dve značky. Žiadne názvy počítačov, cesty ani príkazy z pôvodného záznamu. [Kontrola](../Tests/CheckFrames.py) prepočíta výsledky, porovná všetkých **19 068** riadkov a vyžaduje rovnaký priebeh pri každom nastavení.

| Pár | Snímky obrazovky | Medián času snímky | 99. percentil | Medián v označených krokoch | Nad hranicou v označených krokoch |
|---|---|---:|---:|---:|---:|
| A | [zapnuté](Timings/image-a.csv) | 6,345 ms | 145,264 ms | 182,181 ms | 41/41 |
| A | [vypnuté](Timings/clean-a.csv) | 6,524 ms | 12,803 ms | 6,901 ms | 0/41 |
| B | [vypnuté](Timings/clean-b.csv) | 5,586 ms | 10,352 ms | 6,933 ms | 0/41 |
| B | [zapnuté](Timings/image-b.csv) | 5,872 ms | 142,855 ms | 176,792 ms | 41/41 |
| C | [zapnuté](Timings/image-c.csv) | 5,769 ms | 142,416 ms | 154,695 ms | 41/41 |
| C | [vypnuté](Timings/clean-c.csv) | 5,893 ms | 11,603 ms | 7,230 ms | 1/41 |

## Reproduce the comparison

The question is whether collecting automated screenshots changes the timings of the test itself. A separate [Windows release report](Verification.md) covers game completion. The editor-only instrumentation was added after the 1.0 release and leaves the shipping executable unchanged.

1. [Build the editor module](Build.md) for Unreal Engine 5.9. Use PowerShell from the project directory. Keep each profile outside the project. Set `$editor` to the location of UnrealEditor.exe and `$root` to an existing scratch directory.
2. Run the same automated route in two fresh profiles. The first call requests evidence PNGs. The second keeps the markers and skips the image requests.

```powershell
$project = (Resolve-Path -LiteralPath 'Protisvit.uproject').Path
& ./Tests/Measure.ps1 -Editor $editor -Project $project -Output "$root/on" -WriteImages
& ./Tests/Measure.ps1 -Editor $editor -Project $project -Output "$root/off"
python -I -B Tests/ReviewFrames.py "$root/on" "$root/on.csv"
python -I -B Tests/ReviewFrames.py "$root/off" "$root/off.csv"
```

3. Inspect the two CSV files locally. The [extractor](../Tests/ReviewFrames.py) reads only nine named numeric columns under a strict format check. Keep original logs, profiling CSVs and user folders private. Engine output may contain machine and path details.
4. To check the included data without Unreal, run `python -B Tests/CheckFrames.py` and `python -I -B Tests/PlotFrames.py` from the repository root. The [plotter](../Tests/PlotFrames.py) regenerates the visual from the two A captures and checks the existing file.

## Conditions and limits

- Windows 11 Pro, GeForce RTX 5090 Laptop GPU. Development editor game mode, DX12 offscreen at 1600 × 900. High quality, 100% render scale, six-core limit, no audio, no VSync and no frame cap. Other applications may have been running. This is one computer and three matched pairs.
- The [driver](../Source/Protisvit/Machinist.cpp) uses 1/30 s for simulation. [Editor counters](../Source/Protisvit/OpticGame.cpp) label steps, rooms, gameplay and image requests. The CSV profiler supplies measured frame intervals and sampled GPU, game thread and render thread times in milliseconds. Threads overlap and reporting can be delayed. Do not add these columns or interpret them as display latency.
- After an initial run to warm the instrumented build, the six runs followed the table order. Each completed 3,267 simulation steps with 37 machines defeated. The profiler recorded the first 3,180 samples. Two startup samples had no positive step, leaving steps 1–3,178 with 41 markers per file. This interval includes menus, gameplay and transitions in six halls. Two further screenshot requests occurred beyond the measured window.
- P99 uses the observation at rank `ceil(0.99 × n)` after sorting in ascending order. The threshold is strictly greater than 1,000/60 ms. The rows capture the combined cost of the screenshot path, including readback and writing. They cannot separate the individual costs or establish a portable frame rate.

[CSV profiler overview](https://dev.epicgames.com/documentation/unreal-engine/csv-profiler?application_version=4.27) describes the earlier capture workflow. The [engine arguments reference](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-command-line-arguments-reference) and actual UE 5.9 captures were used to check the switches and layout. [Timing Insights](https://dev.epicgames.com/documentation/unreal-engine/timing-insights-in-unreal-engine) explains track selection. [NIST on percentiles](https://itl.nist.gov/div898/handbook/prc/section2/prc262.htm) describes alternative conventions. The script above fixes the convention for this comparison.

The game, instrumentation, analysis and figure were developed with AI assistance. The numbers are computed from the six engine runs.
