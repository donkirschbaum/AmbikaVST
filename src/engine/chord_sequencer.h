// Ambika VST - internal chord sequencer. This is a plugin feature, not part of
// the Ambika firmware: each step can hold a whole chord, its own velocity and
// its own length. GPL v3.
#pragma once

#include <cstddef>
#include <cstdint>

namespace ambika {

static const uint8_t kChordSteps = 16;
// Size of the built-in chord sequencer preset library.
static const int kChordPresetCount = 200;
// A chord can use as many notes as the Ambika has voices.
static const uint8_t kChordNotes = 6;
// Longest step in sequencer ticks (one tick = the arpeggiator divider).
static const uint8_t kChordMaxLength = 8;

struct ChordStep {
  uint8_t note[kChordNotes] = {};  // MIDI note per chord slot, 0 = empty slot
  uint8_t velocity = 100;          // 1..127
  uint8_t length = 1;              // 1..kChordMaxLength sequencer ticks
};

struct ChordSequence {
  uint8_t length = 8;  // 1..kChordSteps steps in use
  ChordStep step[kChordSteps];

  // Serialized form: length byte, then per step: 6 notes, velocity, length.
  static constexpr size_t kBytes = 1 + kChordSteps * (kChordNotes + 2);

  void Serialize(uint8_t* out) const {
    size_t k = 0;
    out[k++] = length;
    for (const ChordStep& s : step) {
      for (uint8_t n : s.note) out[k++] = n;
      out[k++] = s.velocity;
      out[k++] = s.length;
    }
  }

  // Clamps every field into its legal range, so bad input cannot crash playback.
  void Deserialize(const uint8_t* in) {
    size_t k = 0;
    length = in[k++];
    if (length < 1 || length > kChordSteps) length = 1;
    for (ChordStep& s : step) {
      for (uint8_t& n : s.note) {
        n = in[k++];
        if (n > 127) n = 127;
      }
      s.velocity = in[k++] & 0x7f;
      if (s.velocity == 0) s.velocity = 1;
      s.length = in[k++];
      if (s.length < 1 || s.length > kChordMaxLength) s.length = 1;
    }
  }
};

static_assert(ChordSequence::kBytes == 129, "chord sequence layout changed");

}  // namespace ambika
