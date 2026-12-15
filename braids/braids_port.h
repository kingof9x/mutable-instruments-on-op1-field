// Copyright 2012 Emilie Gillet.
//
// Author: Emilie Gillet (emilie.o.gillet@gmail.com)
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
//
// See http://creativecommons.org/licenses/MIT/ for more information.
//
// -----------------------------------------------------------------------------
//
// A subset of Braids' macro-oscillator (braids/analog_oscillator.cc,
// braids/digital_oscillator.cc, braids/macro_oscillator.cc, braids/svf.h,
// braids/excitation.h, stmlib/utils/dsp.h, stmlib/utils/random.h), as vendored
// by the OP-XY Macro Osc machine (open-xy-core-machines, MIT, Open-XY
// contributors) with its tables regenerated at 44,100 Hz, adapted for an
// OP-1 Field open-field engine:
//
// - Only the shipped models: Classic Saw, Wave Morph, Saw Square, Sine Tri Fold,
//   Comb Buzz, Square + Sub, Saw Sync, Triple Saw, VOSIM, Two-Op FM, Feedback
//   FM, Plucked, Wavetable, Kick and Snare.
// - Freestanding: no standard library, no constructors, no floats, no 64-bit
//   products and no division by a variable. Every `/ size` of the parameter
//   interpolation becomes a shift (render sizes are 8 or 32 samples); the
//   analog oscillators' BLEP timing quotients `x / (increment >> 16)` use a
//   reciprocal worked out by shifts and subtractions whenever the increment's
//   top half changes (accurate to about 16 bits, where upstream was exact).
// - The function-pointer dispatch tables become switches, and the scratch
//   buffers and the random generator live in the voice's own memory.
// The arithmetic of each renderer is otherwise upstream's.

#pragma once

namespace braids {

typedef unsigned int uint32_t;
typedef int int32_t;
typedef unsigned short uint16_t;
typedef short int16_t;
typedef unsigned char uint8_t;

}  // namespace braids

#include "braids_tables.h"

namespace braids {

#define BRAIDS_CLIP(x) if (x < -32767) x = -32767; if (x > 32767) x = 32767;

// ---------------------------------------------------------------- stmlib/utils/dsp.h

static inline __attribute__((always_inline)) int16_t Interpolate824(const int16_t* table, uint32_t phase) {
  int32_t a = table[phase >> 24];
  int32_t b = table[(phase >> 24) + 1];
  return a + ((b - a) * static_cast<int32_t>((phase >> 8) & 0xffff) >> 16);
}

static inline __attribute__((always_inline)) uint16_t Interpolate824(const uint16_t* table, uint32_t phase) {
  uint32_t a = table[phase >> 24];
  uint32_t b = table[(phase >> 24) + 1];
  return a + ((b - a) * static_cast<uint32_t>((phase >> 8) & 0xffff) >> 16);
}

static inline __attribute__((always_inline)) int16_t Interpolate824(const uint8_t* table, uint32_t phase) {
  int32_t a = table[phase >> 24];
  int32_t b = table[(phase >> 24) + 1];
  return (a << 8) + ((b - a) * static_cast<int32_t>(phase & 0xffffff) >> 16) - 32768;
}

static inline __attribute__((always_inline)) int16_t Interpolate88(const int16_t* table, uint16_t index) {
  int32_t a = table[index >> 8];
  int32_t b = table[(index >> 8) + 1];
  return a + ((b - a) * static_cast<int32_t>(index & 0xff) >> 8);
}

static inline __attribute__((always_inline)) int16_t Interpolate1022(const int16_t* table, uint32_t phase) {
  int32_t a = table[phase >> 22];
  int32_t b = table[(phase >> 22) + 1];
  return a + ((b - a) * static_cast<int32_t>((phase >> 6) & 0xffff) >> 16);
}

static inline __attribute__((always_inline)) int16_t Crossfade(const int16_t* table_a, const int16_t* table_b, uint32_t phase, uint16_t balance) {
  int32_t a = Interpolate824(table_a, phase);
  int32_t b = Interpolate824(table_b, phase);
  return a + ((b - a) * static_cast<int32_t>(balance) >> 16);
}

static inline __attribute__((always_inline)) int16_t Crossfade(const uint8_t* table_a, const uint8_t* table_b, uint32_t phase, uint16_t balance) {
  int32_t a = Interpolate824(table_a, phase);
  int32_t b = Interpolate824(table_b, phase);
  return a + ((b - a) * static_cast<int32_t>(balance) >> 16);
}

static inline __attribute__((always_inline)) int16_t Mix(int16_t a, int16_t b, uint16_t balance) {
  return (a * (65535 - balance) + b * balance) >> 16;
}

// ---------------------------------------------------------------- stmlib/utils/random.h, held in the voice

struct Random {
  uint32_t state;
  inline uint32_t GetWord() {
    state = state * 1664525u + 1013904223u;
    return state;
  }
  inline int16_t GetSample() { return static_cast<int16_t>(GetWord() >> 16); }
};

// ---------------------------------------------------------------- the pitch table

static const uint16_t kPitchTableStart = 128 * 128;
static const uint16_t kOctave = 12 * 128;

static inline uint32_t ComputePhaseIncrement(int32_t midi_pitch) {
  if (midi_pitch >= kPitchTableStart) midi_pitch = kPitchTableStart - 1;
  if (midi_pitch < 0) midi_pitch = 0;                     // port: keeps the octave loop at 11 turns at most
  int32_t ref_pitch = midi_pitch - kPitchTableStart;
  uint32_t num_shifts = 0;
  while (ref_pitch < 0) {
    ref_pitch += kOctave;
    ++num_shifts;
  }
  uint32_t a = lut_oscillator_increments[ref_pitch >> 4];
  uint32_t b = lut_oscillator_increments[(ref_pitch >> 4) + 1];
  uint32_t phase_increment = a + (static_cast<int32_t>(b - a) * (ref_pitch & 0xf) >> 4);
  return phase_increment >> num_shifts;
}

// ---------------------------------------------------------------- port: x / d without a division

// Answers about x / d for the analog oscillators' BLEP timing, where x < (d + 1) << 16. d is normalised to 16 bits
// and its reciprocal found by shifts and subtractions once, when d changes; the quotient is then a 16 x 16 product.
struct Divider {
  uint32_t d, bits, reciprocal;
  inline void Prepare(uint32_t divisor) {
    if (divisor == d && bits) return;
    d = divisor;
    if (divisor == 0) { bits = 1; reciprocal = 0; return; }
    uint32_t b = 0;
    while ((divisor >> b) != 0) ++b;                      // 1 to 16
    uint32_t normal = divisor << (16 - b);                // 32,768 to 65,535
    // 2^31 / normal, bit by bit. The quotient is under 2^17, so the first 15 steps give nothing: start from the
    // remainder they leave, 2^14, and take the last 17 bits.
    uint32_t q = 0, r = 1u << 14;
    for (int bit = 16; bit >= 0; --bit) {
      r <<= 1;
      if (r >= normal) { r -= normal; q |= 1u << bit; }
    }
    bits = b;
    reciprocal = q;                                       // 32,768 to 65,536
  }
  inline uint32_t Quotient(uint32_t x) const {
    if (reciprocal == 0) return 65535u;                   // upstream divided by zero here: the BLEP clamps to 65,535 anyway
    uint32_t top = x >> bits;
    if (top > 65535u) top = 65535u;
    return (top * reciprocal) >> 15;
  }
};

// ---------------------------------------------------------------- braids/analog_oscillator.cc

enum AnalogOscillatorShape {
  OSC_SHAPE_SAW,
  OSC_SHAPE_VARIABLE_SAW,
  OSC_SHAPE_CSAW,
  OSC_SHAPE_SQUARE,
  OSC_SHAPE_TRIANGLE,
  OSC_SHAPE_SINE,
  OSC_SHAPE_TRIANGLE_FOLD,
  OSC_SHAPE_SINE_FOLD,
  OSC_SHAPE_BUZZ,
  OSC_SHAPE_NONE = 255
};

static const uint32_t kNumZones = 15;
static const uint16_t kHighestNote = 128 * 128;

struct AnalogOscillator {
  uint32_t phase_;
  uint32_t phase_increment_;
  uint32_t previous_phase_increment_;
  uint32_t high_;
  int16_t parameter_;
  int16_t previous_parameter_;
  int16_t aux_parameter_;
  int16_t discontinuity_depth_;
  int16_t pitch_;
  int16_t spare_;
  int32_t next_sample_;
  uint32_t shape_;
  uint32_t previous_shape_;
  Divider divider_;

