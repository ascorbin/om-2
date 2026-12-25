# Changelog (deutsch)

## OM-2 0.072
- Demotapes lassen sich löschen: bei den Tapes REC halten und dann antippen oder einfach drei Sekunden halten; vom Monster aus löscht ALL ein Demotape ganz. EDIT holt es zurück
- Limiter mit Vorausschau: Akkorde mit vielen Tasten, etwa VOICE 5, bleiben sauber
- LFO mit neuem Ziel LOWPASS (TO), für alle acht Gruppen, auch das Schlagzeug

## OM-2 0.071
- Das Knirschen ab dem zweiten Ton ist behoben: Die Hälfte der Stimmen, die der zweite Prozessorkern rechnet, wurde bei jedem Block ein zweites Mal gerechnet, und jedes zweite Stück ging verloren
- Karierte Hintergründe bei BOOM GARAGE, HAUS ORGAN und VOX CHOP durch Zacken und Kreuze ersetzt
- `tests/cores.c` prüft alle 88 Klänge mit zwei Kernen gegen einen
- Die zusätzliche Verzögerung aus v0.07 ist wieder weg

## OM-2 0.07
- Klang von Grund auf geprüft: Snare, Becken und Kicks ohne Übersteuern, vor allem in HARD und RAVE (Demotape 3)
- Sägezähne, Filter und Schlagzeug rechnen sparsamer, die Klangschleifen liegen im RAM, ein Block wird im Voraus gerechnet (5,8 ms mehr Verzögerung)
- Hintergründe: wieder die aus v0.05, dazu zehn neue mit Zacken, Plus und Kreuzen nach einer Vorlage von Owi Mahn

## OM-2 0.06
- Klang: Ein neuer Anschlag schneidet den alten nicht mehr ab. Schlagzeug wird überblendet, eine Stimme mit demselben Ton klingt weiter und schlägt neu an, Lautstärke und PUMP springen nicht mehr
- Prellende Tasten lösen keinen zweiten Ton aus, das Speichern wartet, solange gespielt wird
- SUB mit acht Klängen: SINE, DONK, REESE, WOBBLE, FM, ACID SAW, ACID SCREAM, ACID FUZZ
- Vorspann eine Sekunde länger, mit Aus- und Einblendung
- Ältere Tapes werden übernommen; weggefallene SUB-Klänge werden durch den ähnlichsten ersetzt

## OM-2 0.05
- Klang: Stimmen werden bei hoher Last weich ausgeblendet statt hart abgeschnitten, mehr Luft vor dem Limiter
- ACID gehört jetzt zu SUB, LIFT ist entfallen
- SUB, HAUS, SAW und VOX mit neuen Hintergründen und mehr Bewegung
- MIDI-Seite
- Start halb so lang, mit Hall und langsamem Echo
- Ältere Tapes werden übernommen: ACID-Noten kommen zu SUB; hatte ein Tape beides, geht die SUB-Linie in eine freie Gruppe (ORIG, VIRUS oder SAW). LIFT-Noten entfallen.

## OM-2 0.04
- ORIG: die 3D-Zeichnung aus OM-1 vor bunten Hintergründen
- BOOM, TSS und SAW wilder, Rasterpunkte bewegen sich
- Start mit Donner und Blitzschlag
- SAVE 4 s legt die vier Demotapes wieder hin, Demos sind blau
- Zähler der Klänge

## OM-2 0.03
- SAVE halten setzt zurück, REC halten löscht, beides wie in OM-1
- Wahrscheinlichkeit je Note im Pianoroll
- vier neue Demotapes
- Startbild: nur die Wolke

## OM-2 0.02
- ORIG, 32 Klänge, mit den Korrekturen aus OM-1
- Startbild: Wolke, Blitz und Melodie im Gleichtakt
- acht Farbwelten je Gruppe, VIRUS mit 30 Zeichnungen des Drachen
- PLAY-Seite, Tape-Länge, Swing und Click bei den Tapes, Löschen von Spur und Tape
- Tapes aus v0.01 werden übernommen
