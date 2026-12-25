# OM-2

Firmware for the M-VAVE FM-1 by Owi Mahn: a groovebox for house, acid and trance with eight hand-drawn monsters that move
with the music. 88 sounds, a pianoroll with probability, eight tracks and eight tapes. Drums, synths and drawing are made on
the FM-1 as it plays, without samples.

- **Install and manual (German):** [owimahn.de/om-2](https://owimahn.de/om-2/), in Chrome or Edge
- **Status: an early version.** Tested on a real FM-1: installed from M-VAVE's V15 and from OM-1, and left again for OM-1.
- **Back up first.** OM-2 can't read other firmwares' projects, presets or samples, and installing it may erase them.
- Community firmware with no warranty. It has nothing to do with M-VAVE.

<img src="docs/img/om2.png" width="240" alt="VIRUS, a blue dragon in front of an orange, pink and blue zigzag">

![The eight monsters: BOOM, TSS, SUB, HAUS, SAW, VOX, VIRUS and ORIG](docs/img/monsters.webp)

![The pages: tapes, pianoroll, global, MIDI, tracks, edit, FX, keys, envelope, LFO, arpeggiator and play](docs/img/pages.webp)

| Group | What it plays |
| --- | --- |
| BOOM | drums, eight kits |
| TSS | hats, shaker, ride, congas |
| SUB | basses, three of them acid |
| HAUS | piano, organ, chords |
| SAW | trance and rave leads |
| VOX | voices and choirs |
| VIRUS | pads and sequences in the manner of virtual analogue synths |
| ORIG | 32 six-operator FM sounds |

The manual is on [the install page](https://owimahn.de/om-2/#om2-en); [README.de.md](README.de.md) is in German.

## Build

Clone with `--recursive`. `./build.sh` builds the firmware with fm1-base's tools (JieLi's toolchain in `JIELI_TOOLCHAIN`, the
AC79 SDK in `AC79_SDK`: see `base/README.md`), `./build.sh --host` the simulator, `sh port/web/build.sh` the browser version, `tools/build_rfm1.sh`
the file for [RemoteFM1](https://github.com/Quixotic7/RemoteFM1FW) (`.rfm1`).

    cc -std=gnu99 -O2 core/*.c tests/ui.c -lm -o ui && ./ui
    cc -std=gnu99 -O2 core/*.c tests/cores.c -lm -o cores && ./cores
    node tests/rfm1.mjs build/om2-0.072.rfm1

## Credits

OM-2 is MIT licensed. It stands on [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal and
[felucca-bsp](https://github.com/hugelton/felucca-bsp) by Leo Kuroshita, Huegelton Instruments (both MPL-2.0). The panel's
start-up values in `app/hw/panel.h` and `app/app.c` were taken from [h1](https://github.com/jakehandy/h1) by Jake Handy (MIT,
`LICENSES/h1-MIT.txt`). ORIG's voices come mostly from M-VAVE's factory bank ([fm1_open](https://github.com/m-vave/fm1_open),
Apache-2.0), its envelopes and algorithms follow msfa and Dexed (Google Inc., Pascal Gauthier, Apache-2.0). The installer page
in `web/` is made from fm1-base's (MPL-2.0). The drawings are by Owi Mahn.
