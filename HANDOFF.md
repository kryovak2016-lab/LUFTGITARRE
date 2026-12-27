# LUFTGITARRE - Stand 27.12.2026

Erste spielbare Version als PR mit den Labels `test` und `hold` (baut nur Windows). Kein Release ohne Freigabe.

## Entscheidungen
- Offener Ton ist abgenommen (Hoerbeispiel 3), nicht mehr aendern. Palm Mute (Hoerbeispiel 4, `dsp/voice.h` Loop) wartet auf ein Urteil beim Spielen.
- Klangquelle nur FreePats FSBS (CC0). Die Referenzaufnahmen aus der Hoerrunde sind nicht selbst gespielt: nur Massstab, nie ins Repo.
- Spaeter evtl. eigene Gitarren-Aufnahmen (Mitte-Tonabnehmer, Bund 0/3/7/12, jede Saite; offen, Palm Mute, Extras).
- Oberflaeche: schwarze Gitarre, mintgruenes Schlagbrett, Gold, eine Leuchtfarbe (Mint). Kein Hersteller-Logo, Kopfplatte nicht im Bild.
- Funktionen nach dem Prinzip eines bekannten Gitarren-Plugins, aber eigene Muster, eigene Namen, eigene Sounds.

## Wo was steht
- `dsp/voice.h` Saiten, Palm Mute, Flageolett; `dsp/board.h` TONE, SQUEEZE, DRIVE, Verstaerker, Raum; `dsp/band.h` Spiellogik, Umschalttasten
  (MIDI 24-39), Musterhand; `dsp/patterns.h` 16 Muster; `src/` JUCE-Huelle und Panel (1500 x 960).
- Toene: `python3 tools/sound/bank.py PFAD/ZU/electric-guitar-FSBS-direct` -> `res/tones`.
- Bilder: `tools/design/guitar.py` und `front.py` (Blender: `pip install bpy`), dann `assets.py RENDERORDNER` -> `res/gui`. Aufrufe stehen in den Dateien.
- Die alten Abstimm-Skripte stehen in der Git-Geschichte (`sound/`).

## Bauen und testen
- `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DLG_TOOLS=ON -DLG_FORMATS=VST3` und `cmake --build build --target lg_test`,
  dann `xvfb-run -a .../lg_test shots` (Klang, Bedienung, Bilder). Mit `SEE=1` zeigt er Messwerte.
- `-DSWTD_STANDARD=ON`: Ziele `StandardTest`, `TuningTest`.

## Lehren
- Tonabnehmer-Umrechnung nie mit Rueckkopplung (verschmiert die Impulse). Palm Mute nie mit Filterbaendern aus einem offenen Ton (Marimba),
  sondern erste Schwingung der Aufnahme in eine Saitenschleife, die pro Umlauf Energie verliert.
- Keine Datei `strings.h` im Suchpfad: Sie verdeckt die Systemdatei, dann baut JUCE nicht.

## Naechste Schritte
1. Urteil ueber Klang und Oberflaeche abwarten (Palm Mutes!).
2. Danach Release: Label `mac` pruefen, Homepage-Karte, Manual-Seite, Discord-Post ueber den Postboten, `<!-- no-announce -->` in CHANGES.md pruefen.
