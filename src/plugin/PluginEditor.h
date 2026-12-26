// Ambika VST - editor. Every synth parameter is a visible knob in the panel
// sections. The modulation matrix, the sequencer and the chord sequencer open as
// full views from the tiles. GPL v3.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <utility>

#include "PluginProcessor.h"
#include "UiLayout.h"

class AmbikaLookAndFeel : public juce::LookAndFeel_V4 {
 public:
  AmbikaLookAndFeel();
  void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos,
                        float start, float end, juce::Slider&) override;
  void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&,
                            bool highlighted, bool down) override;
};

// Firmware sequencer editor (Seq 1, Seq 2 and the note pattern).
class SequenceEditor : public juce::Component {
 public:
  explicit SequenceEditor(AmbikaProcessor& p) : proc(p) {}
  void paint(juce::Graphics&) override;
  void mouseDown(const juce::MouseEvent&) override;
  void mouseDrag(const juce::MouseEvent& e) override;
  void mouseUp(const juce::MouseEvent&) override { dragRow = -1; }
 private:
  void edit(const juce::MouseEvent&, bool initial);
  juce::Rectangle<float> rowArea(int row) const;
  AmbikaProcessor& proc;
  int dragRow = -1;
};

// Chord sequencer grid: one column per step with chord notes, velocity bar and
// step length. The playing step is lit. Click selects a step, dragging the
// selected column changes its velocity.
class ChordGrid : public juce::Component {
 public:
  explicit ChordGrid(AmbikaProcessor& p) : proc(p) {}
  void paint(juce::Graphics&) override;
  void mouseDown(const juce::MouseEvent&) override;
  void mouseDrag(const juce::MouseEvent&) override;
  std::function<void(int)> onSelect;
  int selected = 0;
 private:
  int stepAt(juce::Point<int> p) const;
  AmbikaProcessor& proc;
};

// One knob with its name above and its value below. Either bound to an APVTS
// parameter, or (chord sequencer values) driven by the get/set callbacks.
class KnobCell : public juce::Component {
 public:
  KnobCell(AmbikaProcessor& p, const char* paramId, juce::String name);
  KnobCell(juce::String name, double lo, double hi, std::function<int()> get, std::function<void(int)> set,
           std::function<juce::String(int)> text);
  void resized() override;
  void refresh();  // updates the value text and, for chord values, the knob
  std::function<void(const char*, juce::String)> onTouch;
  juce::Slider& slider() { return knob; }

 private:
  AmbikaProcessor* proc = nullptr;
  juce::String paramId;
  juce::Label nameLabel, valueLabel;
  juce::Slider knob;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
  std::function<int()> getter;
  std::function<void(int)> setter;
  std::function<juce::String(int)> textFn;
};

// Compact tile on the panel that shows a preview and opens its full view.
class PreviewTile : public juce::Component {
 public:
  enum class Kind { matrix, chord, sequencer };
  PreviewTile(AmbikaProcessor& p, Kind k, juce::String caption) : proc(p), kind(k), title(std::move(caption)) {}
  void paint(juce::Graphics&) override;
  void mouseUp(const juce::MouseEvent&) override { if (onOpen) onOpen(); }
  std::function<void()> onOpen;
  Kind kind;

 private:
  AmbikaProcessor& proc;
  juce::String title;
};

class AmbikaEditor : public juce::AudioProcessorEditor, private juce::Timer {
 public:
  explicit AmbikaEditor(AmbikaProcessor&);
  ~AmbikaEditor() override;
  void paint(juce::Graphics&) override;
  void resized() override;

 private:
  enum class View { none, matrix, sequencer, chord };
  void timerCallback() override;
  void openView(View v);
  void layoutMain();
  void refreshPresetBox();
  void selectChordStep(int step);
  int getChordValue(const char* id) const;
  void setChordValue(const char* id, int value);
  juce::String chordValueText(const char* id, int value) const;
  juce::String chordShortName(const char* id) const;
  void setReadout(const char* id, juce::String text);

  AmbikaProcessor& proc;
  AmbikaLookAndFeel lnf;

  // Top bar.
  juce::ComboBox presetBox;
  juce::TextButton prevButton{"<"}, nextButton{">"}, loadButton{"LOAD"}, saveButton{"SAVE"}, randomButton{"RANDOM"};
  juce::Label readout;
  std::unique_ptr<juce::FileChooser> chooser;

  // Transport bar.
  juce::ToggleButton playButton{"PLAY"}, hostButton{"HOST"};
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> playAttachment, hostAttachment;
  std::unique_ptr<KnobCell> bpmKnob;
  PreviewTile matrixTile, chordTile, sequencerTile;

  // Main panel: all parameter knobs, grouped in sections.
  juce::Viewport mainView;   // scrolls the main panel when the window is shorter than the sections
  juce::Component mainPanel;
  int mainContentH = 0;
  std::vector<std::unique_ptr<KnobCell>> sectionKnobs;
  std::vector<juce::String> sectionKnobParam;  // parameter id of each knob cell, same order
  std::vector<std::pair<juce::Rectangle<int>, juce::String>> sectionBoxes;  // boxes (rect, title) in mainPanel coordinates
  std::vector<juce::Rectangle<int>> sectionKnobRects;   // knob cells, in mainPanel coordinates
  juce::TextButton pageButtons[3];  // OSC / ENVELOPE / LFO switch inside the combined block
  int currentPage = 0;
  int layoutMainGrid(int width);    // places sections, knobs and page buttons; returns the content height

  // Full views, shown in the overlay instead of the main panel.
  juce::Component overlay;
  juce::TextButton closeButton{"CLOSE"};
  View currentView = View::none;

  std::vector<std::unique_ptr<juce::ComboBox>> matrixSource, matrixDest;
  std::vector<std::unique_ptr<juce::Slider>> matrixAmount;
  std::vector<std::unique_ptr<juce::Label>> matrixLabels;
  std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> matrixAttachments;
  std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> matrixSliderAttachments;

  SequenceEditor sequenceEditor{proc};
  std::vector<std::unique_ptr<KnobCell>> sequencerKnobs;

  ChordGrid chordGrid{proc};
  std::vector<std::unique_ptr<KnobCell>> chordKnobs;
  juce::ComboBox chordPresetBox;
  juce::TextButton chordPrev{"<"}, chordNext{">"}, chordReset{"RESET PRESET"};
  juce::Label chordInfo;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> chordPresetAttachment;
  int selectedStep = 0;

  // LEDs (voicecards and LFOs), as in the hardware.
  std::array<float, 6> ledLevels{};
  std::array<float, 3> lfoLeds{};

};