  inline void Init() {
    phase_ = 0;
    phase_increment_ = 1;
    high_ = 0;
    parameter_ = previous_parameter_ = 0;
    aux_parameter_ = 0;
    discontinuity_depth_ = -16383;
    pitch_ = 60 << 7;
    next_sample_ = 0;
  }
  inline void set_shape(AnalogOscillatorShape shape) { shape_ = shape; }
  inline void set_pitch(int16_t pitch) { pitch_ = pitch; }
  inline void set_parameter(int16_t parameter) { parameter_ = parameter; }
  inline void set_aux_parameter(int16_t parameter) { aux_parameter_ = parameter; }

  static inline int32_t ThisBlepSample(uint32_t t) {
    if (t > 65535) t = 65535;
    return t * t >> 18;
  }
  static inline int32_t NextBlepSample(uint32_t t) {
    if (t > 65535) t = 65535;
    t = 65535 - t;
    return -static_cast<int32_t>(t * t >> 18);
  }

  // BEGIN_INTERPOLATE_PHASE_INCREMENT with `/ size` as `>> shift`.
  inline uint32_t PhaseIncrementStep(uint32_t shift) const {
    return previous_phase_increment_ < phase_increment_
        ? (phase_increment_ - previous_phase_increment_) >> shift
        : ~((previous_phase_increment_ - phase_increment_) >> shift);
  }
  inline void PrepareDivider() {
    uint32_t larger = phase_increment_ > previous_phase_increment_ ? phase_increment_ : previous_phase_increment_;
    divider_.Prepare(larger >> 16);
  }

  void Render(const uint8_t* sync_in, int16_t* buffer, uint8_t* sync_out, uint32_t size, uint32_t shift) {
    if (shape_ != previous_shape_) {
      Init();
      previous_shape_ = shape_;
    }
    phase_increment_ = ComputePhaseIncrement(pitch_);
    if (pitch_ > (int32_t)kHighestNote) pitch_ = kHighestNote;
    else if (pitch_ < 0) pitch_ = 0;
    switch (shape_) {
      case OSC_SHAPE_SAW: RenderSaw(sync_in, buffer, sync_out, size, shift); break;
      case OSC_SHAPE_VARIABLE_SAW: RenderVariableSaw(sync_in, buffer, size, shift); break;
      case OSC_SHAPE_CSAW: RenderCSaw(buffer, size, shift); break;
      case OSC_SHAPE_SQUARE: RenderSquare(sync_in, buffer, sync_out, size, shift); break;
      case OSC_SHAPE_TRIANGLE: RenderTriangle(buffer, size, shift); break;
      case OSC_SHAPE_SINE: RenderSine(buffer, size, shift); break;
      case OSC_SHAPE_TRIANGLE_FOLD: RenderTriangleFold(buffer, size, shift); break;
      case OSC_SHAPE_SINE_FOLD: RenderSineFold(buffer, size, shift); break;
      default: RenderBuzz(buffer, size); break;
    }
  }

  // No sync input reaches CSaw in the shipped models: upstream's sync branch is left out.
  void RenderCSaw(int16_t* buffer, uint32_t size, uint32_t shift) {
    uint32_t phase_increment = previous_phase_increment_;
    uint32_t phase_increment_increment = PhaseIncrementStep(shift);
    PrepareDivider();
    int32_t next_sample = next_sample_;
    while (size--) {
      bool self_reset = false;
      phase_increment += phase_increment_increment;
      uint32_t pw = static_cast<uint32_t>(parameter_) * 49152;
      if (pw < 8 * phase_increment) pw = 8 * phase_increment;
      int32_t this_sample = next_sample;
      next_sample = 0;
      phase_ += phase_increment;
      if (phase_ < phase_increment) self_reset = true;
      while (true) {
        if (!high_) {
          if (phase_ < pw) break;
          uint32_t t = divider_.Quotient(phase_ - pw);
          int16_t before = discontinuity_depth_;
          int16_t after = phase_ >> 18;
          int16_t discontinuity = after - before;
          this_sample += discontinuity * ThisBlepSample(t) >> 15;
          next_sample += discontinuity * NextBlepSample(t) >> 15;
          high_ = 1;
        }
        if (high_) {
          if (!self_reset) break;
          self_reset = false;
          discontinuity_depth_ = -2048 + (aux_parameter_ >> 2);
          uint32_t t = divider_.Quotient(phase_);
          int16_t before = 16383;
          int16_t after = discontinuity_depth_;
          int16_t discontinuity = after - before;
          this_sample += discontinuity * ThisBlepSample(t) >> 15;
          next_sample += discontinuity * NextBlepSample(t) >> 15;
          high_ = 0;
        }
      }
      next_sample += phase_ < pw ? discontinuity_depth_ : static_cast<int32_t>(phase_ >> 18);
      *buffer++ = (this_sample - 8192) << 1;
    }
    next_sample_ = next_sample;
    previous_phase_increment_ = phase_increment;
  }

  void RenderSquare(const uint8_t* sync_in, int16_t* buffer, uint8_t* sync_out, uint32_t size, uint32_t shift) {
    uint32_t phase_increment = previous_phase_increment_;
    uint32_t phase_increment_increment = PhaseIncrementStep(shift);
    PrepareDivider();
    if (parameter_ > 32000) parameter_ = 32000;
    int32_t next_sample = next_sample_;
    while (size--) {
      bool sync_reset = false;
      bool self_reset = false;
      bool transition_during_reset = false;
      uint32_t reset_time = 0;
      phase_increment += phase_increment_increment;
      uint32_t pw = static_cast<uint32_t>(32768 - parameter_) << 16;
      int32_t this_sample = next_sample;
      next_sample = 0;
      if (*sync_in) {
        reset_time = static_cast<uint32_t>(*sync_in - 1) << 9;
        uint32_t phase_at_reset = phase_ + (65535 - reset_time) * (phase_increment >> 16);
        sync_reset = true;
        if (phase_at_reset < phase_ || (!high_ && phase_at_reset >= pw)) transition_during_reset = true;
        if (phase_at_reset >= pw) {
          this_sample -= ThisBlepSample(reset_time);
          next_sample -= NextBlepSample(reset_time);
        }
      }
      sync_in++;
      phase_ += phase_increment;
      if (phase_ < phase_increment) self_reset = true;
      if (sync_out) {
        *sync_out++ = phase_ < phase_increment ? static_cast<uint8_t>((divider_.Quotient(phase_) >> 9) + 1) : 0;
      }
      while (transition_during_reset || !sync_reset) {
        if (!high_) {
          if (phase_ < pw) break;
          uint32_t t = divider_.Quotient(phase_ - pw);
          this_sample += ThisBlepSample(t);
          next_sample += NextBlepSample(t);
          high_ = 1;
        }
        if (high_) {
          if (!self_reset) break;
          self_reset = false;
          uint32_t t = divider_.Quotient(phase_);
          this_sample -= ThisBlepSample(t);
          next_sample -= NextBlepSample(t);
          high_ = 0;
        }
      }
      if (sync_reset) {
        phase_ = reset_time * (phase_increment >> 16);
        high_ = 0;
      }
      next_sample += phase_ < pw ? 0 : 32767;
      *buffer++ = (this_sample - 16384) << 1;
    }
    next_sample_ = next_sample;
    previous_phase_increment_ = phase_increment;
  }

