// Ambika VST - front panel layout. Every synth parameter is reachable as a knob
// in one of these small submenus; tools/preset_test checks that none is missing.
// GPL v3.
#pragma once

#include <array>
#include <cstring>
#include <vector>

namespace ambika_plugin {

// Knobs per submenu. Four keeps each submenu to one row of large knobs.
constexpr int kKnobsPerSubpage = 4;

// Ids starting with "chord:" are chord sequencer values, not APVTS parameters.
inline bool isChordId(const char* id) { return id != nullptr && std::strncmp(id, "chord:", 6) == 0; }

struct UiSubpage {
  const char* title;
  std::array<const char*, kKnobsPerSubpage> params;  // nullptr = empty slot
};

struct UiPage {
  const char* button;
  std::vector<UiSubpage> subpages;
};

// Setup knobs next to the preset box (always visible).
inline const std::vector<const char*>& panelParams() {
  static const std::vector<const char*> ids = {"board", "output", "stereo", "noise", "voices"};
  return ids;
}

inline const std::vector<UiPage>& uiPages() {
  static const std::vector<UiPage> pages = [] {
    std::vector<UiPage> p = {
      {"OSC", {
        {"osc 1", {"osc1_shape", "osc1_param", "osc1_range", "osc1_tune"}},
        {"osc 2", {"osc2_shape", "osc2_param", "osc2_range", "osc2_tune"}}}},
      {"MIXER", {
        {"mix", {"mix_balance", "mix_op", "mix_amount", "noise_level"}},
        {"sub & dirt", {"sub_shape", "sub_level", "fuzz", "crush"}}}},
      {"FILTER", {
        {"filter", {"cutoff", "resonance", "filter_mode", "drive"}},
        {"filter mod", {"filter_env", "filter_lfo", nullptr, nullptr}}}},
      {"ENV/LFO", {
        {"envelope 1", {"env1_attack", "env1_decay", "env1_sustain", "env1_release"}},
        {"envelope 2", {"env2_attack", "env2_decay", "env2_sustain", "env2_release"}},
        {"envelope 3", {"env3_attack", "env3_decay", "env3_sustain", "env3_release"}},
        {"lfo 1", {"lfo1_shape", "lfo1_rate", "lfo1_sync", nullptr}},
        {"lfo 2", {"lfo2_shape", "lfo2_rate", "lfo2_sync", nullptr}},
        {"lfo 3", {"lfo3_shape", "lfo3_rate", "lfo3_sync", nullptr}},
        {"voice lfo (lfo 4)", {"vlfo_shape", "vlfo_rate", nullptr, nullptr}}}},
      {"MATRIX", {}},
      {"MODIF.", {
        {"modifier 1", {"modif1_in1", "modif1_in2", "modif1_op", nullptr}},
        {"modifier 2", {"modif2_in1", "modif2_in2", "modif2_op", nullptr}},
        {"modifier 3", {"modif3_in1", "modif3_in2", "modif3_op", nullptr}},
        {"modifier 4", {"modif4_in1", "modif4_in2", "modif4_op", nullptr}}}},
      {"PART", {
        {"tuning", {"volume", "octave", "tuning", "spread"}},
        {"voicing", {"raga", "legato", "portamento", "poly_mode"}},
        {"arpeggiator", {"arp_mode", "arp_dir", "arp_range", "arp_pattern"}},
        {"arp grid", {"arp_grid", "seq1_len", "seq2_len", "patt_len"}},
        {"clock", {"clock_src", "bpm", "groove", "groove_amt"}},
        {"latch & midi", {"latch", "midi_ch", nullptr, nullptr}}}},
      {"SEQ", {
        {"firmware steps", {nullptr, nullptr, nullptr, nullptr}}}},
      {"CHORD", {
        {"step & notes 1-3", {"chord:step", "chord:n1", "chord:n2", "chord:n3"}},
        {"notes 4-6 & velocity", {"chord:n4", "chord:n5", "chord:n6", "chord:vel"}},
        {"length & octave", {"chord:len", "chord:slen", "seq_oct", "seq_on"}}}},
    };
    // Modulation matrix: one submenu per slot (source, destination, amount).
    static const char* const kMatrix[14][3] = {
        {"mod1_src", "mod1_dst", "mod1_amt"},
        {"mod2_src", "mod2_dst", "mod2_amt"},
        {"mod3_src", "mod3_dst", "mod3_amt"},
        {"mod4_src", "mod4_dst", "mod4_amt"},
        {"mod5_src", "mod5_dst", "mod5_amt"},
        {"mod6_src", "mod6_dst", "mod6_amt"},
        {"mod7_src", "mod7_dst", "mod7_amt"},
        {"mod8_src", "mod8_dst", "mod8_amt"},
        {"mod9_src", "mod9_dst", "mod9_amt"},
        {"mod10_src", "mod10_dst", "mod10_amt"},
        {"mod11_src", "mod11_dst", "mod11_amt"},
        {"mod12_src", "mod12_dst", "mod12_amt"},
        {"mod13_src", "mod13_dst", "mod13_amt"},
        {"mod14_src", "mod14_dst", "mod14_amt"},
    };
    static const char* const kMatrixTitles[14] = {
        "modulation 1", "modulation 2", "modulation 3", "modulation 4", "modulation 5", "modulation 6", "modulation 7", "modulation 8", "modulation 9", "modulation 10", "modulation 11", "modulation 12", "modulation 13", "modulation 14"};
    for (int i = 0; i < 14; ++i)
      p[4].subpages.push_back({kMatrixTitles[i], {kMatrix[i][0], kMatrix[i][1], kMatrix[i][2], nullptr}});
    return p;
  }();
  return pages;
}

}  // namespace ambika_plugin
