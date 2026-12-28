# Ako vznikol hľadáčik

**Dizajn a technické rozhodnutia, 28. decembra 2026.** Zdroje nižšie slúžili na porovnanie konkrétnych postupov. Galéria, jej pôdorys, stroje, plagáty aj ovládanie projektora sú fiktívne. Stavby ani rozhrania iných hier sme nereprodukovali.

## Priestor ako navigácia

Na [rekonštrukcii Neue Nationalgalerie](https://davidchipperfield.com/projects/neue-nationalgalerie-refurbishment) je dobre vidieť, akú dôležitú úlohu v otvorenom priestore hrá pravidelný konštrukčný raster. Pri odrazoch potrebuje hráč pevnú referenciu, aj keď otáča zrkadlo. Čierne stĺpiky okien, škáry v dlažbe a vodiace koľajnice preto zostávajú v každom zábere pokojné. Odraz prezradí pohyb skla.

[Súpis objektov Slovenskej národnej galérie](https://sng.sk/sk/sng-bratislava/stranka/o-galerii/rekonstrukcia/zakladne-informacie) opisuje aj premostenie a nádvorie. V Slnovrate sa ich funkcia mení. Úzky most sústreďuje pohľad na jedného obrneného strážcu. Dvor otvára priestor do strán, takže hráč musí sledovať dve plochy pri sebe. V archíve deliaci múr núti zmeniť pozíciu. Veľká plastika, hodinový ciferník a pohyblivá kupola odlišujú priestory aj bez ukazovateľa úlohy.

## Čo vidí fotograf

- [Xbox Accessibility Guideline 101](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/101) odporúča pre PC pri 1080p minimálnu výšku písma 18 pixelov. Rozhranie používa dve veľkosti atlasu glyfov, tri mierky dlhšieho textu a samostatné číslice. Menšie značky na rekvizitách patria k výprave. Stav článkov vie zvýšený kontrast vypísať aj číslicami.
- Pri [kontraste podľa XAG 102](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/102) je užitočná hranica 4,5 ku 1 pre bežný text. Pôvodný tieň pod uhlomerom sa na skle strácal. V druhom prechode dostalo živé písmo obrys v štyroch smeroch a lokálny zmäkčený tieň. Jeho intenzita berie do úvahy sálu, používateľskú expozíciu a voľbu zvýšeného kontrastu. Spodné dieliky hľadáčika pri zaostrovaní ustupujú údajom projektora.
- [XAG 103](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/103) sa venuje doplnkovým kanálom spätnej väzby. Zamerané zrkadlo má zvýraznený dielik, číslovaný doraz, zobrazenú trasu a textový pokyn. Stroj pred výstrelom rozsvieti jadro, vydá zvuk a môže zobraziť popis smeru zvuku. O úspešnej fotografii informuje kruhový postup, uzávierka, text a počet záberov.
- Podľa [XAG 107](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/107) treba venovať pozornosť aj fyzickej náročnosti vstupov. Jedno stlačenie otáča sklo o pevný doraz. Koliesko, Q a E aj horné tlačidlá ovládača vykonajú ten istý krok. Klávesy X a V zastúpia tlačidlá myši. Zaostrenie sa dá prepnúť z držania na prepínač. Šípky ovládajú aj výhľad.
- [XAG 117](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/117) a [rozbor nastavení FPS od Ubisoftu](https://news.ubisoft.com/en-us/article/43Uvc8MM55rAsvq8JgaVXU/accessibility-spotlight-far-cry-6) sme použili pri voľbe obmedzeného pohybu kamery, vypnutého pohybového rozmazania, rozsahu zorného poľa a voliteľnej pomoci s mierením. Táto hra má vlastnú mechaniku statívu. Pri zaostrení na zrkadlo a pokojnom postoji v kruhu sa hráč jemne vyrovná so značkou. Pohyb asistenciu ihneď preruší.

### Kontrolné dvojice farieb

Výpočet používa relatívny jas nominálnych farieb sRGB pred kreslením. Pre svetlejšiu a tmavšiu farbu počíta pomer `(L1 + 0.05) / (L2 + 0.05)`.

| Popredie | Pozadie | Pomer | Použitie |
|---|---|---:|---|
| `#FFF9EE` | `#152427` | 15,25 | Názov sály |
| `#FFF0CE` | `#152427` | 14,17 | Príbehový text |
| `#FFAF42` | `#152427` | 8,73 | Poznámka technika |
| `#9F351C` | `#E9DFC3` | 5,27 | Úplný pás |
| `#65E0D1` | `#060C0E` | 12,32 | Pokyn a tmavý obrys |

Živý obraz obsahuje odlesky, pohyb, priehľadné vrstvy aj vyhladzovanie hrán. Hodnoty v tabuľke platia pre jednotlivé vzorky. Nezaručujú kontrast každého pixelu počas hry. Kontrola nemá rozsah auditu prístupnosti. Chýba úplné premapovanie vstupov a čítačka obrazovky. Hra obsahuje jasné záblesky.

## Svetlo, zrkadlo a výpočtová záťaž

Hrateľnosť potrebuje presne určiť, či lúč prejde medzi dvoma sklami. [Planárne odrazy v UE](https://dev.epicgames.com/documentation/unreal-engine/planar-reflections-in-unreal-engine?application_version=5.9) ukazujú aj náklady opätovného kreslenia scény. `Glasshouse/Rays.cpp` preto rieši zásah ohraničenej roviny analyticky. Od smeru sa odčíta dvojnásobok jeho projekcie na jednotkovú normálu. Výsledok sa znovu testuje proti prekážkam, terčom a ďalšiemu sklu.

`Specular.cpp` vytvára iba jeden virtuálny pohľad na najdôležitejšej ploche. Rozmery skla určia asymetrickú projekciu a orezávaciu rovinu. Kamera skryje vlastný rám a pri snímaní vypne ďalšie náročné odrazy. Obraz je aproximácia s obmedzenou frekvenciou. Pri rýchlom otáčaní alebo pohľade na viac skiel sa môže od analytickej trasy nepatrne líšiť. Zásah je rovnaký pri všetkých úrovniach detailov.

- [PBR materiály](https://dev.epicgames.com/documentation/en-us/unreal-engine/physically-based-materials-in-unreal-engine) vedú k oddeleniu farby, normál, drsnosti a kovovosti. Farebná mapa používa sRGB, normály a masky sú lineárne. Pórovitosť betónu, čalúnenie rukavíc a brúsenie kovu reagujú na rovnaké svetlo rozdielne.
- [Technické odporúčania pre Lumen](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine?application_version=5.9) a [výkonnostná príručka](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-performance-guide-for-unreal-engine) ovplyvnili rozdelenie sál na samostatné plné diely a voľbu detailov. Nastavenia projektu povoľujú softvérové sledovanie cez vzdialenostné polia. Na slabších predvoľbách sa časť nepriameho osvetlenia vypína.
- [Nanite](https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-virtualized-geometry-in-unreal-engine) je vyhradené vybraným nepriehľadným modelom. Sklo a pohyblivé časti projektora majú vlastné požiadavky. [First Person Rendering](https://dev.epicgames.com/documentation/en-us/unreal-engine/first-person-rendering) umožňuje držať meradlá v zábere aj pri zmene zorného poľa.
- [Predpríprava PSO](https://dev.epicgames.com/documentation/unreal-engine/pso-precaching-for-unreal-engine) môže pri prvom spustení pokračovať aj po otvorení menu. Číslo v rohu a na vstupnom lístku číta `FShaderPipelineCache::NumPrecompilesRemaining()`. Pri dlhej kompilácii zostávajú dostupné nastavenia a hráč si môže zvoliť skorší vstup.

## Zvuk a materiály

[Zvukový mixér Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/audio-mixer-overview-in-unreal-engine) privádza generované stereo vzorky do zvukového výstupu. Samostatný test porovnáva výsledok pre rôzne delenie paketov. Ďalší test nahrá reálny výstup mixéra s deterministickým časom, bez prístupu k mikrofónu.

[Licencia Poly Haven](https://polyhaven.com/license) a [podmienky API](https://polyhaven.com/our-api) sa vzťahujú na samostatné časti pracovného postupu. Nástroj workshopu používa identifikovaný prístup k verejným súborom. Hra používa lokálne mapy. Autori, odkazy a kontrolné súčty sú v [Materials.csv](../Notices/Materials.csv). Písma majú samostatné [zdroje](../Notices/Typefaces.csv) a licencie v tom istom priečinku.

## English summary

The galleries change tactical distance and sightlines. Steel window mullions provide a stable reference as the mirrors turn. The eye-level finder combines a finite ray test, a single reflected camera and an independent spectral guide. Rendering quality affects the visible reflection while the optical solution stays fixed. The tests use the same local game rules, controller events, settings, save files and menus as a regular visit.

The accessibility references above informed alternatives for focus, motion, contrast and controls. The colour ratios cover the named swatches only. Moving scenes and varying pixel densities require visual review, and no claim of formal accessibility certification is made.
