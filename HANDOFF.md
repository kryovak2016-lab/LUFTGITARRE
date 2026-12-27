# LUFTGITARRE - Stand 27.12.2026

Noch kein Plugin, erst Klang und 3D-Modell.

## Klang (`sound/`)
- `prep.py` macht aus den CC0-Aufnahmen (https://github.com/freepats/electric-guitar-FSBS-direct) die `pack.bin` (liegt nicht im Repo).
- `Engine.h`: sechs Saiten, echte Anschlaege, Palm Mute, Flageolett, Tremolo, tote Saite, Slide, gebundene Toene, Verstaerker.
- `main.cpp`: Spiellogik mit Umschalttasten C1 offen, C#1 Palm Mute, D1 Flageolett, D#1 Tremolo, E1 tote Saite, F1 Slide, F#1 ausklingen, G1 Stopp, G#1 Slide abwaerts.
- `tone.txt`: 32 Klangwerte, mit `fit.py` auf Referenzaufnahmen abgestimmt (Referenzen stammen aus einem Plugin: nur Massstab beim Abstimmen, nie ins Repo oder ins Plugin).
- `palm.txt`: 20 Werte fuer den Palm Mute, abgestimmt mit `fitp.py` (vergleicht Mel-Bilder Note fuer Note).
- Offener Klang ist abgenommen (Hoerbeispiel 3), nicht mehr aendern.
- Lehren: Tonabnehmer-Umrechnung nie mit Rueckkopplung (verschmiert die Impulse). Palm Mute nie mit Filterbaendern aus einem offenen Ton bauen (klingt nach Marimba), sondern: erste Schwingung der Aufnahme in eine Saitenschleife, die pro Umlauf Energie verliert, plus Kompressor. Referenzen mit verschiedenem Klang nie mischen.

## Oberflaeche (`tools/parts/render_guitar.py`)
- Schwarzer Lack, mintgruenes Schlagbrett, goldene Hardware, Ahornhals. Kein Hersteller-Logo, Kopfplatte nicht im Bild.
- Offen: Licht heller, Buchsenmulde, Bruecke.

## Naechste Schritte
1. Hoerrunde 4 abwarten (Palm Mute neu).
2. Pattern-Spieler mit eigenen Mustern, Effektkette, Oberflaeche.
3. Vor dem ersten PR: Ablaeufe (build, automerge, auto-release), VERSION, CHANGES.md auf main legen.