  void RenderSaw(const uint8_t* sync_in, int16_t* buffer, uint8_t* sync_out, uint32_t size, uint32_t shift) {
    uint32_t phase_increment = previous_phase_increment_;
    uint32_t phase_increment_increment = PhaseIncrementStep(shift);
    PrepareDivider();
    int32_t next_sample = next_sample_;
    while (size--) {
      bool sync_reset = false;
      bool self_reset = false;
      bool transition_during_reset = false;
      uint32_t reset_time = 0;
      phase_increment += phase_increment_increment;
      int32_t this_sample = next_sample;
      next_sample = 0;
      if (*sync_in) {
        reset_time = static_cast<uint32_t>(*sync_in - 1) << 9;
        uint32_t phase_at_reset = phase_ + (65535 - reset_time) * (phase_increment >> 16);
        sync_reset = true;
        if (phase_at_reset < phase_) transition_during_reset = true;
        int32_t discontinuity = phase_at_reset >> 17;
        this_sample -= discontinuity * ThisBlepSample(reset_time) >> 15;
        next_sample -= discontinuity * NextBlepSample(reset_time) >> 15;
      }
      sync_in++;
      phase_ += phase_increment;
      if (phase_ < phase_increment) self_reset = true;
      if (sync_out) {
        *sync_out++ = phase_ < phase_increment ? static_cast<uint8_t>((divider_.Quotient(phase_) >> 9) + 1) : 0;
      }
      if ((transition_during_reset || !sync_reset) && self_reset) {
        uint32_t t = divider_.Quotient(phase_);
        this_sample -= ThisBlepSample(t);
        next_sample -= NextBlepSample(t);
      }
      if (sync_reset) {
        phase_ = reset_time * (phase_increment >> 16);
        high_ = 0;
      }
      next_sample += phase_ >> 17;
      *buffer++ = (this_sample - 16384) << 1;
    }
    next_sample_ = next_sample;
    previous_phase_increment_ = phase_increment;
  }

  // No sync input reaches the variable saw in the shipped models: upstream's sync branch is left out.
  void RenderVariableSaw(const uint8_t* sync_in, int16_t* buffer, uint32_t size, uint32_t shift) {
    (void)sync_in;
    uint32_t phase_increment = previous_phase_increment_;
    uint32_t phase_increment_increment = PhaseIncrementStep(shift);
    PrepareDivider();
    int32_t next_sample = next_sample_;
    if (parameter_ < 1024) parameter_ = 1024;
    while (size--) {
      bool self_reset = false;
      phase_increment += phase_increment_increment;
      uint32_t pw = static_cast<uint32_t>(parameter_) << 16;
      int32_t this_sample = next_sample;
      next_sample = 0;
      phase_ += phase_increment;
      if (phase_ < phase_increment) self_reset = true;
      while (true) {
        if (!high_) {
          if (phase_ < pw) break;
          uint32_t t = divider_.Quotient(phase_ - pw);
          this_sample -= ThisBlepSample(t) >> 1;
          next_sample -= NextBlepSample(t) >> 1;
          high_ = 1;
        }
        if (high_) {
          if (!self_reset) break;
          self_reset = false;
          uint32_t t = divider_.Quotient(phase_);
          this_sample -= ThisBlepSample(t) >> 1;
          next_sample -= NextBlepSample(t) >> 1;
          high_ = 0;
        }
      }
      next_sample += phase_ >> 18;
      next_sample += (phase_ - pw) >> 18;
      *buffer++ = (this_sample - 16384) << 1;
    }
    next_sample_ = next_sample;
    previous_phase_increment_ = phase_increment;
  }

  void RenderTriangle(int16_t* buffer, uint32_t size, uint32_t shift) {
    uint32_t phase_increment = previous_phase_increment_;
    uint32_t phase_increment_increment = PhaseIncrementStep(shift);
    uint32_t phase = phase_;
    while (size--) {
      phase_increment += phase_increment_increment;
      int16_t triangle;
      uint16_t phase_16;
      phase += phase_increment >> 1;
      phase_16 = phase >> 16;
      triangle = (phase_16 << 1) ^ (phase_16 & 0x8000 ? 0xffff : 0x0000);
      triangle += 32768;
      *buffer = triangle >> 1;
      phase += phase_increment >> 1;
      phase_16 = phase >> 16;
      triangle = (phase_16 << 1) ^ (phase_16 & 0x8000 ? 0xffff : 0x0000);
      triangle += 32768;
      *buffer++ += triangle >> 1;
    }
    phase_ = phase;
    previous_phase_increment_ = phase_increment;
  }

  void RenderSine(int16_t* buffer, uint32_t size, uint32_t shift) {
    uint32_t phase = phase_;
    uint32_t phase_increment = previous_phase_increment_;
    uint32_t phase_increment_increment = PhaseIncrementStep(shift);
    while (size--) {
      phase_increment += phase_increment_increment;
      phase += phase_increment;
      *buffer++ = Interpolate824(wav_sine, phase);
    }
    previous_phase_increment_ = phase_increment;
    phase_ = phase;
  }

  void RenderTriangleFold(int16_t* buffer, uint32_t size, uint32_t shift) {
    uint32_t phase = phase_;
    uint32_t phase_increment = previous_phase_increment_;
    uint32_t phase_increment_increment = PhaseIncrementStep(shift);
    int32_t parameter_start = previous_parameter_;
    int32_t parameter_delta = parameter_ - previous_parameter_;
    int32_t parameter_increment = 32767 >> shift;
    int32_t parameter_xfade = 0;
    while (size--) {
      parameter_xfade += parameter_increment;
      int32_t parameter = parameter_start + (parameter_delta * parameter_xfade >> 15);
      phase_increment += phase_increment_increment;
      uint16_t phase_16;
      int16_t triangle;
      int16_t gain = 2048 + (parameter * 30720 >> 15);
      phase += phase_increment >> 1;
      phase_16 = phase >> 16;
      triangle = (phase_16 << 1) ^ (phase_16 & 0x8000 ? 0xffff : 0x0000);
      triangle += 32768;
      triangle = triangle * gain >> 15;
      triangle = Interpolate88(ws_tri_fold, triangle + 32768);
      *buffer = triangle >> 1;
      phase += phase_increment >> 1;
      phase_16 = phase >> 16;
      triangle = (phase_16 << 1) ^ (phase_16 & 0x8000 ? 0xffff : 0x0000);
      triangle += 32768;
      triangle = triangle * gain >> 15;
      triangle = Interpolate88(ws_tri_fold, triangle + 32768);
      *buffer++ += triangle >> 1;
    }
    previous_parameter_ = parameter_;
    previous_phase_increment_ = phase_increment;
    phase_ = phase;
  }

  void RenderSineFold(int16_t* buffer, uint32_t size, uint32_t shift) {
    uint32_t phase = phase_;
    uint32_t phase_increment = previous_phase_increment_;
    uint32_t phase_increment_increment = PhaseIncrementStep(shift);
    int32_t parameter_start = previous_parameter_;
    int32_t parameter_delta = parameter_ - previous_parameter_;
    int32_t parameter_increment = 32767 >> shift;
    int32_t parameter_xfade = 0;
    while (size--) {
      parameter_xfade += parameter_increment;
      int32_t parameter = parameter_start + (parameter_delta * parameter_xfade >> 15);
      phase_increment += phase_increment_increment;
      int16_t sine;
      int16_t gain = 2048 + (parameter * 30720 >> 15);
      phase += phase_increment >> 1;
      sine = Interpolate824(wav_sine, phase);
      sine = sine * gain >> 15;
      sine = Interpolate88(ws_sine_fold, sine + 32768);
      *buffer = sine >> 1;
      phase += phase_increment >> 1;
      sine = Interpolate824(wav_sine, phase);
      sine = sine * gain >> 15;
      sine = Interpolate88(ws_sine_fold, sine + 32768);
      *buffer++ += sine >> 1;
    }
    previous_parameter_ = parameter_;
    previous_phase_increment_ = phase_increment;
    phase_ = phase;
  }

