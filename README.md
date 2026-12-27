# DFD ACID ENGINE 2 · Vibe for VIBE FM

**Two complete mono synths, a line for each, and lines that answer each other.** Every note is an asteroid: it leaves a beat early and hits the planet when the note sounds. It runs in your DAW through VIBE FM VST, in the browser (the Playground) and on the VIBE FM hardware, all from the same `.wasm`.

*[Español abajo](#español)*

[![The film: tap to watch it with sound](docs/images/film.gif)](https://cdn.jsdelivr.net/gh/drophlex/DFD-ACID-ENGINE-2-VIBE@main/docs/video/DFD-ACID-ENGINE-2-VIBE.mp4)

![The stage: the planet, both lines, the styles](docs/images/stage.png)

**DARK FUNK DURCAL DESIGN · DESARROLLADO EN POLARIS SOUND LAB · MÉRIDA, YUCATÁN, MÉXICO**
Instagram [@polaris.sound.lab](https://www.instagram.com/polaris.sound.lab/) · YouTube [PolarisSoundLab](https://www.youtube.com/PolarisSoundLab)

[▶ **The film (1:42)**](https://cdn.jsdelivr.net/gh/drophlex/DFD-ACID-ENGINE-2-VIBE@main/docs/video/DFD-ACID-ENGINE-2-VIBE.mp4) · [⤓ **Download**](https://github.com/drophlex/DFD-ACID-ENGINE-2-VIBE/releases/latest) · [📘 **Manual EN**](manual/DFD-ACID-ENGINE-2-Vibe-Manual-EN.pdf) · [**ES**](manual/DFD-ACID-ENGINE-2-Vibe-Manual-ES.pdf)

[![Donate with PayPal](https://img.shields.io/badge/Donate-PayPal-FF3D00?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/cgi-bin/webscr?cmd=_xclick&business=drophlex%40gmail.com&item_name=Support%20DFD%20ACID%20ENGINE%202&currency_code=MXN&no_shipping=1)

It's free and open source (GPL-3.0). If it makes your tracks better, a donation keeps the lab running.

## Start here

1. Press **PLAY**. It plays at once.
2. Press **NEW** (F1, or DATA pressed) until you like something. DATA turned walks through the lines.
3. Press **ANSWER** (F3). The other voice gets a line for the places where this one is silent.
4. Hold **SHIFT** and turn **A** and **B**: cutoff and resonance, on every page.

## What it does

| | |
|---|---|
| **Two voices** | saw, pulse, sub and noise into a 24 dB ladder filter, envelope, LFO with delay, accent, glide. The filter keeps its low end when the resonance is up |
| **Two lines** | 1 to 64 steps each, with their own length and speed. Accent, slide, hold, repeats, chance, note length |
| **Ideas** | 10 styles × 12 keys × 8 scales × 999 lines. NEW, VARY, ANSWER, KEEP a voice while the other changes, 12 steps of UNDO |
| **24 sounds** | basses, leads, stabs, sequences, a pad and percussion, matched in level |
| **Song** | 8 patterns, chained up to 64 long |
| **Space** | chorus, tempo echo and reverb with a send per voice; hold DUB to throw a voice into the echo |

## What it uses that the FM-1 can't

| VIBE feature | in DFD ACID ENGINE 2 |
|---|---|
| **480 × 320 screen** | the planet, software-rendered, 16 steps with their notes, eight values a page |
| **The stage** | a big planet you can drag (cutoff × resonance), both lines to click, styles, patterns |
| **Audio in (IN 1)** | **DUCK:** your kick ducks both voices. **FILTER:** your sound through voice A's filter, opened by its line. **BOTH** |
| **MIDI out** | sample-exact, on one channel or two, plus MIDI clock |
| **CV / gate** | voice A: 1 V/oct and gate |
| **The DAW's song position** | starts, stops, loops and jumps with the song |
| **The Editor** | 86 parameters in 13 cards, automatable, with the envelope and the filter drawn |
| **16 pads** | the steps of the voice in hand; on SONG, the patterns |

## Controls

| | |
|---|---|
| **A / B** | the voice / its sound. On **SEQ**: the step / its note |
| **SHIFT + A / B** | cutoff / resonance, on every page |
| **DATA** | the next line; pressed, a new idea. On **SEQ** pressed: step on / off. On **SONG**: the pattern |
| **Encoders 1–4** | the four values shown; SHIFT: the second row; pressed: back to the start value |
| **F1–F6** | what is written above them; SHIFT shows their second job |
| **K1–K6** | PLAY · FILTER · OSC · MOTION · SPACE · SEQ. K5 again: OUTPUT. K6 again: SONG |
| **PADS** | steps; SHIFT + pad: accent |
| **KEYS / MIDI IN** | play the voice in hand. With **REC** they write: step by step when stopped, on the nearest step when playing |
| **PLAY / STOP** | run and stop (the DAW leads when it plays). SHIFT + STOP: all notes off |
| **HOME · MENU · RETURN** | the controls · credits · the PLAY page |
| **Touch** | tabs, voices, sounds, steps and patterns answer a tap |

A picks the step and B sets its note on SEQ because Sven Trogus suggested it for the first [DFD ACID ENGINE](https://github.com/drophlex/DFD-ACID-ENGINE-VIBE). It turned out to be the best way to write a line, so this one was built around it.

**1 or 2?** The first DFD ACID ENGINE is one voice, dirty and direct. This one has two voices that talk to each other. They sit well together.

## Build it

You need Zig 0.13.0, Node 18+ and the [VIBE FM SDK](https://github.com/Vibe-FM-SDK/vibe-fm-sdk):

```sh
git clone https://github.com/Vibe-FM-SDK/vibe-fm-sdk.git ../sdk
SDK=../sdk sh build.sh                       # -> build/dfd-acid-engine-2.wasm + .zip
node ../sdk/tools/vibe-check.mjs build/dfd-acid-engine-2.wasm
```

**Layout:** `dfd-acid-engine-2/main.c` is the Vibe: pages, events, the two flows. `planet.c` draws the planet. `engine.cpp` puts a C face on the engine. `engine/mizar.h` is the engine and `engine/lab.h` its sounds and its line generator. `tools/` makes the film, the pictures and the manual from what the Vibe itself draws.

Built with the VIBE FM SDK (Apache-2.0, © Sven Trogus). All sound is synthesized; there are no samples. An original instrument in the tradition of the two-line composers of 1983. No manufacturer's code, samples or artwork.

---

## Español

**Dos sintes mono completos, una línea para cada uno, y líneas que se contestan.** Cada nota es un asteroide: sale antes y choca con el planeta justo cuando suena. Corre en tu DAW (VIBE FM VST), en el navegador (Playground) y en el hardware VIBE FM, siempre con el mismo `.wasm`.

1. Pica **PLAY**. Suena de inmediato.
2. Pica **NEW** (F1, o DATA presionado) hasta que algo te guste. Girar DATA recorre las líneas.
3. Pica **ANSWER** (F3). La otra voz recibe una línea para los huecos que deja la primera.
4. Con **SHIFT** apretado, gira **A** y **B**: cutoff y resonancia, en cualquier página.

- **A / B:** la voz y su sonido. En **SEQ**, el paso y su nota.
- **K1–K6:** PLAY · FILTER · OSC · MOTION · SPACE · SEQ. K5 otra vez abre OUTPUT y K6 otra vez abre SONG.
- **IN 1:** tu bombo agacha las dos voces (DUCK) o tu guitarra pasa por el filtro de la voz A (FILTER).
- **Salidas:** MIDI exacto, CV / gate y reloj. En tu DAW arranca, para, repite y salta con la canción.

El manual completo en español está en [`manual/`](manual/DFD-ACID-ENGINE-2-Vibe-Manual-ES.pdf).

**DARK FUNK DURCAL DESIGN · DESARROLLADO EN POLARIS SOUND LAB · MÉRIDA, YUCATÁN, MÉXICO** · Gratis y de código abierto (GPL-3.0). [Dona con PayPal](https://www.paypal.com/cgi-bin/webscr?cmd=_xclick&business=drophlex%40gmail.com&item_name=Support%20DFD%20ACID%20ENGINE%202&currency_code=MXN&no_shipping=1).
