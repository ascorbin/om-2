# OM-2 v0.072

Firmware für den M-VAVE FM-1. Acht Gruppen: BOOM, TSS, SUB, HAUS, SAW, VOX und VIRUS mit je acht Klängen, ORIG mit 32 FM-Klängen. Handgezeichnete Monster, Pianoroll, acht Spuren, acht Tapes. Alle Klänge entstehen auf dem Gerät, ohne Samples.

**Stand:** frühe Version. Auf einem echten FM-1 von der Originalfirmware V15 und von OM-1 aus installiert, und wieder zurück zu OM-1.

## Installieren
1. FM-1 per USB anschließen. Wer Songs in OM-1 hat, macht vorher eine Sicherung.
2. Paket `om2-0.072.fwsc` einspielen, mit dem Browser-Installer oder mit `python3 base/tools/fm1_install.py om2-0.072.fwsc`.
3. Zurück zu OM-1: das OM-1-Paket genauso einspielen. OM-2 speichert an einem eigenen Platz und schreibt nicht in den Bereich der OM-1-Songs.

## Bedienung
| Taste oder Regler | Was es tut |
| --- | --- |
| PRESETS, ALGORITHM | Gruppe, Klang |
| SELECT | Tempo, auf den Seiten: nächste Seite |
| KNOB 1 bis 4 | die vier Regler des Klangs oder die vier Spalten der Seite |
| FX, SEL, ENV, LFO, GLO, ARP | Einstellungen, noch einmal oder HOME: zurück |
| SEQ | Pianoroll: KNOB 1 Zeit, 2 Tonhöhe, 3 Länge, 4 Anschlag, ALGORITHM auf einer Note Wahrscheinlichkeit (100 bis 10 %), auf leerer Stelle 1 oder 2 Takte; EDIT setzt oder löscht; SEL greift eine Note |
| EDIT halten (im Pianoroll) | Werkzeuge auf den weißen Tasten 1 bis 8 |
| MIDI-Seite | ARP drücken, SELECT eins weiter: CHAN (ALL oder 1 bis 16), BEND (aus, 2, 12 Halbtöne), WHEEL (Vibrato), PEDAL |
| PLAY-Seite | ARP drücken, SELECT zwei weiter: FX (EACH, ALL), MAX VOL, KEY VEL, TRANSP |
| SEQ halten | Spuren: Mute, Solo, Lautstärke. EDIT holt eine gelöschte Spur zurück |
| HOME halten | Tapes: weiße Tasten 1 bis 8, beim Spielen Wechsel am nächsten Takt. KNOB 1 bis 4: Tempo, Swing, Länge (1, 2, 4, 8 Takte), Click. EDIT holt ein gelöschtes Tape zurück |
| REC | nimmt auf, was gespielt wird. 1,6 s halten löscht die Spur der gewählten Gruppe, 3,2 s halten und noch einmal REC alle Noten; bei den Tapes: 1,6 s halten und noch einmal REC oder 3,2 s halten löscht das Tape, auch ein Demotape |
| SAVE | sichert das Tape sofort (kurze Tonlücke). Sonst sichert OM-2 von selbst, sobald es still ist. Halten setzt zurück: 0,9 s den Klang, 2,2 s die Gruppe, 4 s alles, und die Tapes 1 bis 4 werden wieder zu den Demos (Tapes 5 bis 8 und MAX VOL bleiben). Bei den Tapes 1 bis 4: halten und noch einmal SAVE holt die Demo |
| EDIT (Startbild) | hält die Reglerleiste fest |
| OCT- und OCT+ zusammen | zeigt Bilder pro Sekunde, Auslastung und Zahl der Kerne |

MIDI mit CHAN auf ALL: Kanal 1 spielt die gewählte Gruppe, Kanal 2 bis 9 die acht Gruppen. Mit CHAN 1 bis 16 spielt nur dieser Kanal, und zwar die gewählte Gruppe.

## Bauen
`base/` ist fm1-base, Stand 548a2b0, mit Untermodulen. `./build.sh` baut die Firmware (JIELI_TOOLCHAIN und AC79_SDK wie in base/README.md), `./build.sh --host` den Simulator.

- `core/` Klang, Zeichnung und Bedienung, ohne Gerätebezug
- `app/` Anbindung an den FM-1
- `port/web/` Browser-Fassung
- `tests/` Prüfungen

## Herkunft
fm1-base (Charles Vestal) und felucca-bsp (Leo Kuroshita, Hügelton Instruments) stehen unter MPL-2.0. Die Startwerte des Bildschirms und `app/hw/panel.h` stammen aus h1 von Jake Handy (MIT, `LICENSES/h1-MIT.txt`). ORIG: Klänge aus M-VAVEs Werksbank (fm1_open, Apache-2.0), dazu drei aus OM-1 und VIBES; Hüllkurven, Pegel und Algorithmen nach msfa und Dexed (Google Inc., Pascal Gauthier, Apache-2.0). Alles andere in `core/` ist neu, die Zeichnungen sind nach Bildern von Owi Mahn.

Was neu ist, steht in [CHANGELOG.md](CHANGELOG.md).
