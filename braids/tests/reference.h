// The timing reference of host_test.cpp --time: a table sine oscillator of 64 samples, Braids' Interpolate824 on
// wav_sine. Its cost on the Blackfin is counted from the pinned compiler's output (see tests/README in the pack's
// README): the host times it beside the engine, and the engine's host time is scaled by it.
#pragma once
extern "C" __attribute__((noinline)) void reference_sine(short* out, unsigned* phase, unsigned increment) {
  unsigned p = *phase;
  for (unsigned i = 0; i < 64; ++i) {
    p += increment;
    out[i] = braids::Interpolate824(braids::wav_sine, p);
  }
  *phase = p;
}
