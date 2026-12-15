# mutable-instruments-on-op1-field

Porting the open-source firmware of Mutable Instruments' Eurorack modules to the **OP-1 Field**, as engine packs for
[open-field](https://github.com/LaP0573/open-field).

These are unofficial ports. They are not made, checked or endorsed by Mutable Instruments or Emilie Gillet. Each port
uses the module's published code under its own licence, and keeps that licence's notice. The page art is this project's
own drawing, in the style of the patterns printed on the modules' panels.

> **Nothing here has been tried on an OP-1 Field yet.** Everything so far is built and tested on a computer only.
> Installing packs on a unit is done by its owner, at their own risk: see each port's README.

## What is here

| Folder | What |
| --- | --- |
| [braids/](braids/) | **braids**: Braids' macro oscillator as an OP-1 Field synth engine (15 models), with its page, tests and tools. See its [README](braids/README.md) |
| [demo/braids.html](demo/braids.html) | Play braids in a web browser: the pack's own code compiled to WebAssembly, with its page |
| [docs/design/](docs/design/) | Design notes, the page sketches and the chosen page |

To try the demo, download `demo/braids.html` and open it in a recent desktop browser (Chrome, Edge or Firefox), then
click **Start audio**.

## The modules

In order of first release (dates from Mutable Instruments' own
[documentation](https://pichenettes.github.io/mutable-instruments-documentation/), module timeline). Where a module
had a later redesign with new firmware, it has its own row.

**Fit on the OP-1 Field** is where a port would live: open-field packs can add **synth** engines, **drum** engines,
**sequencers** and **effects** (sound stages). open-field has no slot for a new LFO, so LFO-style modules would work
inside one of the others (the unit's own LFO can already move a pack's values).

**Code** is whether Mutable published firmware to port (in [pichenettes/eurorack](https://github.com/pichenettes/eurorack)),
and its licence: the STM32 modules' code is MIT; the AVR modules' code is GPL-3.0, so a port of those must be GPL-3.0
too. Analog modules have no firmware: a port would be modelled from their circuits.

**Status:** **In progress**, **Ported** (built and tested on a computer), **Tested on a unit**, **Not started**, or
**Not a fit** (nothing to gain on the OP-1 Field).

| Released | Module | What it does | Fit on the OP-1 Field | Code | Status |
| --- | --- | --- | --- | --- | --- |
| Aug 2013 | Grids | Topographic drum sequencer: a map of beat patterns, with density per part | Sequencer (drums) | Firmware, GPL-3.0 (AVR) | Not started |
| Aug 2013 | **Braids** | Macro oscillator: up to 47 synthesis models in its last firmware (VA, FM, wavetable, physical models, drums) | Synth | Firmware, MIT | **In progress** ([braids/](braids/): 15 models, computer-tested, not yet on a unit) |
| Aug 2013 | Edges | Four chiptune oscillators with a MIDI-like input | Synth | Firmware, GPL-3.0 (AVR) | Not started |
| Aug 2013 | Ripples | Analog 2/4-pole filter | Effect (filter) | Analog, modelled | Not started |
| Aug 2013 | Volts | +5 V power module | Not a fit (power supply) | — | Not a fit |
| Mar 2014 | Tides | Tidal modulator: looping envelopes and LFOs, also at audio rate | Synth (audio-rate oscillator); LFO role inside other packs | Firmware, MIT | Not started |
| Mar 2014 | Frames | Keyframer: morphs between stored settings; also a mixer | Sequencer, or modulation inside other packs | Firmware, MIT | Not started |
| Mar 2014 | Yarns | MIDI-to-CV interface with arpeggiator, sequencer and Euclidean rhythms | Sequencer (arpeggiator, Euclidean) | Firmware, MIT | Not started |
| Aug 2014 | Peaks | Dual envelope, LFO, tap-tempo LFO, and simple 808-style drums | Drum engine (its drums); LFO role inside other packs | Firmware, MIT | Not started |
| Jan 2015 | Clouds | Granular texture processor: freeze, smear, pitch-shift, reverb | Effect | Firmware, MIT | Not started |
| Jan 2015 | Shelves | Analog EQ with filters | Effect (EQ) | Analog, modelled | Not started |
| Jan 2015 | Elements | Modal synthesis voice: bow, blow and strike exciters into a resonator, plus reverb | Synth (heavy on the processor) | Firmware, MIT | Not started |
| Jan 2015 | Streams | Dual dynamics gate: envelope follower into a VCA and filter (low-pass gate) | Effect | Firmware, MIT | Not started |
| Feb 2015 | Shades | Triple attenuverter | Not a fit (utility) | — | Not a fit |
| Feb 2015 | Branches | Dual Bernoulli gate: coin-toss routing of triggers | Sequencer (probability on notes) | Firmware, GPL-3.0 (AVR) | Not started |
| Sep 2015 | Links | Buffered multiple and mixer | Not a fit (utility) | — | Not a fit |
| Nov 2015 | Warps | Meta-modulator: cross-modulation, ring modulation, vocoder, wavefolding | Effect, or synth with its own oscillator | Firmware, MIT | Not started |
| Dec 2015 | Rings | Resonator: modal, sympathetic strings and string models | Synth, or effect (resonate any sound) | Firmware, MIT | Not started |
| Mar 2016 | Kinks | Rectifier, analog logic, sample and hold, noise | Not a fit (utility) | — | Not a fit |
| Jun 2016 | Blinds | Quad VC polarizer | Not a fit (utility) | — | Not a fit |
| Jun 2016 | Veils | Quad VCA | Not a fit (utility) | — | Not a fit |
| Sep 2016 | Ears | Contact microphone, envelope follower and gate | Not a fit (needs a physical input) | — | Not a fit |
| Mar 2018 | Marbles | Random sampler: random gates and melodies locked to scales, déjà-vu looping | Sequencer | Firmware, MIT | Not started |
| Mar 2018 | Plaits | Braids' successor: 16 cleaner models including speech, chords, modal and three drum models | Synth, and a drum engine from its drum models | Firmware, MIT | Not started |
| Mar 2018 | Stages | Six segment generators: envelopes, LFOs, step sequencers, ramps | Sequencer (its step mode); LFO role inside other packs | Firmware, MIT | Not started |
| Sep 2018 | Tides (2018) | Tides redesigned: new firmware, four related outputs | Synth; LFO role inside other packs | Firmware, MIT | Not started |
| May 2020 | Shades (2020) | Redesigned attenuverter | Not a fit (utility) | — | Not a fit |
| May 2020 | Ripples (2020) | Redesigned analog filter | Effect (filter) | Analog, modelled | Not started |
| Oct 2020 | Veils (2020) | Redesigned quad VCA | Not a fit (utility) | — | Not a fit |
| Dec 2020 | Blades | Dual multimode filter with drive | Effect (filter) | Analog, modelled | Not started |
| Feb 2021 | Beads | Clouds' successor: better grains, delay and reverb modes | Effect (needs a large audio buffer) | Firmware, MIT (published "as is", not verified on a module) | Not started |

Suggested next: **Plaits** (the strongest synth, plus a drum kit), then **Rings** (synth and effect from one port),
**Clouds** (effect), and **Grids** or **Marbles** (sequencers the OP-1 Field does not have). The heaviest
(Elements, Clouds, Beads) may not fit the unit's processor budget for six voices; each port measures its cost.

## How each port is made

1. Port the module's code to an open-field pack (fixed point, no division or library calls on the audio thread).
2. A computer test plays every model or mode and checks the sound (silence before notes, no clipping, pitch).
3. The same code is compiled to WebAssembly for a browser demo, which must match the computer test sample for sample.
4. Design the page in the browser (see [docs/design/](docs/design/)), then build the approved design into the pack.
5. Only then is it tried on a unit, by its owner.

## Credits and licences

Mutable Instruments' modules and their firmware are by Emilie Gillet. Firmware for the STM32 modules is MIT; for the
AVR modules, GPL-3.0; hardware designs are CC BY-SA 3.0 ([pichenettes/eurorack](https://github.com/pichenettes/eurorack)).
"Mutable Instruments" is a registered trademark of its owner, used here only to say where the ported code comes from.
Each port's folder has a NOTICE with the licences of the code it uses. open-field and its tools are by the open-field
contributors (MIT).
