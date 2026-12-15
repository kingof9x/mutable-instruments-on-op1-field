// braids in a web browser: the pack's own source (braids.cpp) compiled to WebAssembly, with stand-ins for the base's
// helpers, so the browser demo plays the very code the pack plays and paints the very page the pack paints.
// Built by web/build_wasm.py. This file is never part of the pack.
//
// The drawing stand-ins follow open-field's base (module/build_r6b_paint.cpp, MIT): Bresenham lines with a square pen
// whose top-left stands (width - 1) / 2 above and left of the point, coverage blended per colour part with weight
// cover + (cover >> 7) and a shift by 8, and the base's 5 x 7 font. The canvas here is row-major; the unit's is not,
// which changes nothing that shows.

#define OP1F_HOST 1
#include "../braids.cpp"
#include "font5x7.h"

#define WEB_EXPORT(name) __attribute__((export_name(name)))

extern "C" const Op1fCard op1f_card_braids = {};

enum { WEB_WIDE = 480, WEB_TALL = 224, WEB_VOICES = 6 };
static unsigned short web_screen[WEB_WIDE * WEB_TALL];
static int web_values[VALUES];
alignas(32) static unsigned char web_memory[WEB_VOICES][VOICE_BYTES];
static int web_out[FRAMES];
static Op1fVoiceBlock web_block;

static int web_cut(int* x, int* y, int* w, int* h) {
  if (*w <= 0 || *h <= 0) return 0;
  if (*x < 0) { *w += *x; *x = 0; if (*w <= 0) return 0; }
  if (*y < 0) { *h += *y; *y = 0; if (*h <= 0) return 0; }
  if (*x >= WEB_WIDE || *y >= WEB_TALL) return 0;
  if (*w > WEB_WIDE - *x) *w = WEB_WIDE - *x;
  if (*h > WEB_TALL - *y) *h = WEB_TALL - *y;
  return 1;
}

static void web_box(int x, int y, int w, int h, unsigned short colour) {
  if (!web_cut(&x, &y, &w, &h)) return;
  for (int r = 0; r < h; ++r)
    for (int c = 0; c < w; ++c) web_screen[(y + r) * WEB_WIDE + x + c] = colour;
}

extern "C" void op1f_paint_box(void*, int x, int y, int w, int h, unsigned colour) { web_box(x, y, w, h, (unsigned short)colour); }

extern "C" void op1f_paint_line(void*, int x0, int y0, int x1, int y1, int width, unsigned colour) {
  if (width < 1 || width > 16) return;
  int back = (width - 1) >> 1;
  int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
  int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
  int error = dx + dy;
  for (;;) {
    web_box(x0 - back, y0 - back, width, width, (unsigned short)colour);
    if (x0 == x1 && y0 == y1) break;
    int twice = error << 1;
    if (twice >= dy) { error += dy; x0 += sx; }
    if (twice <= dx) { error += dx; y0 += sy; }
  }
}

extern "C" void op1f_paint_mask(void*, int x, int y, int w, int h, const unsigned char* cover, int stride, unsigned colour) {
  if (w <= 0 || h <= 0 || w > 480 || h > 480 || cover == 0) return;
  int left = x < 0 ? -x : 0, top = y < 0 ? -y : 0;
  int cx = x + left, cy = y + top, cw = w - left, ch = h - top;
  if (!web_cut(&cx, &cy, &cw, &ch)) return;
  int red = (int)((colour >> 11) & 0x1fu), green = (int)((colour >> 5) & 0x3fu), blue = (int)(colour & 0x1fu);
  for (int r = 0; r < ch; ++r) {
    for (int c = 0; c < cw; ++c) {
      int weight = cover[(top + r) * stride + left + c];
      if (weight == 0) continue;
      weight += weight >> 7;
      unsigned short* at = &web_screen[(cy + r) * WEB_WIDE + cx + c];
      int p = *at, pr = p >> 11, pg = (p >> 5) & 0x3f, pb = p & 0x1f;
      pr += ((red - pr) * weight) >> 8;
      pg += ((green - pg) * weight) >> 8;
      pb += ((blue - pb) * weight) >> 8;
      *at = (unsigned short)((pr << 11) | (pg << 5) | pb);
    }
  }
}

extern "C" int op1f_paint_text(void*, int x, int y, const char* text, unsigned colour, int scale) {
  if (text == 0 || scale < 1 || scale > 8) return 0;
  int n = 0;
  while (n < 128 && text[n]) ++n;
  for (int i = 0; i < n; ++i) {
    unsigned c = (unsigned char)text[i];
    if (c < 0x20u || c > 0x7eu) c = '?';
    const unsigned char* rows = WEB_FONT[c - 0x20u];
    int gx = x + i * 6 * scale;
    for (int r = 0; r < 7; ++r)
      for (int b = 0; b < 5; ++b)
        if (rows[r] & (0x10u >> b)) web_box(gx + b * scale, y + r * scale, scale, scale, (unsigned short)colour);
  }
  return n ? (n * 6 - 1) * scale : 0;
}

extern "C" int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
extern "C" int op1f_param_heard(const Op1fCard*, unsigned, unsigned, unsigned index, int* out) {
  if (index >= (unsigned)VALUES) return -5;
  *out = web_values[index];
  return 0;
}
extern "C" void op1f_log(int, const char*, int, const char*, ...) {}
extern "C" int op1f_extra_engine_twice(const Op1fCard*, const char*) { return 1; }

// ---------------------------------------------------------------- what the page's script calls

extern "C" WEB_EXPORT("values") int* web_values_at() { return web_values; }
extern "C" WEB_EXPORT("out") int* web_out_at() { return web_out; }
extern "C" WEB_EXPORT("screen") unsigned short* web_screen_at() { return web_screen; }

extern "C" WEB_EXPORT("reset") void web_reset(unsigned voice) {
  if (voice < (unsigned)WEB_VOICES) braids_reset(0, voice, web_memory[voice]);
}

// One block of 128 frames at 88,200 Hz into out: `step` the phase step a frame (2^32 a cycle), `events` the base's
// OP1F_VOICE_ bits. The firmware's envelope, glide and velocity are the page script's to apply, as the unit applies them.
extern "C" WEB_EXPORT("render") void web_render(unsigned voice, unsigned step, unsigned events) {
  if (voice >= (unsigned)WEB_VOICES) return;
  web_block.bytes = 52;
  web_block.slot = 0;
  web_block.voice = voice;
  web_block.frames = FRAMES;
  web_block.rate = 88200;
  web_block.out = web_out;
  web_block.values = web_values;
  web_block.step = step;
  web_block.velocity = 0x7f000000;
  web_block.events = events;
  web_block.state = web_memory[voice];
  braids_render(&web_block);
}

// The page as the unit paints it: the blank page (black), then the pack's frame function.
extern "C" WEB_EXPORT("paint") void web_paint(unsigned how) {
  for (int i = 0; i < WEB_WIDE * WEB_TALL; ++i) web_screen[i] = 0;
  braids_shown(0, how);
  Op1fFrame frame;
  unsigned char* f = (unsigned char*)&frame;
  for (unsigned i = 0; i < sizeof(frame); ++i) f[i] = 0;
  frame.bytes = 40;
  frame.page = &op1f_card_braids;
  frame.canvas = web_screen;
  braids_frame(&frame);
}

extern "C" WEB_EXPORT("events") unsigned web_events(unsigned which) {
  return which == 0 ? (unsigned)OP1F_VOICE_BEGINS : which == 1 ? (unsigned)OP1F_VOICE_ENDS : (unsigned)OP1F_VOICE_FRESH;
}
