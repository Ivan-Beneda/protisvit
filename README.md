# Protisvit

**Nočná služba v galérii** · Windows x64 · Unreal Engine 5.9 · SK / EN

![Záblesk projektora V‑6 v zimnej záhrade](Docs/Images/winter-garden.webp)

O pol siedmej stíchne Zora v telefóne. Výstavu otvárajú až zajtra, ale niekto už pod kupolou zapol umelé slnko. Na kovových telách exponátov sa objavili čísla z knihy zamestnancov.

Protisvit je krátka príbehová strieľačka z pohľadu prvej osoby pre jedného hráča. Projektor V‑6 vie jedným zábleskom zastaviť strelu, zasiahnuť pohyblivé jadro alebo odrazom cez dve zrkadlá otvoriť clonu. Na vyvolanie negatívu treba zložiť prst zo spúšte a na chvíľu udržať objektív v pokoji.

## Prvý večer

Rozbaľ celý súbor **Protisvit-1.0.0-Windows-x64.zip**. Prečítaj si [podmienky používania enginu](Notices/Players.txt) a spusti `Protisvit.exe`. Hra funguje bez účtu aj bez pripojenia. Pri prvom spustení môže ovládač niekoľko minút pripravovať grafiku. V menu sa medzitým dá prepnúť jazyk klávesom **L** a pozrieť si ovládanie.

Hra obsahuje jasné záblesky a pohyb kamery. V nastaveniach sa dá obmedziť pohyb, zväčšiť písmo, zapnúť popisy zvukov, zvýšiť kontrast alebo prepnúť zaostrenie na jedno stlačenie. Náročnosť **Reštaurovanie** poskytuje viac času na reakciu.

| V átriu | Ovládanie |
|---|---|
| Presuň sa do mosadzného kruhu na podlahe a zastav. | W A S D, myš alebo šípky |
| Zaostri na kríž v zrkadle. Pootoč sklo, kým odraz nedosiahne prijímač. | Pravé tlačidlo alebo V, potom Q / E alebo koliesko |
| Vyšli záblesk. Pri dlhšej prestrelke sleduj teplomer a šesť článkov priamo na projektore. | Ľavé tlačidlo alebo X, ochladenie cez R |
| Nájdi mosadzný rám a zaostri naň približne na sekundu. | Tab otvorí plán sály, F1 zobrazí ovládanie |
| Prejdi otvorenými dverami. | F |

[Úplný návod v oboch jazykoch](Docs/Play.txt) obsahuje aj postup pri problémoch so spustením.

![Otočné zrkadlo, optická stupnica a trasa prvého odrazu](Docs/Images/reflection.webp)

## Šesť minút na filme

V troch kapitolách prejdeš zo slnečného átria cez most nad riekou do zimnej záhrady, dažďa na sochárskom dvore, tmavého archívu a nakoniec pod kupolu. V každej sále je jeden záber z poslednej služby. Ak získaš všetkých šesť v jednom prechode, príbeh sa skončí inak.

Hra ukladá vstup do každej sály, získané snímky, nastavenia a osobné časy do `%LOCALAPPDATA%\Protisvit\Saved\Darkroom`. Pri návrate zopakuješ stretnutie v aktuálnej sále. Po dohraní sa odomkne **Inverzia** so zmeneným nastavením zrkadiel a rýchlejšími útokmi.

| [Sochársky dvor](Docs/Images/rain.webp) | [Archív svetla](Docs/Images/archive.webp) |
|---|---|
| ![Zrkadlá pred ciferníkom na mokrom nádvorí](Docs/Images/rain.webp) | ![Stroj medzi osvetlenými grafickými listami](Docs/Images/archive.webp) |

## Čo spôsobovalo špičky v átriu?

Pri meraní výkonu menilo výsledok samotné vytváranie snímok obrazovky. [Šesť meraní v editore](Docs/FrameTime.md) porovnáva tie isté kroky so snímaním a bez neho. Vstupy aj overovací skript sú v repozitári.

## V dielni

- [Glasshouse](Source/Protisvit/Glasshouse) obsahuje pravidlá v C++20. Výpočet skutočnej dráhy lúča je oddelený od vykreslenia obrazu v skle. Zníženie kvality odrazu preto nemení riešenie.
- [Specular.cpp](Source/Protisvit/Specular.cpp) prepočítava obraz vybraného zrkadla z polohy pozorovateľa. [FinderOverlay.cpp](Source/Protisvit/FinderOverlay.cpp) premieta stupnicu, trasu a pokyny priamo do hľadáčika.
- [Art](Art) obsahuje skripty pre Blender, potlač projektora, tlačoviny a materiály. [ProtisvitWorkshop](Source/ProtisvitWorkshop) pripravuje balíky enginu. Modely, textúry a materiály už sú v [Content/Optics](Content/Optics).
- [Postup zostavenia](Docs/Build.md) · [Overenie vydania](Docs/Verification.md) · [Výskum a návrh](Docs/Research.md) · [Zdroje a licencie](Notices/Credits.txt)

Snímky pochádzajú z automatizovaného hrania zostavenej verzie pre Windows. Galéria Slnovrat, ľudia aj vystavené diela sú fiktívne. Pri návrhu, programovaní, modelovaní, grafike, písaní textu, tvorbe zvukov a testovaní pomáhal OpenAI Codex. Povrchy a oblohu dopĺňajú [materiály CC0 z Poly Haven](Notices/Materials.csv). [Písma](Notices/Typefaces.csv) majú licencie SIL OFL.

## English

**Night shift at the gallery.** A day before the opening, the artificial sun under the dome switches on. Zora’s voice falls silent at 6:30. Your only instrument is a six-cell projector. Turn mirrors, break machine shields, intercept projectiles and recover the last six minutes of the night shift.

Extract the complete Windows ZIP, read the [engine terms](Notices/Players.txt) and run `Protisvit.exe`. Press **L** on the main menu for English. The first launch can take several minutes to prepare graphics. This offline game contains bright flashes and camera motion. Choose **Restoration** for a gentler visit. Larger text, reduced movement, audio captions, toggle focus and higher contrast are available.

In the atrium, stop on the brass mark. Focus on the mirror with **right click** or **V**. Turn it with **Q / E** until the beam reaches the receiver. Fire with **left click** or **X**. Use **Tab** for a floor plan. Hold focus on a brass negative holder without firing. One complete set in a single visit changes the ending. Completing either route unlocks **Inversion**. Room entrances, photographs, settings and best times are stored locally.

[How an automated screenshot changed frame time](Docs/FrameTime.md) compares six offscreen editor runs, with the underlying measurements and scripts.

[Player guide](Docs/Play.txt) · [Build guide](Docs/Build.md) · [Release tests and limits](Docs/Verification.md) · [Credits and AI assistance](Notices/Credits.txt)
