// Host test for braids: compiles the engine's own source for the PC (OP1F_HOST) and plays every shipped model.
// This is a computer test only. It says nothing about how the engine runs on an OP-1 Field.
//
// Checks, for each of the 15 models, at five notes (MIDI 36, 48, 60, 72, 84) and in four settings (the defaults,
// timbre and color swept to their ends, FM depth up, Bits and Rate down):
//   - silence until a note begins (the base's rule: render nothing before OP1F_VOICE_BEGINS);
//   - not silent once the note sounds (peak above -40 dBFS within the first 0.3 s);
//   - no clipping: every frame stays under 0.98 of full scale (the engine scales so a full Braids sample peaks
//     6.8 dB under full scale);
//   - all 128 frames written every block.
// It also checks the pitch: Two-Op FM at timbre 0 is a plain sine, whose zero crossings must match the note within
// 5 cents, and the page's text (the model's name and the values) through stub paint helpers.
//
// Build and run (any C++11 compiler; the include path is an open-field checkout's module/ folder):
//   c++ -std=c++11 -O2 -I <open-field>/module -o host_test braids/tests/host_test.cpp && ./host_test
// Options: --wav <folder> writes one 88,200 Hz WAV per model (note 48, 2 s) for listening;
//          --time prints a rough host timing per model (not a device measurement).

#define OP1F_HOST 1
#include "../braids.cpp"
#include "reference.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <string>
#include <vector>

// ---------------------------------------------------------------- stubs of the base, for the host

extern "C" const Op1fCard op1f_card_braids = {};
static int g_values[VALUES];
static std::vector<std::string> g_texts;
static long g_masked = 0, g_lines = 0;
extern "C" void op1f_paint_box(void*, int, int, int, int, unsigned) {}
extern "C" void op1f_paint_line(void*, int, int, int, int, int, unsigned) { ++g_lines; }
extern "C" void op1f_paint_mask(void*, int, int, int w, int h, const unsigned char* cover, int stride, unsigned) {
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) if (cover[y * stride + x]) ++g_masked;
}
extern "C" int op1f_paint_text(void*, int, int, const char* text, unsigned, int) {
  g_texts.push_back(text);
  return 0;
}
extern "C" int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
extern "C" int op1f_param_heard(const Op1fCard*, unsigned, unsigned, unsigned index, int* out) {
  if (index >= (unsigned)VALUES) return -5;
  *out = g_values[index];
  return 0;
}
extern "C" void op1f_log(int, const char*, int, const char*, ...) {}
extern "C" int op1f_extra_engine_twice(const Op1fCard*, const char*) { return 1; }

// ---------------------------------------------------------------- driving the engine

static const double FULL = 2147483648.0;

struct Voice88 {
  alignas(32) unsigned char memory[VOICE_BYTES];
  int out[FRAMES];
  int values[VALUES];
  Op1fVoiceBlock block;
  void start(unsigned voice) {
    braids_reset(0, voice, memory);
    std::memset(&block, 0, sizeof(block));
    block.bytes = 52;
    block.voice = voice;
    block.frames = FRAMES;
    block.rate = 88200;
    block.out = out;
    block.values = values;
    block.state = memory;
    block.velocity = 0x7f000000;
  }
  void render(unsigned events) {
    for (int k = 0; k < FRAMES; ++k) out[k] = 0x5a5a5a5a;   // a mark: every frame must be written
    block.events = events;
    braids_render(&block);
  }
};

static unsigned step_of(double note) {
  double hz = 440.0 * std::pow(2.0, (note - 69.0) / 12.0);
  return (unsigned)(hz * 4294967296.0 / 88200.0 + 0.5);
}

static int failures = 0;
static void fail(const char* what, int model, int note, const char* setting, double value) {
  ++failures;
  std::printf("FAIL %-16s model %2d (%s) note %d [%s]: %g\n", what, model, MODEL_NAMES[model].code, note, setting, value);
}