  void RenderBuzz(int16_t* buffer, uint32_t size) {
    int32_t shifted_pitch = pitch_ + ((32767 - parameter_) >> 1);
    uint16_t crossfade = shifted_pitch << 6;
    uint32_t index = (shifted_pitch >> 10);
    if (index >= kNumZones) index = kNumZones - 1;
    const int16_t* wave_1 = comb_table[index];
    index += 1;
    if (index >= kNumZones) index = kNumZones - 1;
    const int16_t* wave_2 = comb_table[index];
    while (size--) {
      phase_ += phase_increment_;
      *buffer++ = Crossfade(wave_1, wave_2, phase_, crossfade);
    }
  }
};

// ---------------------------------------------------------------- braids/excitation.h, braids/svf.h

struct Excitation {
  uint32_t delay_;
  uint32_t decay_;
  int32_t counter_;
  int32_t state_;
  int32_t level_;
  inline void Init() { delay_ = 0; decay_ = 4093; counter_ = 0; state_ = 0; level_ = 0; }
  inline void set_delay(uint16_t delay) { delay_ = delay; }
  inline void set_decay(uint16_t decay) { decay_ = decay; }
  inline void Trigger(int32_t level) { level_ = level; counter_ = delay_ + 1; }
  inline bool done() const { return counter_ == 0; }
  inline int32_t Process() {
    state_ = (state_ * static_cast<int32_t>(decay_) >> 12);
    if (counter_ > 0) {
      --counter_;
      if (counter_ == 0) state_ += level_ < 0 ? -level_ : level_;
    }
    return level_ < 0 ? -state_ : state_;
  }
};

enum SvfMode { SVF_MODE_LP, SVF_MODE_BP, SVF_MODE_HP };

struct Svf {
  uint32_t dirty_;
  int16_t frequency_;
  int16_t resonance_;
  int32_t punch_;
  int32_t f_;
  int32_t damp_;
  int32_t lp_;
  int32_t bp_;
  uint32_t mode_;
  inline void Init() {
    lp_ = 0; bp_ = 0; frequency_ = 33 << 7; resonance_ = 16384; dirty_ = 1; punch_ = 0; mode_ = SVF_MODE_BP;
  }
  inline void set_frequency(int16_t frequency) {
    dirty_ = dirty_ || (frequency_ != frequency);
    frequency_ = frequency;
  }
  inline void set_resonance(int16_t resonance) { resonance_ = resonance; dirty_ = 1; }
  inline void set_punch(uint16_t punch) { punch_ = (static_cast<uint32_t>(punch) * punch) >> 24; }
  inline void set_mode(SvfMode mode) { mode_ = mode; }
  inline int32_t Process(int32_t in) {
    if (dirty_) {
      f_ = Interpolate824(lut_svf_cutoff, static_cast<uint32_t>(static_cast<uint16_t>(frequency_)) << 17);
      damp_ = Interpolate824(lut_svf_damp, static_cast<uint32_t>(static_cast<uint16_t>(resonance_)) << 17);
      dirty_ = 0;
    }
    int32_t f = f_;
    int32_t damp = damp_;
    if (punch_) {
      int32_t punch_signal = lp_ > 4096 ? lp_ : 2048;
      f += ((punch_signal >> 4) * punch_) >> 9;
      damp += ((punch_signal - 2048) >> 3);
    }
    int32_t notch = in - (bp_ * damp >> 15);
    lp_ += f * bp_ >> 15;
    BRAIDS_CLIP(lp_)
    int32_t hp = notch - lp_;
    bp_ += f * hp >> 15;
    BRAIDS_CLIP(bp_)
    return mode_ == SVF_MODE_BP ? bp_ : (mode_ == SVF_MODE_HP ? hp : lp_);
  }
};

// ---------------------------------------------------------------- braids/digital_oscillator.cc (the shipped part)

enum DigitalOscillatorShape {
  OSC_SHAPE_VOSIM,
  OSC_SHAPE_FM,
  OSC_SHAPE_FEEDBACK_FM,
  OSC_SHAPE_PLUCKED,
  OSC_SHAPE_WAVETABLES,
  OSC_SHAPE_KICK,
  OSC_SHAPE_SNARE,
  OSC_SHAPE_DIGITAL_NONE = 255
};

static const uint32_t kNumPluckVoices = 3;
static const uint32_t kPluckLine = 1025;                  // each string's line, as the OP-XY port strides them

struct PluckState {
  uint32_t size;
  uint32_t write_ptr;
  uint32_t shift;
  uint32_t mask;
  uint32_t initialization_ptr;
  uint32_t phase;
  uint32_t phase_increment;
  uint32_t max_phase_increment;
  int16_t previous_sample;
  int16_t spare;
};

struct DigitalOscillator {
  uint32_t phase_;
  uint32_t phase_increment_;
  int16_t parameter_[2];
  int16_t previous_parameter_[2];
  int16_t pitch_;
  int16_t spare_;
  uint32_t shape_;
  uint32_t previous_shape_;
  uint32_t strike_;
  uint32_t init_;
  uint32_t active_voice_;
  // upstream's state union, as the shipped renderers use it
  uint32_t formant_increment[2];
  uint32_t formant_phase[2];
  uint32_t modulator_phase;
  int16_t previous_sample;
  int16_t spare2_;
  int32_t svf_lp;
  PluckState plk[kNumPluckVoices];
  Excitation pulse_[4];
  Svf svf_[3];

  inline void Init() {
    formant_increment[0] = formant_increment[1] = 0;
    formant_phase[0] = formant_phase[1] = 0;
    modulator_phase = 0;
    previous_sample = 0;
    svf_lp = 0;
    for (uint32_t i = 0; i < kNumPluckVoices; ++i) {
      PluckState* p = &plk[i];
      p->size = p->write_ptr = p->shift = p->mask = p->initialization_ptr = 0;
      p->phase = p->phase_increment = p->max_phase_increment = 0;
      p->previous_sample = 0;
    }
    for (uint32_t i = 0; i < 4; ++i) pulse_[i].Init();
    for (uint32_t i = 0; i < 3; ++i) svf_[i].Init();
    phase_ = 0;
    strike_ = 1;
    init_ = 1;
  }
  inline void set_shape(DigitalOscillatorShape shape) { shape_ = shape; }
  inline void set_pitch(int16_t pitch) {
    if (pitch_ > (90 << 7) && pitch > (90 << 7)) pitch_ = (static_cast<int32_t>(pitch_) + pitch) >> 1;
    else pitch_ = pitch;
  }
  inline void set_parameters(int16_t parameter_1, int16_t parameter_2) {
    parameter_[0] = parameter_1;
    parameter_[1] = parameter_2;
  }
  inline void Strike() { strike_ = 1; }

  void Render(int16_t* buffer, uint32_t size, uint32_t shift, int16_t* lines, Random* rng) {
    if (shape_ == OSC_SHAPE_FM || shape_ == OSC_SHAPE_FEEDBACK_FM) {     // quantize the ratio for FM
      uint16_t integral = parameter_[1] >> 8;
      uint16_t fractional = parameter_[1] & 255;
      int16_t a = lut_fm_frequency_quantizer[integral];
      int16_t b = lut_fm_frequency_quantizer[integral + 1];
      parameter_[1] = a + ((b - a) * fractional >> 8);
    }
    if (shape_ != previous_shape_) {
      Init();
      previous_shape_ = shape_;
      init_ = 1;
    }
    phase_increment_ = ComputePhaseIncrement(pitch_);
    if (pitch_ > 140 * 128) pitch_ = 140 * 128;
    else if (pitch_ < 0) pitch_ = 0;
    switch (shape_) {
      case OSC_SHAPE_VOSIM: RenderVosim(buffer, size); break;
      case OSC_SHAPE_FM: RenderFm(buffer, size, shift); break;
      case OSC_SHAPE_FEEDBACK_FM: RenderFeedbackFm(buffer, size, shift); break;
      case OSC_SHAPE_PLUCKED: RenderPlucked(buffer, size, lines, rng); break;
      case OSC_SHAPE_WAVETABLES: RenderWavetables(buffer, size); break;
      case OSC_SHAPE_KICK: RenderKick(buffer, size); break;
      default: RenderSnare(buffer, size, rng); break;
    }
  }

