# Design notes

How the ports in this repository look on the OP-1 Field, starting with **braids**. The aim is that every port shares one
look: the OP-1 Field's own colours, with line art in the spirit of the patterns printed on the modules' front panels.

## The rules every page follows

- **Screen:** the OP-1 Field's 480 x 224 pixels, black background, redrawn every frame by the pack (open-field's
  painting helpers: boxes, lines, 1-bit masks and the base's 5 x 7 font).
- **Colours:** only the OP-1 Field palette.

  | Use | Colour |
  | --- | --- |
  | Knob 1 / blue | `#3c6087` |
  | Knob 2 / ochre | `#8a653c` |
  | Knob 3 / grey | `#a2a4a6` |
  | Knob 4 / red | `#e52817` |
  | Line art | dark grey `#373d42` (it sits behind the values, never competes with them) |
  | Main text | white `#ffffff`; names and labels grey `#a2a4a6` |
  | Unlit display segments | `#202326` |

- **Values:** the four knob values large, in their knob's colour and in the knob's order left to right; the four shift
  values small underneath. Each value has a small black box behind it so the art never crosses a letter.
- **Art:** drawn once by a script in the pack's `tools/` folder and stored in the pack as a 1-bit picture (about 13 KB
  for the full screen), then painted in one colour. It is this project's own drawing, not a copy of any panel.

## The panel-art study

Looking at the printed patterns on the modules' faces (not their colours or knobs):

- **Braids:** fine paisley filigree: a scalloped lace edge with a ring of dots outside it, double inner outlines with
  feather hatching between them, a ring of tiny circles, flower rosettes, a vine with leaves and a spiral curl at the
  tip. A woven band (crossing diagonals between two rules) runs under the title, and an interlaced knot sits beside it.
  The module's display is a 4-character, 14-segment display.
- **Clouds:** lace mandalas. **Rings:** fuzzy halos around the controls. Several modules link related controls with
  dotted lines.

Later ports should take their art from their own module's panel in the same way.

## braids: how the page was chosen

1. Three sketches in the OP-1 Field colours ([sketches-a-b-c.html](sketches-a-b-c.html)):
   - **A, panel:** logo and woven band on top, a 4-character display, a paisley behind, values below.
   - **B, paisley:** one large paisley holds the model; values beside it, linked by dotted lines.
   - **C, woven:** woven bands frame a large display; small paisleys in the corners. **Chosen.**
2. C redrawn with more detail in the paisley ([sketch-c-detailed.html](sketch-c-detailed.html)), with an "As on the
   unit" view at the screen's own pixels and a dark grey / light grey switch for the art. Dark grey was chosen.
   **Approved and built.**
3. Built into the pack: `braids/tools/make_art.py` draws the art ([paisley-art-1bit.png](paisley-art-1bit.png), shown
   light here so the lines are visible), and `braids/braids.cpp` paints the page. This is the page exactly as the pack
   paints it, from the browser build of the pack's own code:

   ![The braids page as the pack paints it](page-on-the-unit.png)

### The braids page, part by part

| Part | Where (pixels) | What |
| --- | --- | --- |
| Paisley art and woven bands | whole screen | 3 paisleys (left, top right, small at the bottom), bands at the top and bottom, dark grey |
| Knot | 149, 24 (18 x 18) | interlaced knot in a square, grey |
| Name | 173, 27 | "braids", white, double size |
| Model name | right edge at 331, y 31 | for example "wavetable", grey |
| Display | box 140, 48 (160 x 77) | the model's code in 4 red 14-segment characters, unlit segments faintly visible |
| Top values | centred at x 60 / 180 / 300 / 420, y 134 | model (as 13/15), timbre, color, ratio, triple size, knob colours; names under them in grey |
| Shift values | same columns, y 180 | bits, rate, drift, depth, small, knob colours |
| Switched off | centred, y 194 | "switched off" in red, when the unit turns the engine off for its cost |

### Open points for review

- The paisley shows between the display and the timbre value; it could be masked there.
- Some letters on a 14-segment display (W, B) look unusual, as on the real module.
- Not yet seen on a real OP-1 Field: how the dark grey reads on the unit's screen, and how long the page takes to paint
  there (about 1 ms on a PC).

## Browser demos first

Each port gets a browser demo built from the pack's own C++ compiled to WebAssembly, so a design (and the sound) can be
reviewed in a browser before anything goes on a unit. The demo paints the page with the same drawing rules as the base,
so what you see there is what the pack paints. See [demo/braids.html](../../demo/braids.html).