struct Setting { const char* name; int timbre, color, ratio, bits, rate, depth; };
static const Setting SETTINGS[] = {
  {"defaults", 500, 500, 16, 16, 64, 0},
  {"timbre/color 0", 0, 0, 16, 16, 64, 0},
  {"timbre/color max", 1000, 1000, 16, 16, 64, 0},
  {"fm depth 700 ratio 2", 500, 500, 48, 16, 64, 700},
  {"bits 6 rate 20", 500, 500, 16, 6, 20, 0},
};

static void write_wav(const char* path, const std::vector<int>& frames) {
  FILE* f = std::fopen(path, "wb");
  if (!f) { std::printf("cannot write %s\n", path); return; }
  unsigned data = (unsigned)frames.size() * 2, rate = 88200, byte_rate = rate * 2;
  auto u32w = [&](unsigned v) { std::fwrite(&v, 4, 1, f); };
  auto u16w = [&](unsigned short v) { std::fwrite(&v, 2, 1, f); };
  std::fwrite("RIFF", 1, 4, f); u32w(36 + data); std::fwrite("WAVEfmt ", 1, 8, f);
  u32w(16); u16w(1); u16w(1); u32w(rate); u32w(byte_rate); u16w(2); u16w(16);
  std::fwrite("data", 1, 4, f); u32w(data);
  for (int s : frames) { short v = (short)(s >> 16); u16w((unsigned short)v); }
  std::fclose(f);
}