  void RenderVosim(int16_t* buffer, uint32_t size) {
    for (uint32_t i = 0; i < 2; ++i) formant_increment[i] = ComputePhaseIncrement(parameter_[i] >> 1);
    while (size--) {
      phase_ += phase_increment_;
      int32_t sample = 16384 + 8192;
      formant_phase[0] += formant_increment[0];
      sample += Interpolate824(wav_sine, formant_phase[0]) >> 1;
      formant_phase[1] += formant_increment[1];
      sample += Interpolate824(wav_sine, formant_phase[1]) >> 2;
      sample = sample * (Interpolate824(lut_bell, phase_) >> 1) >> 15;
      if (phase_ < phase_increment_) {
        formant_phase[0] = 0;
        formant_phase[1] = 0;
        sample = 0;
      }
      sample -= 16384 + 8192;
      *buffer++ = sample;
    }
  }

  void RenderFm(int16_t* buffer, uint32_t size, uint32_t shift) {
    uint32_t mod_phase = modulator_phase;
    uint32_t modulator_phase_increment = ComputePhaseIncrement((12 << 7) + pitch_ + ((parameter_[1] - 16384) >> 1)) >> 1;
    int32_t parameter_0_start = previous_parameter_[0];
    int32_t parameter_0_delta = parameter_[0] - previous_parameter_[0];
    int32_t parameter_increment = 32767 >> shift;
    int32_t parameter_xfade = 0;
    while (size--) {
      parameter_xfade += parameter_increment;
      int32_t parameter_0 = parameter_0_start + (parameter_0_delta * parameter_xfade >> 15);
      phase_ += phase_increment_;
      mod_phase += modulator_phase_increment;
      uint32_t pm = (Interpolate824(wav_sine, mod_phase) * parameter_0) << 2;
      *buffer++ = Interpolate824(wav_sine, phase_ + pm);
    }
    previous_parameter_[0] = parameter_[0];
    modulator_phase = mod_phase;
  }

  void RenderFeedbackFm(int16_t* buffer, uint32_t size, uint32_t shift) {
    int16_t previous = previous_sample;
    uint32_t mod_phase = modulator_phase;
    int32_t attenuation = pitch_ - (72 << 7) + ((parameter_[1] - 16384) >> 1);
    attenuation = 32767 - attenuation * 4;
    if (attenuation < 0) attenuation = 0;
    if (attenuation > 32767) attenuation = 32767;
    uint32_t modulator_phase_increment = ComputePhaseIncrement((12 << 7) + pitch_ + ((parameter_[1] - 16384) >> 1)) >> 1;
    int32_t parameter_0_start = previous_parameter_[0];
    int32_t parameter_0_delta = parameter_[0] - previous_parameter_[0];
    int32_t parameter_increment = 32767 >> shift;
    int32_t parameter_xfade = 0;
    while (size--) {
      parameter_xfade += parameter_increment;
      int32_t parameter_0 = parameter_0_start + (parameter_0_delta * parameter_xfade >> 15);
      phase_ += phase_increment_;
      mod_phase += modulator_phase_increment;
      int32_t pm;
      int32_t p = parameter_0 * attenuation >> 15;
      pm = previous << 14;
      pm = (Interpolate824(wav_sine, mod_phase + pm) * p) << 1;
      previous = Interpolate824(wav_sine, phase_ + pm);
      *buffer++ = previous;
    }
    previous_parameter_[0] = parameter_[0];
    previous_sample = previous;
    modulator_phase = mod_phase;
  }

  // `lines`: kNumPluckVoices strings of kPluckLine samples, in the voice's memory. `size` is even.
  void RenderPlucked(int16_t* buffer, uint32_t size, int16_t* lines, Random* rng) {
    phase_increment_ <<= 1;
    if (strike_) {
      ++active_voice_;
      if (active_voice_ >= kNumPluckVoices) active_voice_ = 0;
      PluckState* p = &plk[active_voice_];
      int32_t increment = phase_increment_;
      p->shift = 0;
      while (increment > (2 << 22)) {
        increment >>= 1;
        ++p->shift;
      }
      p->size = 1024 >> p->shift;
      p->mask = p->size - 1;
      p->write_ptr = 0;
      p->max_phase_increment = phase_increment_ << 1;
      p->phase_increment = phase_increment_;
      int32_t width = parameter_[1];
      width = (3 * width) >> 1;
      p->initialization_ptr = p->size * (8192 + width) >> 16;
      strike_ = 0;
    }
    PluckState* current_string = &plk[active_voice_];
    current_string->phase_increment = phase_increment_ < current_string->max_phase_increment
        ? phase_increment_ : current_string->max_phase_increment;
    uint32_t update_probability = parameter_[0] < 16384 ? 65535 : 131072 - (parameter_[0] >> 3) * 31;
    int16_t loss = 4096 - (phase_increment_ >> 14);
    if (loss < 256) loss = 256;
    if (parameter_[0] < 16384) loss = loss * (16384 - parameter_[0]) >> 14;
    else loss = 0;
    int16_t previous = plk[0].previous_sample;
    while (size) {
      int32_t sample = 0;
      for (uint32_t i = 0; i < kNumPluckVoices; ++i) {
        PluckState* p = &plk[i];
        if (p->size == 0) continue;                       // port: a string never struck holds nothing
        int16_t* dl = lines + i * kPluckLine;
        if (p->initialization_ptr) {
          --p->initialization_ptr;
          int32_t excitation_sample = (dl[p->initialization_ptr] + 3 * rng->GetSample()) >> 2;
          dl[p->initialization_ptr] = excitation_sample;
          sample += excitation_sample;
        } else {
          p->phase += p->phase_increment;
          uint32_t read_ptr = ((p->phase >> (22 + p->shift)) + 2) & p->mask;
          uint32_t write_ptr = p->write_ptr;
          while (write_ptr != read_ptr) {
            uint32_t next = (write_ptr + 1) & p->mask;
            int32_t a = dl[write_ptr];
            int32_t b = dl[next];
            uint32_t probability = rng->GetWord();
            if ((probability & 0xffff) <= update_probability) {
              int32_t sum = (a + b);
              sum = sum < 0 ? -(-sum >> 1) : (sum >> 1);
              if (loss) sum = sum * (32768 - loss) >> 15;
              dl[write_ptr] = sum;
            }
            if (write_ptr == 0) dl[p->size] = dl[0];
            write_ptr = next;
          }
          p->write_ptr = write_ptr;
          sample += Interpolate1022(dl, p->phase >> p->shift);
        }
      }
      BRAIDS_CLIP(sample);
      *buffer++ = (previous + sample) >> 1;
      *buffer++ = sample;
      previous = sample;
      size -= 2;
    }
    plk[0].previous_sample = previous;
  }

  void RenderWavetables(int16_t* buffer, uint32_t size) {
    if ((parameter_[1] > previous_parameter_[1] + 64) || (parameter_[1] < previous_parameter_[1] - 64)) {
      previous_parameter_[1] = parameter_[1];
    }
    uint32_t wavetable_index = static_cast<uint32_t>(previous_parameter_[1]) * 20;
    wavetable_index >>= 15;
    const WavetableDefinition& wt = wavetable_definitions[wavetable_index];
    uint32_t wave_pointer = (parameter_[0] << 1) * wt.num_steps;
    const uint8_t* wave[2];
    for (uint32_t i = 0; i < 2; ++i) {
      uint32_t wave_index = wt.wave_index[(wave_pointer >> 16) + i];
      wave[i] = wt_waves + wave_index * 129;
    }
    uint32_t phase_increment = phase_increment_ >> 1;
    while (size--) {
      int16_t sample;
      phase_ += phase_increment;
      sample = Crossfade(wave[0], wave[1], phase_ >> 1, wave_pointer) >> 1;
      phase_ += phase_increment;
      sample += Crossfade(wave[0], wave[1], phase_ >> 1, wave_pointer) >> 1;
      *buffer++ = sample;
    }
  }

