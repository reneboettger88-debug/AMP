# GitarrenAmp

Standalone-Gitarrenverstärker für den PC auf Basis von [Neural Amp Modeler](https://github.com/sdatkinson/NeuralAmpModelerCore) (NAM).
Gitarre rein, Amp-Capture (`.nam`) und Box-Impulsantwort (`.wav`) laden, spielen.

Stand: **Phase 1, Audio-Grundgerüst** (siehe Plan-Dokument im Projekt).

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

## Eingebaute Amps, Boxen und Werks-Presets

Ohne eigene Dateien sofort spielbar. Es sind eigene DSP-Modelle (mehrstufige Röhrenkennlinie mit 4-fach
Oversampling) und aus Filterketten erzeugte Box-IRs, angelehnt an bekannte Verstärker-Familien.
Es sind keine Captures echter Geräte; für den echten Klang eines bestimmten Amps weiter `.nam`-Captures laden.

| Amp | Charakter | Standard-Box |
|---|---|---|
| US Clean | glasklar, viel Headroom, ausgehöhlte Mitten | 1x12 Open Back |
| Tweed Breakup | warm, mittig, bricht früh auf | 2x10 Open Back (Tweed) |
| Brit Chime | glockig, Class-A-Kompression | 2x12 Open Back (Alnico) |
| Brit Crunch | klassischer Rock-Crunch, Mittenbuckel | 4x12 Closed (Vintage) |
| Brit Hi-Gain | Hardrock-Lead, stramme Bässe | 4x12 Closed (Vintage) |
| US Hi-Gain | modernes Metal, tiefe Bässe, Mitten raus | 4x12 Closed (Modern) |

Werks-Presets (Amp + Box + Regler): Clean Glas, Funk Clean, Blues Breakup, Chime Pop, Classic Rock,
Hardrock Lead, Modern Metal, Djent Tight.

Die Amp- und Box-Auswahl hat jeweils den Eintrag „Eigenes Capture (.nam)“ bzw. „Eigene IR (.wav)“.
Laden per Knopf oder Drag & Drop schaltet automatisch darauf um. Alle eingebauten Amps sind auf etwa -18 dB
Lautheit abgeglichen, damit beim Umschalten nichts springt.
Code: `Source/dsp/BuiltinAmp.*`, `Source/dsp/BuiltinCabs.*`, `Source/FactoryPresets.h`.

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

- NeuralAmpModelerCore, AudioDSPTools: MIT
- JUCE 8: AGPLv3 oder kommerzielle Lizenz. Solange dieses Projekt privat oder Open Source (AGPLv3) bleibt, passt das.
- ASIO SDK: Steinberg-Lizenz (wird nicht mitgeliefert)
