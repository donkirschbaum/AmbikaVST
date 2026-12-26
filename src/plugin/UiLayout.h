// Ambika VST - front panel layout. Everything is visible on the panel as knobs in
// sections, except the modulation matrix, the sequencer and the chord sequencer,
// which open as full views from the tiles on the panel. tools/preset_test checks
// that every synth parameter is placed somewhere. GPL v3.
#pragma once

#include <cstring>
#include <string>
#include <vector>

namespace ambika_plugin {

// Ids starting with "chord:" are chord sequencer values, not APVTS parameters.
inline bool isChordId(const char* id) { return id != nullptr && std::strncmp(id, "chord:", 6) == 0; }

struct UiSection {
  const char* title;
  int columns;                      // knobs per row
  std::vector<const char*> params;  // APVTS parameter ids
  int page = -1;                    // -1: plain section; 0..2: page inside the OSC/ENV/LFO block; -2: the block itself
};

// The main panel, in reading order.
inline const std::vector<UiSection>& mainSections() {
  static const std::vector<UiSection> s = {
    {"", 0, {}, -2},  // combined OSC / ENVELOPE / LFO block, see pages below
    {"OSC 1", 4, {"osc1_shape", "osc1_param", "osc1_range", "osc1_tune"}, 0},
    {"OSC 2", 4, {"osc2_shape", "osc2_param", "osc2_range", "osc2_tune"}, 0},
    {"MIXER", 4, {"mix_balance", "mix_op", "mix_amount", "noise_level", "sub_shape", "sub_level", "fuzz", "crush"}},
    {"FILTER", 4, {"cutoff", "resonance", "filter_mode", "drive", "filter_env", "filter_lfo", "board"}},
    {"ENVELOPE 1", 4, {"env1_attack", "env1_decay", "env1_sustain", "env1_release"}, 1},
    {"ENVELOPE 2", 4, {"env2_attack", "env2_decay", "env2_sustain", "env2_release"}, 1},
    {"ENVELOPE 3", 4, {"env3_attack", "env3_decay", "env3_sustain", "env3_release"}, 1},
    {"LFO 1", 3, {"lfo1_shape", "lfo1_rate", "lfo1_sync"}, 2},
    {"LFO 2", 3, {"lfo2_shape", "lfo2_rate", "lfo2_sync"}, 2},
    {"LFO 3", 3, {"lfo3_shape", "lfo3_rate", "lfo3_sync"}, 2},
    {"VOICE LFO", 2, {"vlfo_shape", "vlfo_rate"}},
    {"MODIFIER 1", 3, {"modif1_in1", "modif1_in2", "modif1_op"}},
    {"MODIFIER 2", 3, {"modif2_in1", "modif2_in2", "modif2_op"}},
    {"MODIFIER 3", 3, {"modif3_in1", "modif3_in2", "modif3_op"}},
    {"MODIFIER 4", 3, {"modif4_in1", "modif4_in2", "modif4_op"}},
    {"PART", 4, {"volume", "octave", "tuning", "spread", "raga", "legato", "portamento", "poly_mode"}},
    {"ARPEGGIATOR", 4, {"arp_mode", "arp_dir", "arp_range", "arp_pattern"}},
    {"CLOCK", 3, {"groove", "groove_amt", "latch"}},
    {"OUTPUT", 4, {"output", "stereo", "noise", "voices"}},
    {"MIDI", 1, {"midi_ch"}},
  };
  return s;
}

// Modulation matrix: 14 slots, each source, destination and amount.
inline const std::vector<const char*>& matrixParams() {
  static const std::vector<const char*> ids = {
    "mod1_src", "mod1_dst", "mod1_amt", "mod2_src", "mod2_dst", "mod2_amt",
    "mod3_src", "mod3_dst", "mod3_amt", "mod4_src", "mod4_dst", "mod4_amt",
    "mod5_src", "mod5_dst", "mod5_amt", "mod6_src", "mod6_dst", "mod6_amt",
    "mod7_src", "mod7_dst", "mod7_amt", "mod8_src", "mod8_dst", "mod8_amt",
    "mod9_src", "mod9_dst", "mod9_amt", "mod10_src", "mod10_dst", "mod10_amt",
    "mod11_src", "mod11_dst", "mod11_amt", "mod12_src", "mod12_dst", "mod12_amt",
    "mod13_src", "mod13_dst", "mod13_amt", "mod14_src", "mod14_dst", "mod14_amt",
  };
  return ids;
}

// Firmware sequencer: lengths and the arpeggiator grid.
inline const std::vector<const char*>& sequencerParams() {
  static const std::vector<const char*> ids = {"seq1_len", "seq2_len", "patt_len", "arp_grid"};
  return ids;
}

// Chord sequencer: preset choice and octave shift (the step values are "chord:" ids).
inline const std::vector<const char*>& chordParams() {
  static const std::vector<const char*> ids = {"seq_oct", "seq_preset"};
  return ids;
}

// Transport bar: master tempo, clock source and the play switch.
inline const std::vector<const char*>& transportParams() {
  static const std::vector<const char*> ids = {"bpm", "clock_src", "seq_on"};
  return ids;
}

}  // namespace ambika_plugin