  // `size` is even.
  void RenderKick(int16_t* buffer, uint32_t size) {
    if (init_) {
      pulse_[0].Init();
      pulse_[0].set_delay(0);
      pulse_[0].set_decay(3340);
      pulse_[1].Init();
      pulse_[1].set_delay(48);                            // upstream: 1.0e-3 * 48000
      pulse_[1].set_decay(3072);
      pulse_[2].Init();
      pulse_[2].set_delay(192);                           // upstream: 4.0e-3 * 48000
      pulse_[2].set_decay(4093);
      svf_[0].Init();
      svf_[0].set_punch(32768);
      svf_[0].set_mode(SVF_MODE_BP);
      init_ = 0;
    }
    if (strike_) {
      strike_ = 0;
      pulse_[0].Trigger(275251);                          // upstream: 12 * 32768 * 0.7
      pulse_[1].Trigger(-13763);                          // upstream: -19662 * 0.7
      pulse_[2].Trigger(18000);
      svf_[0].set_punch(24000);
    }
    uint32_t decay = parameter_[0];
    uint32_t scaled = 65535 - (decay << 1);
    uint32_t squared = scaled * scaled >> 16;
    scaled = squared * scaled >> 18;
    svf_[0].set_resonance(32768 - 128 - scaled);
    uint32_t coefficient = parameter_[1];
    coefficient = coefficient * coefficient >> 15;
    coefficient = coefficient * coefficient >> 15;
    int32_t lp_coefficient = 128 + (coefficient >> 1) * 3;
    int32_t lp_state = svf_lp;
    while (size) {
      int32_t excitation = 0;
      excitation += pulse_[0].Process();
      excitation += !pulse_[1].done() ? 16384 : 0;
      excitation += pulse_[1].Process();
      pulse_[2].Process();
      svf_[0].set_frequency(pitch_ + (pulse_[2].done() ? 0 : 17 << 7));
      for (int32_t j = 0; j < 2; ++j) {
        int32_t resonator_output = (excitation >> 4) + svf_[0].Process(excitation);
        lp_state += (resonator_output - lp_state) * lp_coefficient >> 15;
        BRAIDS_CLIP(lp_state);
        *buffer++ = lp_state;
      }
      size -= 2;
    }
    svf_lp = lp_state;
  }

  // `size` is even.
  void RenderSnare(int16_t* buffer, uint32_t size, Random* rng) {
    if (init_) {
      pulse_[0].Init();
      pulse_[0].set_delay(0);
      pulse_[0].set_decay(1536);
      pulse_[1].Init();
      pulse_[1].set_delay(48);                            // upstream: 1e-3 * 48000
      pulse_[1].set_decay(3072);
      pulse_[2].Init();
      pulse_[2].set_delay(48);
      pulse_[2].set_decay(1200);
      pulse_[3].Init();
      pulse_[3].set_delay(0);
      svf_[0].Init();
      svf_[1].Init();
      svf_[2].Init();
      svf_[2].set_resonance(2000);
      svf_[2].set_mode(SVF_MODE_BP);
      init_ = 0;
    }
    if (strike_) {
      int32_t decay = 49152 - pitch_;
      decay += parameter_[1] < 16384 ? 0 : parameter_[1] - 16384;
      if (decay > 65535) decay = 65535;
      svf_[0].set_resonance(29000 + (decay >> 5));
      svf_[1].set_resonance(26500 + (decay >> 5));
      pulse_[3].set_decay(4092 + (decay >> 14));
      pulse_[0].Trigger(15 * 32768);
      pulse_[1].Trigger(-1 * 32768);
      pulse_[2].Trigger(13107);
      int32_t snappy = parameter_[1];
      if (snappy >= 14336) snappy = 14336;
      pulse_[3].Trigger(512 + (snappy << 1));
      strike_ = 0;
    }
    svf_[0].set_frequency(pitch_ + (12 << 7));
    svf_[1].set_frequency(pitch_ + (24 << 7));
    svf_[2].set_frequency(pitch_ + (60 << 7));
    int32_t g_1 = 22000 - (parameter_[0] >> 1);
    int32_t g_2 = 22000 + (parameter_[0] >> 1);
    while (size) {
      int32_t excitation_1 = 0;
      excitation_1 += pulse_[0].Process();
      excitation_1 += pulse_[1].Process();
      excitation_1 += !pulse_[1].done() ? 2621 : 0;
      int32_t excitation_2 = 0;
      excitation_2 += pulse_[2].Process();
      excitation_2 += !pulse_[2].done() ? 13107 : 0;
      int32_t noise_sample = rng->GetSample() * pulse_[3].Process() >> 15;
      int32_t sd = 0;
      sd += (svf_[0].Process(excitation_1) + (excitation_1 >> 4)) * g_1 >> 15;
      sd += (svf_[1].Process(excitation_2) + (excitation_2 >> 4)) * g_2 >> 15;
      sd += svf_[2].Process(noise_sample);
      BRAIDS_CLIP(sd);
      *buffer++ = sd;
      *buffer++ = sd;
      size -= 2;
    }
  }
};

// ---------------------------------------------------------------- braids/macro_oscillator.cc (the shipped part)

enum MacroOscillatorShape {
  MACRO_OSC_SHAPE_CSAW,
  MACRO_OSC_SHAPE_MORPH,
  MACRO_OSC_SHAPE_SAW_SQUARE,
  MACRO_OSC_SHAPE_SINE_TRIANGLE,
  MACRO_OSC_SHAPE_BUZZ,
  MACRO_OSC_SHAPE_SQUARE_SUB,
  MACRO_OSC_SHAPE_SAW_SYNC,
  MACRO_OSC_SHAPE_TRIPLE_SAW,
  MACRO_OSC_SHAPE_VOSIM,
  MACRO_OSC_SHAPE_FM,
  MACRO_OSC_SHAPE_FEEDBACK_FM,
  MACRO_OSC_SHAPE_PLUCKED,
  MACRO_OSC_SHAPE_WAVETABLES,
  MACRO_OSC_SHAPE_KICK,
  MACRO_OSC_SHAPE_SNARE,
  MACRO_OSC_SHAPE_LAST
};

static const uint32_t kMaxChunk = 32;

#define SEMI * 128
static const int16_t intervals[65] = {
  -24 SEMI, -24 SEMI, -24 SEMI + 4,
  -23 SEMI, -22 SEMI, -21 SEMI, -20 SEMI, -19 SEMI, -18 SEMI,
  -17 SEMI - 4, -17 SEMI,
  -16 SEMI, -15 SEMI, -14 SEMI, -13 SEMI,
  -12 SEMI - 4, -12 SEMI,
  -11 SEMI, -10 SEMI, -9 SEMI, -8 SEMI,
  -7 SEMI - 4, -7 SEMI,
  -6 SEMI, -5 SEMI, -4 SEMI, -3 SEMI, -2 SEMI, -1 SEMI,
  -24, -8, -4, 0, 4, 8, 24,
  1 SEMI, 2 SEMI, 3 SEMI, 4 SEMI, 5 SEMI, 6 SEMI,
  7 SEMI, 7 SEMI + 4,
  8 SEMI, 9 SEMI, 10 SEMI, 11 SEMI,
  12 SEMI, 12 SEMI + 4,
  13 SEMI, 14 SEMI, 15 SEMI, 16 SEMI,
  17 SEMI, 17 SEMI + 4,
  18 SEMI, 19 SEMI, 20 SEMI, 21 SEMI, 22 SEMI, 23 SEMI,
  24 SEMI - 4, 24 SEMI, 24 SEMI
};
#undef SEMI

static const uint8_t kNoSync[kMaxChunk] = {0};

struct MacroOscillator {
  int16_t parameter_[2];
  int16_t previous_parameter_[2];
  int16_t pitch_;
  int16_t spare_;
  int32_t lp_state_;
  uint32_t shape_;
  AnalogOscillator analog_oscillator_[3];
  DigitalOscillator digital_oscillator_;
  int16_t temp_buffer_[kMaxChunk];
  uint8_t sync_buffer_[kMaxChunk];