int main(int argc, char** argv) {
  const char* wav_dir = 0;
  bool timing = false;
  for (int i = 1; i < argc; ++i) {
    if (!std::strcmp(argv[i], "--wav") && i + 1 < argc) wav_dir = argv[++i];
    else if (!std::strcmp(argv[i], "--time")) timing = true;
  }
  static Voice88 v;
  const int notes[] = {36, 48, 60, 72, 84};
  int cases = 0;
  std::printf("braids host test: %d models x %d notes x %d settings\n", (int)MODELS, 5, (int)(sizeof(SETTINGS) / sizeof(SETTINGS[0])));
  for (int model = 0; model < (int)MODELS; ++model) {
    double model_peak = 0;
    for (const Setting& s : SETTINGS) {
      for (int note : notes) {
        ++cases;
        int set[VALUES] = {model, s.timbre, s.color, s.ratio, s.bits, s.rate, 0, s.depth};
        std::memcpy(v.values, set, sizeof(set));
        v.start(2);
        v.block.step = step_of(note);
        // before any note: silence, and every frame written
        v.render(OP1F_VOICE_FRESH);
        for (int k = 0; k < FRAMES; ++k) if (v.out[k] != 0) { fail("not silent first", model, note, s.name, v.out[k]); break; }
        double peak = 0;
        int blocks = 300;                                  // 0.44 s; the key let go at block 200
        for (int b = 0; b < blocks; ++b) {
          unsigned events = b == 0 ? (unsigned)OP1F_VOICE_BEGINS : b == 200 ? (unsigned)OP1F_VOICE_ENDS : 0u;
          v.render(events);
          for (int k = 0; k < FRAMES; ++k) {
            if (v.out[k] == 0x5a5a5a5a) { fail("frame not written", model, note, s.name, k); break; }
            double x = std::fabs((double)v.out[k]);
            if (x > peak) peak = x;
          }
        }
        double peak_fs = peak / FULL;
        if (peak_fs > model_peak) model_peak = peak_fs;
        if (peak_fs < 0.01) fail("silent", model, note, s.name, peak_fs);
        if (peak_fs >= 0.98) fail("clips", model, note, s.name, peak_fs);
      }
    }
    std::printf("  model %2d %-4s %-15s peak %.3f of full scale (%.1f dBFS)\n", model, MODEL_NAMES[model].code,
                MODEL_NAMES[model].label, model_peak, 20 * std::log10(model_peak > 0 ? model_peak : 1e-9));
  }

  // Pitch: Two-Op FM at timbre 0 is a sine at the note. The rising zero crossings over 1 s after 0.1 s, each placed
  // between two frames by linear interpolation: frequency = (crossings - 1) / (last - first).
  for (int note : {45, 57, 69, 81}) {
    int set[VALUES] = {9, 0, 500, 16, 16, 64, 0, 0};
    std::memcpy(v.values, set, sizeof(set));
    v.start(0);
    v.block.step = step_of(note);
    v.render(OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS);
    int crossings = 0, previous = 0;
    long frame = 0;
    double first = -1, last = -1;
    for (int b = 0; b < 69 + 689; ++b) {                 // 0.1 s, then 1.0 s (689 blocks of 128 = 88,192 frames)
      v.render(0);
      for (int k = 0; k < FRAMES; ++k, ++frame) {
        if (b >= 69 && previous < 0 && v.out[k] >= 0) {
          double at = (double)frame - 1 + (double)-previous / ((double)v.out[k] - (double)previous);
          if (first < 0) first = at;
          last = at;
          ++crossings;
        }
        previous = v.out[k];
      }
    }
    double hz = (crossings - 1) * 88200.0 / (last - first);
    double want = 440.0 * std::pow(2.0, (note - 69) / 12.0);
    double cents = 1200.0 * std::log2(hz / want);
    std::printf("  pitch note %d: %.3f Hz, wanted %.3f Hz (%+.2f cents)\n", note, hz, want, cents);
    if (std::fabs(cents) > 5.0) { ++failures; std::printf("FAIL pitch note %d off by %.2f cents\n", note, cents); }
  }

  // The port's division-free quotient against exact division, over every divisor the analog oscillators can hand it
  // (an increment's top half, 1 to 32,767 at 44,100 Hz) and spread numerators below (divisor + 1) << 16.
  {
    unsigned worst = 0, seed = 12345;
    for (unsigned d = 1; d < 32768; ++d) {
      braids::Divider div;
      div.d = 0; div.bits = 0; div.reciprocal = 0;
      div.Prepare(d);
      for (int k = 0; k < 64; ++k) {
        seed = seed * 1664525u + 1013904223u;
        unsigned x = (unsigned)(((unsigned long long)seed * (((unsigned long long)d + 1) << 16)) >> 32);
        unsigned want = x / d, got = div.Quotient(x);
        if (want > 65535u) want = 65535u;
        if (got > 65535u) got = 65535u;
        unsigned error = want > got ? want - got : got - want;
        if (error > worst) worst = error;
      }
    }
    std::printf("  divider: worst error %u of 65,536 over 2,097,088 quotients\n", worst);
    if (worst > 8) { ++failures; std::printf("FAIL divider error %u\n", worst); }
  }

  // The page: paint with the stub helpers and read back the texts.
  {
    int set[VALUES] = {12, 423, 0, 40, 8, 32, 1000, 250};
    std::memcpy(g_values, set, sizeof(set));
    braids_shown(0, OP1F_SHOWN_UP);
    Op1fFrame frame;
    std::memset(&frame, 0, sizeof(frame));
    frame.bytes = 40;
    frame.page = &op1f_card_braids;
    int canvas = 0;
    frame.canvas = &canvas;
    g_texts.clear();
    braids_frame(&frame);
    const char* want[] = {"braids", "wavetable", "13/15", "42.3", "0.0", "1.75", "bits 8", "rate 11.0", "drift 100.0", "depth 25.0"};
    for (const char* w : want) {
      bool found = false;
      for (const std::string& t : g_texts) if (t == w) found = true;
      if (!found) { ++failures; std::printf("FAIL page text '%s' not painted\n", w); }
    }
    long art_lit = 0;
    for (int i = 0; i < ART_TALL * ART_ROW_BYTES; ++i) for (int b = 0; b < 8; ++b) art_lit += (kArt[i] >> b) & 1;
    long knot_lit = 0;
    for (int i = 0; i < KNOT_SIZE * KNOT_ROW_BYTES; ++i) for (int b = 0; b < 8; ++b) knot_lit += (kKnot[i] >> b) & 1;
    if (g_masked != art_lit + knot_lit) { ++failures; std::printf("FAIL page art: %ld pixels painted, %ld wanted\n", g_masked, art_lit + knot_lit); }
    if (g_lines != 4 * 14) { ++failures; std::printf("FAIL page display: %ld segments drawn, 56 wanted\n", g_lines); }
    std::printf("  page art: %ld pixels, display %ld segments\n", g_masked, g_lines);
    std::printf("  page painted %d texts:", (int)g_texts.size());
    for (const std::string& t : g_texts) std::printf(" [%s]", t.c_str());
    std::printf("\n");
  }

  if (wav_dir) {
    for (int model = 0; model < (int)MODELS; ++model) {
      int set[VALUES] = {model, 500, 500, 16, 16, 64, 0, 0};
      std::memcpy(v.values, set, sizeof(set));
      v.start(1);
      v.block.step = step_of(48);
      v.render(OP1F_VOICE_FRESH);
      std::vector<int> frames;
      for (int b = 0; b < 1378; ++b) {                    // 2 s
        v.render(b == 0 ? (unsigned)OP1F_VOICE_BEGINS : (b % 345 == 0 ? (unsigned)OP1F_VOICE_BEGINS : 0u));
        frames.insert(frames.end(), v.out, v.out + FRAMES);
      }
      char path[512];
      std::snprintf(path, sizeof(path), "%s/%02d_%s.wav", wav_dir, model, MODEL_NAMES[model].code);
      write_wav(path, frames);
    }
    std::printf("  wrote %d WAV files into %s\n", (int)MODELS, wav_dir);
  }

  if (timing) {
    // The reference: reference_sine, 1,042 Blackfin instructions as the pinned compiler writes it (-O2 -mcpu=bf707:
    // 16 a sample in a hardware loop, 18 around it). Each model's host time is scaled by the reference's into
    // "reference instructions": a rough figure, since the host and the Blackfin do not find the same things hard.
    const double REFERENCE_INSTRUCTIONS = 1042.0;
    static short ref_out[64];
    unsigned ref_phase = 0;
    double ref_ns = 1e30;
    for (int round = 0; round < 5; ++round) {
      auto r0 = std::chrono::steady_clock::now();
      for (int b = 0; b < 200000; ++b) reference_sine(ref_out, &ref_phase, 12345678u + (unsigned)b);
      auto r1 = std::chrono::steady_clock::now();
      double ns = std::chrono::duration<double, std::nano>(r1 - r0).count() / 200000;
      if (ns < ref_ns) ref_ns = ns;
    }
    std::printf("  host timing: reference %.0f ns for %.0f Blackfin instructions (a computer, not the unit)\n", ref_ns, REFERENCE_INSTRUCTIONS);
    std::printf("  model, FM depth, ns per 128-frame block, and that in reference instructions (heaviest settings, note 84):\n");
    for (int model = 0; model < (int)MODELS; ++model) {
      for (int depth : {0, 1000}) {
        int set[VALUES] = {model, 1000, 1000, 176, 16, 64, 1000, depth};
        std::memcpy(v.values, set, sizeof(set));
        v.start(3);
        v.block.step = step_of(84);
        v.render(OP1F_VOICE_FRESH | OP1F_VOICE_BEGINS);
        const int n = 20000;
        double ns = 1e30;
        for (int round = 0; round < 3; ++round) {
          auto t0 = std::chrono::steady_clock::now();
          for (int b = 0; b < n; ++b) v.render(b % 2000 == 0 ? (unsigned)OP1F_VOICE_BEGINS : 0u);
          auto t1 = std::chrono::steady_clock::now();
          double one = std::chrono::duration<double, std::nano>(t1 - t0).count() / n;
          if (one < ns) ns = one;
        }
        std::printf("    model %2d %-4s fm depth %4d: %6.0f ns  ~%6.0f\n", model, MODEL_NAMES[model].code, depth, ns,
                    ns / ref_ns * REFERENCE_INSTRUCTIONS);
      }
    }
  }

  std::printf("%d cases, %d failure(s): %s\n", cases, failures, failures ? "FAILED" : "passed");
  return failures ? 1 : 0;
}
