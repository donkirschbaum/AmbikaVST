# Ambika VST

Software-Nachbau des **Mutable Instruments Ambika** (6-stimmiger hybrider Polysynth) als VST3/AU-Plugin für macOS (Universal Binary: Apple Silicon + Intel). Läuft auch als Standalone-App und unter Linux (VST3).

> Inoffizielles Community-Projekt, nicht mit Mutable Instruments verbunden. Grundlage ist die quelloffene Ambika-Firmware von Emilie Gillet (GPL v3).

## Was ist originalgetreu, was ist modelliert?

| Bereich | Umsetzung |
|---|---|
| **Voicecard-Digitalteil** (Oszillatoren, Sub-Osc, Transienten, Mixer, Crossmod, Fuzz, Crush, 3 Hüllkurven, Voice-LFO, Modulationsmatrix, Modifier, Portamento) | **Zeile für Zeile aus der Firmware portiert.** 8-Bit-Festkomma-Arithmetik bitgenau wie auf dem AVR (inkl. 16-Bit-`int`-Überläufen), Original-Wavetables und Lookup-Tabellen, 39 215,686 Hz Samplerate (20 MHz / 510), 40-Sample-Blöcke (~980 Hz Kontrollrate). |
| **Controller/Mainboard** (Voice-Allocation Mono/Poly/2× Unison/Cyclic, LFO 1–3 inkl. Clock-Sync, Arpeggiator mit 22 Patterns, 2 Step-Sequenzen + Notensequenz, Ragas/Mikrotunings, Groove-Templates) | **Aus der Firmware portiert.** |
| **DAC** | 12-Bit-DAC mit Zero-Order-Hold bei 39,2 kHz, inkl. „Crush“ (der Mikrocontroller schreibt nur jeden n-ten Wert). |
| **Analoge Filterkarten** | **Modelliert** (Zero-Delay-Feedback, 2× Oversampling = 78,4 kHz) nach den Ambika-Voicecard-Schaltplänen: **SMR4** (LM13700-OTA-Kaskade, 4-Pol-Tiefpass, OTA-VCA), **4P** (SSM2164, 4-Pol-Multimode LP/BP/HP), **SVF** (SSM2164, 2-Pol LP/BP/HP über 4052-Multiplexer). |
| **Analoge Eigenheiten** | RC-geglättete PWM-Steuerspannungen, VCA-Update mit einem Block Verzögerung wie auf der Hardware, Bauteiltoleranzen pro Karte (Cutoff, Resonanz, Pegel), Rauschen, Ausgangs-Koppelkondensator, weich sättigende Summierstufe. |

Die Filter-Modelle sind nach Gehör und Schaltung abgestimmt, nicht gegen eine echte Ambika gemessen. Die Charakteristik ist plausibel, Resonanzverlauf und Cutoff-Skalierung können aber von einem bestimmten Gerät abweichen.

## Installation (Windows)