  inline void Init() {
    for (uint32_t i = 0; i < 3; ++i) {
      analog_oscillator_[i].Init();
      analog_oscillator_[i].shape_ = OSC_SHAPE_NONE;
      analog_oscillator_[i].previous_shape_ = OSC_SHAPE_NONE;
      analog_oscillator_[i].previous_phase_increment_ = 0;
      analog_oscillator_[i].divider_.d = 0;
      analog_oscillator_[i].divider_.bits = 0;
      analog_oscillator_[i].divider_.reciprocal = 0;
    }
    digital_oscillator_.previous_shape_ = OSC_SHAPE_DIGITAL_NONE;
    digital_oscillator_.shape_ = OSC_SHAPE_DIGITAL_NONE;
    digital_oscillator_.active_voice_ = 0;
    digital_oscillator_.pitch_ = 60 << 7;
    digital_oscillator_.previous_parameter_[0] = digital_oscillator_.previous_parameter_[1] = 0;
    digital_oscillator_.Init();
    lp_state_ = 0;
    previous_parameter_[0] = 0;
    previous_parameter_[1] = 0;
    shape_ = MACRO_OSC_SHAPE_LAST;
  }
  inline void set_shape(MacroOscillatorShape shape) {
    if (shape != shape_) Strike();
    shape_ = shape;
  }
  inline void set_pitch(int16_t pitch) { pitch_ = pitch; }
  inline void set_parameters(int16_t parameter_1, int16_t parameter_2) {
    parameter_[0] = parameter_1;
    parameter_[1] = parameter_2;
  }
  inline void Strike() { digital_oscillator_.Strike(); }

  // `size` is 1 << shift, 8 or 32.
  void Render(int16_t* buffer, uint32_t size, uint32_t shift, int16_t* lines, Random* rng) {
    switch (shape_) {
      case MACRO_OSC_SHAPE_CSAW: RenderCSaw(buffer, size, shift); break;
      case MACRO_OSC_SHAPE_MORPH: RenderMorph(buffer, size, shift); break;
      case MACRO_OSC_SHAPE_SAW_SQUARE: RenderSawSquare(buffer, size, shift); break;
      case MACRO_OSC_SHAPE_SINE_TRIANGLE: RenderSineTriangle(buffer, size, shift); break;
      case MACRO_OSC_SHAPE_BUZZ: RenderBuzz(buffer, size, shift); break;
      case MACRO_OSC_SHAPE_SQUARE_SUB: RenderSub(buffer, size, shift); break;
      case MACRO_OSC_SHAPE_SAW_SYNC: RenderDualSync(buffer, size, shift); break;
      case MACRO_OSC_SHAPE_TRIPLE_SAW: RenderTriple(buffer, size, shift); break;
      default: RenderDigital(buffer, size, shift, lines, rng); break;
    }
  }

  void RenderCSaw(int16_t* buffer, uint32_t size, uint32_t shift) {
    analog_oscillator_[0].set_pitch(pitch_);
    analog_oscillator_[0].set_shape(OSC_SHAPE_CSAW);
    analog_oscillator_[0].set_parameter(parameter_[0]);
    analog_oscillator_[0].set_aux_parameter(parameter_[1]);
    analog_oscillator_[0].Render(kNoSync, buffer, 0, size, shift);
    int16_t level_shift = -(parameter_[1] - 32767) >> 4;
    while (size--) {
      int32_t s = *buffer + level_shift;
      *buffer++ = (s * 13) >> 3;
    }
  }

  void RenderMorph(int16_t* buffer, uint32_t size, uint32_t shift) {
    analog_oscillator_[0].set_pitch(pitch_);
    analog_oscillator_[1].set_pitch(pitch_);
    uint16_t balance;
    if (parameter_[0] <= 10922) {
      analog_oscillator_[0].set_parameter(0);
      analog_oscillator_[1].set_parameter(0);
      analog_oscillator_[0].set_shape(OSC_SHAPE_TRIANGLE);
      analog_oscillator_[1].set_shape(OSC_SHAPE_SAW);
      balance = parameter_[0] * 6;
    } else if (parameter_[0] <= 21845) {
      analog_oscillator_[0].set_parameter(0);
      analog_oscillator_[1].set_parameter(0);
      analog_oscillator_[0].set_shape(OSC_SHAPE_SQUARE);
      analog_oscillator_[1].set_shape(OSC_SHAPE_SAW);
      balance = 65535 - (parameter_[0] - 10923) * 6;
    } else {
      analog_oscillator_[0].set_parameter((parameter_[0] - 21846) * 3);
      analog_oscillator_[1].set_parameter(0);
      analog_oscillator_[0].set_shape(OSC_SHAPE_SQUARE);
      analog_oscillator_[1].set_shape(OSC_SHAPE_SINE);
      balance = 0;
    }
    int16_t* shape_1 = buffer;
    int16_t* shape_2 = temp_buffer_;
    analog_oscillator_[0].Render(kNoSync, shape_1, 0, size, shift);
    analog_oscillator_[1].Render(kNoSync, shape_2, 0, size, shift);
    int32_t lp_cutoff = pitch_ - (parameter_[1] >> 1) + 128 * 128;
    if (lp_cutoff < 0) lp_cutoff = 0;
    else if (lp_cutoff > 32767) lp_cutoff = 32767;
    int32_t f = Interpolate824(lut_svf_cutoff, static_cast<uint32_t>(lp_cutoff) << 17);
    int32_t lp_state = lp_state_;
    int32_t fuzz_amount = parameter_[1] << 1;
    if (pitch_ > (80 << 7)) {
      fuzz_amount -= (pitch_ - (80 << 7)) << 4;
      if (fuzz_amount < 0) fuzz_amount = 0;
    }
    while (size--) {
      int16_t sample = Mix(*shape_1++, *shape_2++, balance);
      int32_t shifted_sample = sample;
      lp_state += (shifted_sample - lp_state) * f >> 15;
      BRAIDS_CLIP(lp_state)
      shifted_sample = lp_state + 32768;
      int16_t fuzzed = Interpolate88(ws_violent_overdrive, shifted_sample);
      *buffer++ = Mix(sample, fuzzed, fuzz_amount);
    }
    lp_state_ = lp_state;
  }

  void RenderSawSquare(int16_t* buffer, uint32_t size, uint32_t shift) {
    analog_oscillator_[0].set_parameter(parameter_[0]);
    analog_oscillator_[1].set_parameter(parameter_[0]);
    analog_oscillator_[0].set_pitch(pitch_);
    analog_oscillator_[1].set_pitch(pitch_);
    analog_oscillator_[0].set_shape(OSC_SHAPE_VARIABLE_SAW);
    analog_oscillator_[1].set_shape(OSC_SHAPE_SQUARE);
    int16_t* saw_buffer = buffer;
    int16_t* square_buffer = temp_buffer_;
    analog_oscillator_[0].Render(kNoSync, saw_buffer, 0, size, shift);
    analog_oscillator_[1].Render(kNoSync, square_buffer, 0, size, shift);
    int32_t parameter_1_start = previous_parameter_[1];
    int32_t parameter_1_delta = parameter_[1] - previous_parameter_[1];
    int32_t parameter_increment = 32767 >> shift;
    int32_t parameter_xfade = 0;
    while (size--) {
      parameter_xfade += parameter_increment;
      int32_t parameter_1 = parameter_1_start + (parameter_1_delta * parameter_xfade >> 15);
      uint16_t balance = parameter_1 << 1;
      int16_t attenuated_square = static_cast<int32_t>(*square_buffer++) * 148 >> 8;
      *buffer++ = Mix(*saw_buffer++, attenuated_square, balance);
    }
    previous_parameter_[1] = parameter_[1];
  }

