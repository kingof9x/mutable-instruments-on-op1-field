# braids for the OP-1 Field

A new synth engine for the OP-1 Field, called **braids**. It plays 15 of the
oscillator "models" from Mutable Instruments **Braids** (a well-known Eurorack
module by Emilie Gillet), ported from the **Macro Osc** machine that the Open-XY
project made for the OP-XY.

This is an unofficial port. It is not made, checked or endorsed by Mutable
Instruments or Emilie Gillet; Braids' code is used under its MIT licence. The
page's paisley art is this project's own drawing, in the spirit of the pattern
printed on the module's panel.

It runs on [open-field](https://github.com/LaP0573/open-field), which lets the
OP-1 Field load extra engines from small files called **packs**. This folder
builds one pack, `braids.pack`.

> **Status: built on a computer, not yet tried on an OP-1 Field.**
> The pack compiles with open-field's own tools, and a computer test plays every
> model and checks the sound. Nobody has played it on a real unit yet, so how
> it sounds there, how much of the processor it uses, and whether the page looks
> right are all still unknown. See [What has been tested](#what-has-been-tested).

## What you need

- An OP-1 Field on OS 1.7.3 with open-field installed, and a recent
  open-field `base.pack` (the engine needs the base's level 10, which every
  current release has).
- The file `braids.pack`, in this folder (or build it yourself: see
  [Building it](#building-it)).

## Putting it on the unit

You do these steps yourself; nothing here touches your unit automatically.

1. Copy `braids.pack` into the `packs` folder on the OP-1 Field (or use the
   **+** button in the packs section of open-field's install page).
2. Restart the unit.
3. On a synth sound, hold **shift** and press **T1**. The engine list is in
   alphabetical order: **braids** sits among the unit's own engines.
4. Play. Press **T1** to see its page.
5. Restart once more and the two bundled sounds, **glass wave** and **fold
   bass**, appear in a `braids` folder of the sound browser (if the unit has
   room for them plus 20 spare sounds).

**To remove it**, delete `braids.pack` from `packs` and restart. Sounds saved
with it then play silently (or as the stock `dsynth` engine without open-field)
until you put it back; nothing is lost.

**If the unit does not start normally** with the pack: hold the **help** key
while switching on. That starts the unit without any packs, and you can delete
the file in disk mode. (This is open-field's standard safe start.)

## The knobs

| Knob | Without shift | With shift |
| --- | --- | --- |
| Blue (1) | **model**: which of the 15 sounds (below) | **bits**: 16 is clean, lower is crunchier (down to 2) |
| Second (2) | **timbre**: the model's main tone control, 0 to 100 | **rate**: 44.1 kHz is clean; lower holds samples longer for a lo-fi, aliased sound (down to 2.8 kHz) |
| Third (3) | **color**: the model's second tone control, 0 to 100 | **drift**: a slow random wobble of the pitch, like an old analog oscillator (0 is off) |
| Red (4) | **ratio**: FM ratio, from 0.5 to 8 times the note | **fm depth**: how much FM bends the pitch (0 is off) |

## The page

Press **T1** to see it. Behind everything is a dark grey paisley, two woven
bands and a small knot beside the name, drawn once by `tools/make_art.py` and
stored in the pack as a 1-bit picture (`braids_art.h`, 13,440 bytes). In the
middle, a red four-character display shows the model's code, as the module's
display does, with the unlit segments faintly visible. The model's full name
sits beside **braids**. The four knob values are large, in the knobs' colours
(model as *13/15*), and the shift values sit small beneath them.

Timbre, color, drift and fm depth show one decimal (for example 42.5): they
move in steps of a tenth so sweeps stay smooth. The OP-1's own envelope, play
modes, glide, effects and LFOs all work as with any engine. An LFO aimed at a
value moves its number on the page as you hear it.

**FM** here means: a hidden sine wave at *ratio* times the note pushes the
model's pitch up and down. At full depth the pitch swings between zero and
twice the note. It works on every model, which gives even the drums and plucks
metallic, bell-like or growling tones.

## The 15 models

| # | Code | Name | Timbre | Color |
| --- | --- | --- | --- | --- |
| 1 | csaw | Classic Saw | notch width (analog-style saw quirk) | notch depth |
| 2 | mrph | Wave Morph | triangle to saw to square to pulse | filter and fuzz |
| 3 | swsq | Saw Square | saw shape | blend saw to square |
| 4 | fold | Sine Tri Fold | wavefolding amount | blend sine fold to triangle fold |
| 5 | buzz | Comb Buzz | brightness | detune of a second buzz |
| 6 | sqsb | Square + Sub | pulse width | sub level (one or two octaves down) |
| 7 | swsy | Saw Sync | sync pitch (the "tearing" sweep) | blend |
| 8 | saw3 | Triple Saw | detune of saw 2 | detune of saw 3 |
| 9 | vosm | VOSIM Formant | formant 1 | formant 2 |
| 10 | fm | Two-Op FM | FM amount | modulator ratio |
| 11 | fbfm | Feedback FM | FM amount | modulator ratio |
| 12 | pluk | Plucked String | decay | pluck position |
| 13 | wtbl | Wavetable | position in the table | which of 20 tables |
| 14 | kick | Kick Drum | decay | brightness |
| 15 | snar | Snare Drum | tone balance | snappiness |

These follow Braids' own meanings for timbre and color, so Braids manuals and
videos apply. Note that the built-in **FM** models (10 and 11) have their own
FM on timbre and color, separate from the ratio and fm depth knobs.

## The two sounds it brings

- **glass wave**: Wavetable with a slow attack, a little drift and spring reverb.
- **fold bass**: Sine Tri Fold, mono, with a punchy envelope.

## Why 15 models and not 47

Every engine on open-field has a strict time limit: each voice must finish its
work for every slice of sound (1.45 thousandths of a second) within 40,000
processor cycles, and six voices can play at once. The full Macro Osc has 47
models. To keep this first version safe and small, 15 were chosen for variety
(saw and square shapes, wavefolding, FM, wavetable, formant, a plucked string
and two drums) from the ones that are clearly inside the limit. The other 32
are left out:

| Left out | Why |
| --- | --- |
| Saw + Sub | almost the same as Square + Sub, which is included |
| Square Sync | almost the same as Saw Sync, and costlier on the OP-XY |
| Triple Square, Triple Triangle, Triple Sine | variations of Triple Saw; each costs the same three oscillators |
| Ring Mod | overlaps the FM and sync sounds |
| Saw Swarm | six oscillators plus a filter: on the OP-XY it measured 3.75 % of a block with FM, above its 3.5 % guideline |
| Saw Comb | needs a delay line from a shared pool on the OP-XY, and overlaps Comb Buzz |
| Toy Circuit | runs four times oversampled; its sound overlaps the bits and rate knobs |
| Lowpass, Peak, Bandpass and Highpass Sweep | the OP-1 has its own filters, and these update once per call, which ties them to the call size |
| Vowel Speech | a large speech model, among the costlier on the OP-XY (3.44 % with FM) |
| Vowel FOF | a second formant model; VOSIM is included |
| Harmonics | one of the two heaviest on the OP-XY (4.07 % with FM) even with hand-written assembly, and it divides by changing numbers, which an open-field engine may not do |
| Chaotic FM | a third FM model; two are included |
| Bowed String, Blown Reed, Flute | delay lines that follow the pitch; the OP-XY port had to limit their FM depth to stay sounding, and Flute measured 3.50 % with FM |
| Struck Bell | the heaviest model without FM on the OP-XY (3.62 %) |
| Struck Drum | heavy on the OP-XY (3.40 %, 3.63 % with FM); Kick and Snare are included |
| Cymbal | costlier noise filters; two drums are included |
| Wave Map | heavy (3.65 % with FM) and needs a 128 KB rebuilt table |
| Wave Line | needs the same large rebuilt table; Wavetable is included |
| Wave Chords | needs a 16 KB chord table and the OP-XY's hand-written assembly to stay cheap |
| Filtered Noise, Twin Peaks, Particle Noise | the noise family was not ported in this version; the Snare covers noise |
| Clocked Noise | divides by a changing number, which would have to be reworked first |
| Granular Cloud | 3.56 % with FM on the OP-XY, and its grain tables |
| QPSK Modem | a novelty data-modem sound, left for later |

The percentages are the OP-XY's own measurements on hardware (the share of one
block that a whole voice took), from the Open-XY Macro Osc's performance
report. Several of the left-out models would probably fit too; they can be
added in a later version once the 15 here have been measured on a unit.

## How it fits in the time limit (the estimate)

The OP-1 Field asks an engine for 128 samples at 88,200 per second. Braids'
tables in the OP-XY port were made for 44,100 per second, and the OP-XY plays
exactly 64 samples at 44,100 per second in the same time slice. So this engine
**renders 64 samples at 44,100 Hz with the OP-XY's tables, then doubles them**
to 88,200 Hz with a small smoothing filter (a "4-tap halfband interpolator").

Why this way rather than running Braids at 88,200 Hz directly:

- **Half the work.** Running at 88,200 Hz would mean twice as many samples per
  block, roughly twice the cycles. Doubling afterwards costs about 1,000 to
  1,500 cycles a block.
- **Proven tables.** The OP-XY port's 44,100 Hz tables, delay lengths and
  decay times are used unchanged, so the models sound as on the OP-XY. Running
  at 88,200 Hz would need new tables and retuned delays and decays.
- **Same workload as a measured device.** On the OP-XY, one voice of the
  included models measured 1.96 % to 3.43 % of its block without FM and up to
  4.08 % with full FM, including the OP-XY's own voice processing. Its block is
  580,352 cycles, so that is about 11,400 to 19,900 cycles (up to 23,700 with
  FM) for the same 64 samples.

This port is plain C++ rather than the OP-XY's tuned version and hand-written
assembly, so it is slower per sample. A computer test (`tests/host_test.cpp
--time`) times every model at its heaviest settings against a reference loop
whose Blackfin instruction count was read from the pinned compiler's output
(1,042 instructions). That gives, per voice per block:

| Model | No FM | Full FM |
| --- | ---: | ---: |
| Triple Saw (heaviest with FM) | about 13,700 | about 21,500 |
| Square + Sub | about 15,000 | about 20,800 |
| Plucked String (heaviest without FM) | about 20,000 | about 12,900 |
| Sine Tri Fold | about 16,800 | about 17,400 |
| Two-Op FM (lightest) | about 4,700 | about 8,000 |

Instructions are not cycles: memory waits and branches on the Blackfin can add
a third to a half again. Allowing for that, the heaviest case comes to roughly
30,000 to 32,000 cycles, so the pack declares **36,000 cycles a voice** (the
open-field limit is 40,000). To hold the FM cost down, the eight analog-style
models retune their FM every 16 samples (the OP-XY used 8); the digital models
keep 8. **This is an estimate from a computer, not a measurement**: the real
figure must come from the unit's own log (open-field writes each engine's peak
and average cycles to it), ideally with a computer's USB audio open, which adds
load.

The OP-XY's hand-written assembly routines were not carried over: they are
tied to the OP-XY port's rebuilt table layouts and its SDK's way of calling
native code, and the plain C++ is estimated to fit. They are the obvious next
step if the unit's log shows a model running hot.

## Differences from the OP-XY Macro Osc

- 15 of the 47 models (see above). The model knob steps through those 15.
- The engine runs Braids at 44,100 Hz and doubles to 88,200 Hz (the OP-XY plays
  44,100 Hz directly). The doubling adds about 45 microseconds of delay.
- Braids is called with 32 samples at a time (the OP-XY used 24, 24 and 16),
  so open-field's no-division rule can be met with shifts. With FM on: 16
  samples for the analog-style models, 8 for the digital ones.
- The analog oscillators' anti-aliasing (BLEP) timing uses a division-free
  reciprocal, accurate to about 3 parts in 65,536 (tested against exact
  division over every possible divisor).
- Each voice keeps its own plucked-string memory (8 KB a voice) instead of the
  OP-XY's shared pool, so a plucked note is never cut off by another.
- Timbre, color, drift and FM depth have 1,001 steps; ratio has 177 steps
  through the OP-XY's twelve ratio points; rate has 65 steps over four octaves.
- Output peaks about 7 dB under full scale. The bundled sounds use the
  OP-1's volume setting to balance it; you may want to adjust volume per sound.

## What has been tested

On a computer only:

- **The pack builds** with open-field's tools and the pinned Blackfin compiler
  (`build.py`), producing `braids.pack` (80,884 bytes). The build checks the
  pack's structure, its card and its two sounds.
- **Host test** (`tests/host_test.cpp`): every model at five notes (from low C
  to high C) in five settings (defaults, timbre/color at both ends, FM on, bits
  and rate down): silent before a note, not silent after, never above 98 % of
  full scale, every sample written. It also checks pitch (within 5 cents; it
  measures about 0.8 cents flat), the division-free quotient against exact
  division, and the page: its texts, every pixel of the art and all 56
  display segments drawn. Result: 375 cases, 0 failures.
- **Browser build** (`web/`): the same `braids.cpp` compiled to WebAssembly
  plays every model sample for sample the same as the computer test (15 models,
  2 s each, 0 samples different), and paints the page in about 1 ms on a PC.
  The browser demo ([demo/braids.html](../demo/braids.html)) plays it and shows that page.

**Not tested**: anything on an OP-1 Field. That includes the real cycle cost
(the numbers above are estimates), whether six voices of the heaviest models
fit together with effects, loudness against the built-in engines, how the page
looks on the screen and how long it takes to paint there (about 1 ms on a PC; the
unit is slower), and whether the two sounds install. If you try it, the
unit's log (`logs/` in disk mode) records the engine's cycles under
`op1f_engines`.

## Building it

GitHub Actions does all of this on every push ([.github/workflows/braids.yml](../.github/workflows/braids.yml)),
against the open-field and open-xy commits pinned in [open-field.json](../open-field.json): the computer test on
Linux (its WAVs are saved as **braids-test-sounds**), a check that `demo/braids.html` holds the WebAssembly of this
code, and the pack itself on Windows (saved as **braids-pack**, and compared with the committed `braids.pack`).

To do it yourself, you need Python 3 and a checkout of open-field with its toolchain:

```bash
git clone https://github.com/LaP0573/open-field
cd open-field
git clone https://github.com/etcetc000/open-xy open-xy
python open-xy/sdk.py toolchain fetch
```

Then, from this repository's root (the output folder must be new or empty):

```bash
python -I braids/build.py --open-field <path to open-field> --out <new folder>
```

`build.py` copies open-field's tools and this folder into a work folder inside
`--out` and builds `braids.pack` there; it writes nothing into open-field.
After changing `recipe.json`, add `--make` to write `braids_card.s` again.

To run the computer test (needs a C++ compiler that can make 32-bit programs):

```bash
python -I braids/tests/run.py --open-field <path to open-field> --cxx "g++ -m32"
```

On Windows without a compiler, `zig` works: `--cxx "zig c++ -target x86-windows-gnu"`.
Add `--wav <folder>` to write a WAV of every model, or `--time` for the timing
estimate.

To rebuild `braids_tables.h` from the OP-XY machine's tables:

```bash
python -I braids/tools/make_tables.py --macroosc <open-xy-core-machines>/machines/macroosc --out braids/braids_tables.h
```

To draw the page's art again (`braids_art.h`; add `--pgm art.pgm` for a picture to look at):

```bash
python -I braids/tools/make_art.py
```

To build the browser copy (needs `zig`) and put it into the browser demo:

```bash
python -I braids/web/build_wasm.py --open-field <path to open-field> --zig zig --out <folder> --demo demo/braids.html
```

## Files

| File | What it is |
| --- | --- |
| `recipe.json` | The pack's description: name, version, sources, and the engine (8 values, 36,000 cycles, 8 KB a voice, two sounds) |
| `braids.cpp` | The engine: pitch, FM, bits, rate, drift, the doubling to 88,200 Hz, and the T1 page |
| `braids_art.h` | The page's paisley art, 1 bit a pixel (generated by `tools/make_art.py`) |
| `braids_port.h` | The ported Braids code for the 15 models |
| `braids_tables.h` | Braids' lookup tables at 44,100 Hz (generated by `tools/make_tables.py`) |
| `pitch.h` | The OP-XY port's pitch table |
| `braids_card.s` | The pack's card, generated from `recipe.json` by open-field's tools (do not edit) |
| `glass_wave.json`, `fold_bass.json` | The two bundled sounds |
| `build.py` | Builds the pack with an open-field checkout |
| `tests/host_test.cpp`, `tests/run.py` | The computer test and its runner |
| `tests/reference.h`, `tests/count_reference.cpp` | The timing reference and the file used to count its Blackfin instructions |
| `tools/make_tables.py` | Writes `braids_tables.h` |
| `tools/make_art.py` | Draws the page's art and writes `braids_art.h` |
| `web/browser.cpp`, `web/build_wasm.py`, `web/font5x7.h` | The browser copy: this engine compiled to WebAssembly with stand-ins for the base's drawing (never part of the pack) |
| `braids.pack` | The built pack, version 1: 80,884 bytes, SHA-256 `4333d2d113fb9dff62e43f5ce8c78c11e7cf0850b5c6d79f422bf85d2a19718c`. Built on a computer; not yet tried on a unit |
| `NOTICE` | The licences: Braids (Emilie Gillet), Open-XY contributors, open-field contributors, all MIT |

## Credits

Braids and its models are by Emilie Gillet (Mutable Instruments), MIT. The
OP-XY Macro Osc port, its 44,100 Hz tables and its FM, bits, rate and drift
design are by the Open-XY contributors, MIT. open-field and its example engine
`pluck`, on which this engine's frame function is modelled, and the base's
5 x 7 font copied into `web/font5x7.h` for the browser copy, are by the
open-field contributors, MIT. The page's art is this project's own. See [NOTICE](NOTICE).