1. `AmbikaVST-Windows.zip` aus dem neuesten Release herunterladen und entpacken.
2. Den Ordner `Ambika VST.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren.
3. Die DAW neu starten bzw. die Plugins neu scannen lassen.
4. Ohne DAW: `Ambika VST.exe` direkt starten (Standalone, Audio-/MIDI-Gerät unter „Options“ wählen).

Windows SmartScreen kann beim ersten Start der .exe warnen, weil sie nicht signiert ist („Weitere Informationen“ → „Trotzdem ausführen“). Benötigt Windows 10/11, 64 Bit.

## Installation (Mac)

### Variante A: fertig bauen lassen (empfohlen, kein Xcode nötig)

1. Dieses Projekt in ein eigenes GitHub-Repository hochladen.
2. Unter **Actions** läuft automatisch der Workflow „Build“ (ca. 10–15 Minuten).
3. Im fertigen Lauf das Artefakt **AmbikaVST-macOS** herunterladen und entpacken.
4. Kopieren:
   - `Ambika VST.vst3` → `~/Library/Audio/Plug-Ins/VST3/`
   - `Ambika VST.component` → `~/Library/Audio/Plug-Ins/Components/` (für Logic/GarageBand)
5. Da das Plugin nicht von Apple notarisiert ist, einmal im Terminal ausführen:
   ```
   xattr -cr ~/Library/Audio/Plug-Ins/VST3/"Ambika VST.vst3"
   xattr -cr ~/Library/Audio/Plug-Ins/Components/"Ambika VST.component"
   ```
6. DAW neu starten bzw. neu scannen lassen.

### Variante B: selbst bauen

Voraussetzungen: Xcode (aus dem App Store) und CMake (`brew install cmake`).

```
cmake -B build -G Xcode
cmake --build build --config Release --target AmbikaVST_VST3 AmbikaVST_AU AmbikaVST_Standalone
```

JUCE 8 wird beim ersten Konfigurieren automatisch heruntergeladen. Die fertigen Plugins liegen unter `build/AmbikaVST_artefacts/Release/`.

## Bedienung

Das Fenster zeigt alle Synth-Parameter direkt als Drehregler, gruppiert in Sektionen (OSC 1/2, MIXER, FILTER, ENVELOPE 1–3, LFO 1–3, VOICE LFO, MODIFIER 1–4, PART, ARPEGGIATOR, CLOCK, OUTPUT, MIDI). Jeder Regler zeigt oben den Namen und darunter den aktuellen Wert; beim Drehen erscheint der volle Name samt Wert in der blauen Anzeige oben rechts. Die Sektionen liegen in einem scrollbaren Bereich, falls das Fenster niedriger ist als der Inhalt.

**Transportzeile (oben):**
- **PLAY**: startet und stoppt den integrierten Step-Sequencer.
- **HOST / INT**: HOST synchronisiert Arpeggiator, Sequencer und LFOs auf das DAW-Tempo und den Transport; INT nutzt die interne Clock.
- **MASTER BPM** (40–240): das interne Tempo, wenn HOST aus ist.

**Drei Kacheln** öffnen jeweils eine große Ansicht, ein zweiter Klick schließt sie wieder:
- **MODULATION MATRIX**: 14 Slots mit Quelle, Ziel und Betrag, jeweils als volle Zeile.
- **CHORD SEQUENCER**: 16 Schritte, je Schritt bis zu **6 Noten** (ein Akkord), eigene **Velocity** (Balken ziehen oder Regler) und eigene **Länge** (1–8 Ticks; ein Tick ist die Taktung des Arpeggiators). Die Noten je Schritt stellt man über die Regler „STEP“ und „NOTE 1–6“ ein, nachdem man einen Schritt im Raster gewählt hat. „SEQUENCER OCTAVE“ versetzt das ganze Raster um −3 bis +3 Oktaven, „SEQUENCE LENGTH“ stellt die Länge (1–16 Schritte) ein. Der Sequencer läuft ohne gehaltene Taste mit.
- **SEQUENCER**: der firmwaregetreue Editor für Seq 1, Seq 2 und das Notenpattern (Balken ziehen; G/L-Reihe: Gate und Legato), dazu Regler für Längen und das Arp/Seq-Raster.

**Chord-Presets:** Der Chord-Sequencer hat eine eigene Bibliothek mit **200 Sequencer-Presets** („001 minor walk 001“ bis „200“), unabhängig von den 1074 Synth-Programmen. Die Auswahl erfolgt in der Chord-Ansicht mit dem Preset-Menü oder den Pfeilen. Eigene Änderungen werden mit dem Projekt gespeichert; „RESET PRESET“ stellt das eingebaute Preset wieder her. Die Presets werden deterministisch erzeugt (`tools/gen_chord_bank.py`).

Rechts oben: **1074 Presets** in Bänken (Golden Card der Original-Ambika mit Factory A, B, F, Multis und früher Werksbank, Community-Bänke und konvertierte Shruthi-Bänke; Details in `PRESETS.md`), Laden von Original-Ambika-Dateien (`.PRO`, `.syx`, `.MUL`) und Speichern als `.ambk`, Randomize. Die LED-Leiste unten zeigt die Voicecard-Aktivität und die LFO-Werte.

**Clock:** Standard ist HOST: Arpeggiator, Sequencer und synchronisierte LFOs laufen zum DAW-Tempo (24 ppqn) und starten mit dem Transport. Mit INT läuft die interne Clock wie auf der Hardware mit der ersten Note und stoppt nach der „Latch“-Zeit.

**MIDI:** Modwheel, Breath (CC 2, „whl2“), Expression (CC 4, „pdal“), Sustain, Pitchbend, Channel- und Poly-Aftertouch. Die CC-Zuordnungen der Ambika (z. B. CC 74 Cutoff, CC 71 Resonanz, CC 16–21 Oszillatoren) werden unterstützt. Alle Parameter sind in der DAW automatisierbar.

## Unterschiede zur Hardware

- **Ein Part pro Instanz.** Die Ambika ist 6-fach multitimbral; im Plugin entspricht das sechs Instanzen mit jeweils eigener Voicecard-Anzahl.
- **Chain-Modus** verhält sich wie Poly (es gibt keine zweite Ambika zum Verketten).
- Keine SD-Karte und keine Performance-Seite. Original-`.PRO`-, `.syx`- und `.MUL`-Dateien lassen sich aber laden, und die `.ambk`-Dateien nutzen exakt das Byte-Layout von Patch (112 Bytes) und Part (84 Bytes).
- Die Hardware rendert LFO 1–3 bei ~976 Hz auf dem Mainboard, das Plugin bei der Voicecard-Blockrate (~980 Hz). Der Unterschied ist nicht hörbar.
- Synchronisierte LFO-Rate „1/96“: In der Firmware läuft der Phasenwert über (Wert 65536 in 16 Bit), das Plugin nutzt 65535.

## Projektstruktur

```
src/engine/   Portierte Firmware (voicecard.cc, part.cc), Tabellen, Analogmodelle, Engine
src/plugin/   JUCE-Plugin: Parameter, Prozessor, Oberfläche, Presets
tools/        render_test (Engine → WAV), preset_test (alle Presets durch das Plugin),
              gen_resources.py (Konvertierung der Firmware-Tabellen),
              import_presets.py (Programme aus .PRO/.MUL/.syx → FactoryBank.inc)
```

Tests unter Linux/macOS:
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target ambika_render_test ambika_preset_test
./build/ambika_render_test .
```

## Lizenz

GPL v3 (siehe `LICENSE`), wie die Original-Firmware. Firmware, Wavetables und Lookup-Tabellen: Copyright 2011–2012 Emilie Gillet. „Ambika“ und „Mutable Instruments“ sind Namen bzw. Marken ihrer Inhaber; dieses Projekt ist nicht offiziell.