  void RenderTriple(int16_t* buffer, uint32_t size, uint32_t shift) {
    AnalogOscillatorShape base_shape = OSC_SHAPE_SAW;
    analog_oscillator_[0].set_parameter(0);
    analog_oscillator_[1].set_parameter(0);
    analog_oscillator_[2].set_parameter(0);
    analog_oscillator_[0].set_pitch(pitch_);
    for (uint32_t i = 0; i < 2; ++i) {
      int16_t detune_1 = intervals[parameter_[i] >> 9];
      int16_t detune_2 = intervals[((parameter_[i] >> 8) + 1) >> 1];
      uint16_t xfade = parameter_[i] << 8;
      int16_t detune = detune_1 + ((detune_2 - detune_1) * xfade >> 16);
      analog_oscillator_[i + 1].set_pitch(pitch_ + detune);
    }
    analog_oscillator_[0].set_shape(base_shape);
    analog_oscillator_[1].set_shape(base_shape);
    analog_oscillator_[2].set_shape(base_shape);
    for (uint32_t j = 0; j < size; ++j) buffer[j] = 0;
    for (uint32_t i = 0; i < 3; ++i) {
      analog_oscillator_[i].Render(kNoSync, temp_buffer_, 0, size, shift);
      for (uint32_t j = 0; j < size; ++j) buffer[j] += temp_buffer_[j] * 21 >> 6;
    }
  }

  void RenderSub(int16_t* buffer, uint32_t size, uint32_t shift) {
    analog_oscillator_[0].set_parameter(parameter_[0]);
    analog_oscillator_[0].set_shape(OSC_SHAPE_SQUARE);
    analog_oscillator_[0].set_pitch(pitch_);
    analog_oscillator_[1].set_parameter(0);
    analog_oscillator_[1].set_shape(OSC_SHAPE_SQUARE);
    int16_t octave = parameter_[1] < 16384 ? (24 << 7) : (12 << 7);
    analog_oscillator_[1].set_pitch(pitch_ - octave);
    analog_oscillator_[0].Render(kNoSync, buffer, 0, size, shift);
    analog_oscillator_[1].Render(kNoSync, temp_buffer_, 0, size, shift);
    int32_t parameter_1_start = previous_parameter_[1];
    int32_t parameter_1_delta = parameter_[1] - previous_parameter_[1];
    int32_t parameter_increment = 32767 >> shift;
    int32_t parameter_xfade = 0;
    int16_t* temp_buffer = temp_buffer_;
    while (size--) {
      parameter_xfade += parameter_increment;
      int32_t parameter_1 = parameter_1_start + (parameter_1_delta * parameter_xfade >> 15);
      uint16_t sub_gain = (parameter_1 < 16384 ? (16383 - parameter_1) : (parameter_1 - 16384)) << 1;
      *buffer = Mix(*buffer, *temp_buffer, sub_gain);
      buffer++;
      temp_buffer++;
    }
    previous_parameter_[1] = parameter_[1];
  }

  void RenderDualSync(int16_t* buffer, uint32_t size, uint32_t shift) {
    AnalogOscillatorShape base_shape = OSC_SHAPE_SAW;
    analog_oscillator_[0].set_parameter(0);
    analog_oscillator_[0].set_shape(base_shape);
    analog_oscillator_[0].set_pitch(pitch_);
    analog_oscillator_[1].set_parameter(0);
    analog_oscillator_[1].set_shape(base_shape);
    analog_oscillator_[1].set_pitch(pitch_ + (parameter_[0] >> 2));
    analog_oscillator_[0].Render(kNoSync, buffer, sync_buffer_, size, shift);
    analog_oscillator_[1].Render(sync_buffer_, temp_buffer_, 0, size, shift);
    int32_t parameter_1_start = previous_parameter_[1];
    int32_t parameter_1_delta = parameter_[1] - previous_parameter_[1];
    int32_t parameter_increment = 32767 >> shift;
    int32_t parameter_xfade = 0;
    int16_t* temp_buffer = temp_buffer_;
    while (size--) {
      parameter_xfade += parameter_increment;
      int32_t parameter_1 = parameter_1_start + (parameter_1_delta * parameter_xfade >> 15);
      uint16_t balance = parameter_1 << 1;
      *buffer = (Mix(*buffer, *temp_buffer, balance) >> 2) * 3;
      buffer++;
      temp_buffer++;
    }
    previous_parameter_[1] = parameter_[1];
  }

  void RenderSineTriangle(int16_t* buffer, uint32_t size, uint32_t shift) {
    int32_t attenuation_sine = 32767 - 6 * (pitch_ - (92 << 7));
    int32_t attenuation_tri = 32767 - 7 * (pitch_ - (80 << 7));
    if (attenuation_tri < 0) attenuation_tri = 0;
    if (attenuation_sine < 0) attenuation_sine = 0;
    if (attenuation_tri > 32767) attenuation_tri = 32767;
    if (attenuation_sine > 32767) attenuation_sine = 32767;
    int32_t timbre = parameter_[0];
    analog_oscillator_[0].set_parameter(timbre * attenuation_sine >> 15);
    analog_oscillator_[1].set_parameter(timbre * attenuation_tri >> 15);
    analog_oscillator_[0].set_pitch(pitch_);
    analog_oscillator_[1].set_pitch(pitch_);
    analog_oscillator_[0].set_shape(OSC_SHAPE_SINE_FOLD);
    analog_oscillator_[1].set_shape(OSC_SHAPE_TRIANGLE_FOLD);
    analog_oscillator_[0].Render(kNoSync, buffer, 0, size, shift);
    analog_oscillator_[1].Render(kNoSync, temp_buffer_, 0, size, shift);
    int16_t* temp_buffer = temp_buffer_;
    int32_t parameter_1_start = previous_parameter_[1];
    int32_t parameter_1_delta = parameter_[1] - previous_parameter_[1];
    int32_t parameter_increment = 32767 >> shift;
    int32_t parameter_xfade = 0;
    while (size--) {
      parameter_xfade += parameter_increment;
      int32_t parameter_1 = parameter_1_start + (parameter_1_delta * parameter_xfade >> 15);
      uint16_t balance = parameter_1 << 1;
      *buffer = Mix(*buffer, *temp_buffer, balance);
      buffer++;
      temp_buffer++;
    }
    previous_parameter_[1] = parameter_[1];
  }

  void RenderBuzz(int16_t* buffer, uint32_t size, uint32_t shift) {
    analog_oscillator_[0].set_parameter(parameter_[0]);
    analog_oscillator_[0].set_shape(OSC_SHAPE_BUZZ);
    analog_oscillator_[0].set_pitch(pitch_);
    analog_oscillator_[1].set_parameter(parameter_[0]);
    analog_oscillator_[1].set_shape(OSC_SHAPE_BUZZ);
    analog_oscillator_[1].set_pitch(pitch_ + (parameter_[1] >> 8));
    analog_oscillator_[0].Render(kNoSync, buffer, 0, size, shift);
    analog_oscillator_[1].Render(kNoSync, temp_buffer_, 0, size, shift);
    int16_t* temp_buffer = temp_buffer_;
    while (size--) {
      *buffer >>= 1;
      *buffer += *temp_buffer >> 1;
      buffer++;
      temp_buffer++;
    }
  }

  void RenderDigital(int16_t* buffer, uint32_t size, uint32_t shift, int16_t* lines, Random* rng) {
    digital_oscillator_.set_parameters(parameter_[0], parameter_[1]);
    digital_oscillator_.set_pitch(pitch_);
    digital_oscillator_.set_shape(static_cast<DigitalOscillatorShape>(shape_ - MACRO_OSC_SHAPE_VOSIM));
    digital_oscillator_.Render(buffer, size, shift, lines, rng);
  }
};

}  // namespace braids
