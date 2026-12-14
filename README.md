# GitarrenAmp – Rene Modular

Gitarrenverstärker für Windows auf Basis von [Neural Amp Modeler](https://github.com/sdatkinson/NeuralAmpModelerCore) (NAM),
als eigenständige App und als VST3-Plugin. 15 echte Amp-Captures, 7 Boxen und 24 Presets sind dabei,
eigene `.nam`-Captures und `.wav`-Boxen lassen sich laden.

![GitarrenAmp](docs/screenshot.png)

## Download

**[Neueste Version herunterladen](../../releases/latest)**: dort die Datei `GitarrenAmp-Setup-….exe` laden und starten.
Das Setup installiert wahlweise die App, das VST3-Plugin oder beides (Windows 10/11, 64 Bit).

## Was Phase 1 kann

- Standalone-App mit Audio-Einstellungen (Treiber, Ein-/Ausgang, Samplerate, Puffer)
- Amp-Capture laden (`.nam`, A1 und A2, auch Slimmable), per Knopf oder Drag & Drop
- Box-IR laden (`.wav`), per Knopf oder Drag & Drop, abschaltbar
- Regler: Gain, Gate, Bass, Middle, Treble, Presence, Master
- Noise Gate (erkennt am Eingang, dämpft hinter dem Amp)
- Lautheit angleichen (nutzt den Lautheitswert im Capture, Ziel -18 dB)
- Eingangskalibrierung (Interface-Pegel in dBu bei 0 dBFS gegen den Kalibrierwert des Captures)
- Eingangskanal wählbar: links, rechts oder Summe (wichtig beim Stereo-Line-In)
- Pegelanzeigen für Eingang und Ausgang mit Peak-Hold und Clip-LED (Klick auf die LED setzt sie zurück)
- CPU-Last und Puffer-Latenz in der Fußleiste
- Samplerate-Umrechnung, wenn das Gerät nicht mit der Rate des Captures läuft (z. B. 44,1 statt 48 kHz)
- Letzter Amp, Box und alle Regler werden beim Beenden gespeichert

## Mitgelieferte Amps, Boxen und Werks-Presets

Ohne eigene Dateien sofort spielbar. Die Auswahl hat zwei Gruppen:

**Echte Amps (NAM-Captures)** – frei lizenzierte Aufnahmen echter Verstärker (MIT/GPL-3.0, ohne Login
herunterladbar), dazu 7 Box-IRs von Jester Dyne (CC0). Sie liegen in `Factory/` und werden in die EXE eingebettet.

| Amp | Vorbild | Stil |
|---|---|---|
| US Twin Clean | Fender Twin Reverb | Clean |
| 5152 Clean | Peavey 5150 II | Clean |
| SLO Clean / SLO Lead | Soldano SLO-100 | Clean / Lead |
| Brit AC15 Top Boost | Vox AC15 | Crunch |
| Texas Flood Blues | Sebago Texas Flood (Dumble-Art) | Crunch |
| Mini Cat Crunch | Bad Cat Mini Cat | Crunch |
| JMP 2203 Crunch / Lead | Marshall JMP 2203 | Crunch / Lead |
| JCM2000 Crunch / Lead | Marshall JCM2000 | Crunch / Lead |
| OD120 Crunch | Orange OD120 | Crunch |
| Mark IV Lead | Mesa/Boogie Mark IV | Lead |
| 5150 Boosted | Peavey 5150 | High Gain |
| Herbert High Gain | Diezel Herbert | High Gain |

Boxen: 1x12 Black Panel, 2x12 Black Panel, 1x12 AC15, 2x12 Alnico, 4x12 Classic, 4x12 Greenback 1960AX, 4x12 Vintage 30.

16 Werks-Presets: US Clean, Jazz Clean, Modern Clean, Boutique Clean, Brit Chime, Texas Blues, Boutique Crunch,
Plexi Crunch, JCM Crunch, Orange Crunch, Plexi Lead, JCM Lead, SLO Lead, Mark IV Lead, 5150 Rhythm, Herbert Modern.
Alle sind auf etwa -18 dB RMS eingepegelt (`EngineTest --measure`). Bei JCM2000, AC15 und Mark IV steckt die Box
schon im Capture, dort ist „Box“ im Preset aus.

**Synthetisch (DSP)** – eigene Röhren-Modelle mit berechneten Boxen (keine Captures):
US Clean, Tweed Breakup, Brit Chime, Brit Crunch, Brit Hi-Gain, US Hi-Gain, dazu 8 Presets
(Clean Glas, Funk Clean, Blues Breakup, Chime Pop, Classic Rock, Hardrock Lead, Modern Metal, Djent Tight).

Die Auswahl hat außerdem „Eigenes Capture (.nam)“ bzw. „Eigene IR (.wav)“. Laden per Knopf oder Drag & Drop
schaltet automatisch darauf um. Herkunft und Lizenzen: `Factory/CREDITS.md`, `Factory/LICENSES/`.
Code: `Source/presets/FactoryContent.h`, `Source/dsp/BuiltinAmp.*`, `Source/dsp/BuiltinCabs.*`, `Source/FactoryPresets.h`.

Noch nicht drin (kommt in Phase 2 bis 4): TONE3000-Login und Amp-Bibliothek, Stimmgerät, Presets und Slots A–D,
Effekte, Amp-Grafiken.

## Unter Windows bauen

Einmalig installieren:

1. **Visual Studio 2022 Community** mit der Arbeitslast „Desktopentwicklung mit C++“
   (bringt Compiler und CMake mit)
2. **Git für Windows**

Dann in der „Developer PowerShell for VS 2022“ im Projektordner:

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target GitarrenAmp_Standalone
```

Beim ersten Mal lädt CMake JUCE 8.0.6 und NeuralAmpModelerCore herunter (einige Minuten).
Die fertige App liegt danach in
`build\GitarrenAmp_artefacts\Release\Standalone\GitarrenAmp.exe`.

### VST3-Plugin

Das gleiche Projekt baut auch ein VST3-Plugin (gleicher Klang, gleiche Oberfläche, gleiche Presets):

```powershell
cmake --build build --config Release --target GitarrenAmp_VST3
```

Ergebnis: der Ordner `build\GitarrenAmp_artefacts\Release\VST3\GitarrenAmp.vst3`.
Zum Installieren den ganzen Ordner `GitarrenAmp.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren
(Administratorrechte nötig) und in der DAW die Plugins neu scannen. Das Plugin erscheint unter
„Rene Modular → GitarrenAmp“ in der Kategorie Fx/Distortion. In der DAW auf eine Mono- oder Stereo-Spur
mit der Gitarre legen; Audio-Einstellungen und ASIO regelt dann die DAW.
Wer nur die App will: `-DGA_BUILD_VST3=OFF` beim Konfigurieren.

Läuft die DAW mit einer anderen Samplerate als ein Capture (meist 48 kHz), rechnet das Plugin um und meldet
die dabei entstehende kleine Verzögerung an die DAW (Latenzausgleich).

Getestet mit [pluginval](https://github.com/Tracktion/pluginval) auf Strenge 10 (bestanden).

### Installationsprogramm (Setup.exe)

Mit [Inno Setup 6](https://jrsoftware.org/isinfo.php) (kostenlos, z. B. `winget install JRSoftware.InnoSetup`)
nach dem Release-Build von App und VST3:

```powershell
& "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" installer\GitarrenAmp.iss
```

Ergebnis: `dist\GitarrenAmp-Setup-0.1.0.exe`. Das Setup fragt nach App und/oder VST3, installiert die App
nach `Programme\Rene Modular\GitarrenAmp` (Startmenü, optional Desktop) und das Plugin nach
`Gemeinsame Dateien\VST3`. Deinstallation über die Windows-Einstellungen entfernt beides.

Test der Audio-Engine ohne Audiogerät:

```powershell
cmake --build build --config Release --target EngineTest
.\build\EngineTest_artefacts\Release\EngineTest.exe
```

### Mit ASIO (empfohlen für niedrige Latenz)

JUCE darf das ASIO-SDK nicht mitliefern. Lade es bei Steinberg herunter
(„ASIO SDK“ auf steinberg.net/developers), entpacke es und gib den Ordner beim Konfigurieren an:

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 -DASIO_SDK_DIR="C:/SDKs/asiosdk"
```

Ohne ASIO-SDK stehen WASAPI und DirectSound zur Auswahl.
Für Onboard-Soundkarten ohne eigenen ASIO-Treiber hilft
[FlexASIO](https://github.com/dechamps/FlexASIO) oder ASIO4ALL.

## Erster Start

1. Oben „Audio-Einstellungen“ öffnen: Treiber (ASIO oder „Windows Audio (Exclusive Mode)“),
   Eingang (Line-In bzw. Interface), Ausgang (Kopfhörer), 48 kHz, Puffer 64 bis 128 Samples.
2. Die gelbe Leiste „Audio input is muted …“ schützt vor Rückkopplung über Lautsprecher.
   Mit Kopfhörern dort auf „Settings…“ und „Mute audio input“ abwählen. Die App merkt sich das.
3. Amp laden: eine `.nam`-Datei, z. B. von [tone3000.com](https://www.tone3000.com) (Typ „amp“).
4. Box laden: eine Cab-IR als `.wav` (auf TONE3000 Typ „ir“/„cab“). Bei „amp-cab“-Captures die Box ausschalten.
5. Gain so einstellen, dass die IN-Anzeige beim harten Anschlag etwa bei -12 bis -6 dB liegt
   und die Clip-LED aus bleibt.

## Aufbau

```
Source/
  PluginProcessor.*   Parameter, Laden im Hintergrund, Zustand speichern
  PluginEditor.*      Oberfläche Phase 1
  dsp/NamModel.*      .nam laden, Samplerate-Umrechnung, echtzeitsichere Verarbeitung
  dsp/AmpEngine.*     Signalkette: Gain > Gate > Amp > Tone-Stack > Box > Master, Pegelmessung
  dsp/ResamplerShim.h Ergänzung für den Resampler aus AudioDSPTools
  ui/LevelMeter.h     Pegelanzeige
tests/EngineTest.cpp  Offline-Test mit den Beispielmodellen aus NeuralAmpModelerCore
```

Signalfluss (mono, am Ende auf beide Ausgänge kopiert):

```
Eingang (L/R/Summe) -> Gain + Kalibrierung -> [Pegel IN] -> Gate-Erkennung
  -> NAM-Capture -> Gate -> Bass/Middle/Treble/Presence -> Box-IR -> Master + Lautheit -> [Pegel OUT]
```

## Lizenzen

GitarrenAmp ist Open Source unter der **GNU Affero General Public License v3.0** (siehe `LICENSE`).
Du darfst es nutzen, weitergeben und ändern. Wer eine geänderte Fassung weitergibt, muss deren Quellcode
ebenfalls unter der AGPL-3.0 offenlegen.

Bestandteile:
- JUCE 8: AGPLv3 (deshalb steht das ganze Projekt unter AGPL-3.0)
- NeuralAmpModelerCore, AudioDSPTools: MIT
- Mitgelieferte Captures und IRs: MIT, GPL-3.0 und CC0, siehe `Factory/CREDITS.md` und `Factory/LICENSES/`
- Frakturschrift UnifrakturMaguntia: SIL Open Font License
- ASIO SDK: Steinberg-Lizenz (wird nicht mitgeliefert)
- Logo „Rene Distorsion Modular“: © René Modular, alle Rechte vorbehalten (nicht Teil der AGPL)
