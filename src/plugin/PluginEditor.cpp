// Ambika VST - editor. GPL v3.

#include "PluginEditor.h"

#include "Presets.h"

using namespace ambika_plugin;

namespace {
const juce::Colour kPanel(0xff1d1f22);
const juce::Colour kPanelLight(0xff2a2d31);
const juce::Colour kInk(0xffd8d4cb);
const juce::Colour kInkDim(0xff8e8a82);
const juce::Colour kAccent(0xffe2463a);   // LED red
const juce::Colour kLcdBack(0xff2747c4);
const juce::Colour kLcdInk(0xffe9f0ff);

const int kWidth = 980;
const int kHeight = 520;
}  // namespace

// ------------------------------------------------------------ look & feel --
AmbikaLookAndFeel::AmbikaLookAndFeel() {
  setColour(juce::ComboBox::backgroundColourId, kPanelLight);
  setColour(juce::ComboBox::textColourId, kInk);
  setColour(juce::ComboBox::outlineColourId, juce::Colours::black);
  setColour(juce::PopupMenu::backgroundColourId, kPanelLight);
  setColour(juce::PopupMenu::textColourId, kInk);
  setColour(juce::PopupMenu::highlightedBackgroundColourId, kAccent.darker(0.3f));
  setColour(juce::TextButton::textColourOffId, kInk);
  setColour(juce::TextButton::textColourOnId, kInk);
  setColour(juce::Label::textColourId, kInk);
  setColour(juce::Slider::textBoxTextColourId, kInk);
}

void AmbikaLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float start, float end, juce::Slider&) {
  auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                       static_cast<float>(w), static_cast<float>(h)).reduced(4.0f);
  float size = juce::jmin(bounds.getWidth(), bounds.getHeight());
  auto r = juce::Rectangle<float>(size, size).withCentre(bounds.getCentre());
  // Scale ticks.
  g.setColour(kInkDim.withAlpha(0.6f));
  for (int i = 0; i <= 10; ++i) {
    float a = start + (end - start) * i / 10.0f;
    auto p1 = r.getCentre().getPointOnCircumference(size * 0.5f, a);
    auto p2 = r.getCentre().getPointOnCircumference(size * 0.5f - 3.0f, a);
    g.drawLine({p1, p2}, 1.0f);
  }
  auto knob = r.reduced(size * 0.14f);
  g.setGradientFill(juce::ColourGradient(juce::Colour(0xff4a4d52), knob.getX(), knob.getY(),
                                         juce::Colour(0xff0e0f10), knob.getRight(), knob.getBottom(), false));
  g.fillEllipse(knob);
  g.setColour(juce::Colours::black);
  g.drawEllipse(knob, 1.2f);
  auto cap = knob.reduced(knob.getWidth() * 0.18f);
  g.setGradientFill(juce::ColourGradient(juce::Colour(0xff34373b), cap.getX(), cap.getY(),
                                         juce::Colour(0xff17181a), cap.getRight(), cap.getBottom(), false));
  g.fillEllipse(cap);
  float angle = start + pos * (end - start);
  auto c = knob.getCentre();
  g.setColour(kInk);
  g.drawLine({c.getPointOnCircumference(knob.getWidth() * 0.12f, angle),
              c.getPointOnCircumference(knob.getWidth() * 0.48f, angle)}, 2.2f);
}

void AmbikaLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                             bool highlighted, bool down) {
  auto r = b.getLocalBounds().toFloat().reduced(1.0f);
  g.setColour(down ? juce::Colour(0xff111213) : (highlighted ? juce::Colour(0xff3a3d42) : juce::Colour(0xff2c2f33)));
  g.fillRoundedRectangle(r, 3.0f);
  g.setColour(juce::Colours::black);
  g.drawRoundedRectangle(r, 3.0f, 1.0f);
}

// -------------------------------------------------------------------- LCD --
void LcdDisplay::paint(juce::Graphics& g) {
  auto r = getLocalBounds().toFloat();
  g.setColour(juce::Colour(0xff0c0d0e));
  g.fillRoundedRectangle(r, 4.0f);
  auto screen = r.reduced(8.0f);
  g.setGradientFill(juce::ColourGradient(kLcdBack.brighter(0.15f), screen.getX(), screen.getY(),
                                         kLcdBack.darker(0.25f), screen.getX(), screen.getBottom(), false));
  g.fillRect(screen);
  // Character cells (5x8 dot matrix look).
  const int cols = 40;
  float cw = screen.getWidth() / cols;
  float ch = screen.getHeight() / 2.0f;
  // Monospace glyphs are ~0.6 em wide: size the font so one fits a cell.
  float fontHeight = juce::jmin(ch * 0.62f, (cw - 2.0f) / 0.62f);
  juce::Font font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), fontHeight, juce::Font::bold));
  g.setFont(font);
  for (int row = 0; row < 2; ++row) {
    const juce::String& line = row == 0 ? line1 : line2;
    for (int c = 0; c < cols; ++c) {
      auto cell = juce::Rectangle<float>(screen.getX() + c * cw, screen.getY() + row * ch, cw, ch).reduced(1.0f, 4.0f);
      const bool inCursor = cursor >= 0 && row == cursor / 4 && c >= (cursor % 4) * 10 && c < (cursor % 4) * 10 + 9;
      g.setColour(inCursor ? kLcdInk : kLcdBack.brighter(0.08f));
      g.fillRect(cell);
      if (c < line.length() && line[c] != ' ') {
        g.setColour(inCursor ? kLcdBack.darker(0.2f) : kLcdInk);
        float baseline = cell.getCentreY() + font.getAscent() * 0.5f - font.getDescent() * 0.35f;
        g.drawSingleLineText(line.substring(c, c + 1), juce::roundToInt(cell.getCentreX()),
                             juce::roundToInt(baseline), juce::Justification::horizontallyCentred);
      }
    }
  }
}

void LcdDisplay::mouseDown(const juce::MouseEvent& e) {
  auto screen = getLocalBounds().toFloat().reduced(8.0f);
  int col = static_cast<int>((e.position.x - screen.getX()) / (screen.getWidth() / 40.0f));
  int row = e.position.y < screen.getCentreY() ? 0 : 1;
  if (col < 0 || col >= 40 || col % 10 == 9) return;
  if (onCellClicked) onCellClicked(row * 4 + col / 10);
}

// ---------------------------------------------------------------- encoder --
void EncoderKnob::paint(juce::Graphics& g) {
  auto r = getLocalBounds().toFloat();
  auto knob = juce::Rectangle<float>(juce::jmin(r.getWidth(), r.getHeight()) - 6.0f,
                                     juce::jmin(r.getWidth(), r.getHeight()) - 6.0f).withCentre(r.getCentre());
  auto c = knob.getCentre();
  float radius = knob.getWidth() * 0.5f;
  // Knurled skirt.
  g.setColour(juce::Colour(0xff0b0c0d));
  g.fillEllipse(knob);
  g.setColour(juce::Colour(0xff3c3f44));
  for (int i = 0; i < 36; ++i) {
    float a = angle + i * juce::MathConstants<float>::twoPi / 36.0f;
    g.drawLine({c.getPointOnCircumference(radius - 1.0f, a), c.getPointOnCircumference(radius - 6.0f, a)}, 1.4f);
  }
  auto cap = knob.reduced(radius * 0.22f);
  if (pressed) cap = cap.reduced(1.5f);
  g.setGradientFill(juce::ColourGradient(juce::Colour(0xff8d9096), cap.getX(), cap.getY(),
                                         juce::Colour(0xff2b2d31), cap.getRight(), cap.getBottom(), false));
  g.fillEllipse(cap);
  g.setColour(juce::Colours::black.withAlpha(0.6f));
  g.drawEllipse(cap, 1.0f);
  // Dimple.
  auto dimple = juce::Rectangle<float>(7.0f, 7.0f).withCentre(c.getPointOnCircumference(cap.getWidth() * 0.32f, angle));
  g.setColour(juce::Colour(0xff1a1b1d));
  g.fillEllipse(dimple);
}

void EncoderKnob::mouseDown(const juce::MouseEvent& e) {
  lastY = e.getPosition().y;
  dragAccumulator = 0.0f;
  dragged = false;
  pressed = true;
  repaint();
}

void EncoderKnob::mouseDrag(const juce::MouseEvent& e) {
  int dy = lastY - e.getPosition().y;
  lastY = e.getPosition().y;
  dragAccumulator += static_cast<float>(dy);
  if (std::abs(e.getDistanceFromDragStart()) > 3) { dragged = true; pressed = false; }
  const float pixelsPerStep = 7.0f;
  while (std::abs(dragAccumulator) >= pixelsPerStep) {
    int step = dragAccumulator > 0 ? 1 : -1;
    dragAccumulator -= step * pixelsPerStep;
    angle += step * 0.2f;
    if (onTurn) onTurn(step);
  }
  repaint();
}

void EncoderKnob::mouseUp(const juce::MouseEvent&) {
  if (!dragged && onPush) onPush();
  pressed = false;
  repaint();
}

void EncoderKnob::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) {
  wheelAccumulator += (w.isReversed ? -w.deltaY : w.deltaY) * 8.0f;
  while (std::abs(wheelAccumulator) >= 1.0f) {
    int step = wheelAccumulator > 0 ? 1 : -1;
    wheelAccumulator -= static_cast<float>(step);
    angle += step * 0.2f;
    if (onTurn) onTurn(step);
  }
  repaint();
}

// ------------------------------------------------------- sequence editor --
juce::Rectangle<float> SequenceEditor::rowArea(int row) const {
  auto r = getLocalBounds().toFloat().reduced(4.0f).withTrimmedLeft(46.0f);
  const float h[4] = {38.0f, 38.0f, 46.0f, 14.0f};
  float y = r.getY();
  for (int i = 0; i < row; ++i) y += h[i] + 6.0f;
  return {r.getX(), y, r.getWidth(), h[row]};
}

void SequenceEditor::paint(juce::Graphics& g) {
  g.setColour(juce::Colour(0xff141516));
  g.fillRoundedRectangle(getLocalBounds().toFloat(), 4.0f);
  auto& st = proc.state();
  int lengths[3] = {juce::roundToInt(st.getRawParameterValue("seq1_len")->load()),
                    juce::roundToInt(st.getRawParameterValue("seq2_len")->load()),
                    juce::roundToInt(st.getRawParameterValue("patt_len")->load())};
  const char* names[4] = {"SEQ1", "SEQ2", "NOTE", "G/L"};
  g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
  for (int row = 0; row < 4; ++row) {
    auto area = rowArea(row);
    g.setColour(kInkDim);
    g.drawText(names[row], juce::Rectangle<float>(4.0f, area.getY(), 42.0f, area.getHeight()),
               juce::Justification::centredLeft);
    int seq = row < 2 ? row : 2;
    int playing = (proc.seqStep[static_cast<size_t>(seq)].load() + lengths[seq] - 1) % juce::jmax(1, lengths[seq]);
    float w = area.getWidth() / 16.0f;
    for (int s = 0; s < 16; ++s) {
      auto cell = juce::Rectangle<float>(area.getX() + s * w, area.getY(), w, area.getHeight()).reduced(1.5f, 0.0f);
      bool active = s < lengths[seq];
      g.setColour(active ? juce::Colour(0xff222427) : juce::Colour(0xff17181a));
      g.fillRect(cell);
      if (s == playing && active) {
        g.setColour(kAccent.withAlpha(0.25f));
        g.fillRect(cell);
      }
      juce::Colour bar = active ? kInk : kInkDim.withAlpha(0.4f);
      if (row < 2) {
        float v = proc.getSequenceByte(row * 16 + s) / 255.0f;
        g.setColour(bar);
        g.fillRect(cell.withTop(cell.getBottom() - v * cell.getHeight()));
      } else if (row == 2) {
        int note = proc.getSequenceByte(32 + s * 2) & 0x7f;
        int rel = juce::jlimit(-24, 24, note - 60);
        float y = cell.getCentreY() - rel / 24.0f * (cell.getHeight() * 0.5f - 3.0f);
        g.setColour(kInkDim.withAlpha(0.3f));
        g.drawHorizontalLine(static_cast<int>(cell.getCentreY()), cell.getX(), cell.getRight());
        g.setColour(bar);
        g.fillRect(juce::Rectangle<float>(cell.getX() + 1, y - 2.5f, cell.getWidth() - 2, 5.0f));
        g.setFont(juce::FontOptions(9.0f));
        g.drawText(juce::MidiMessage::getMidiNoteName(note, true, true, 4), cell.withHeight(11.0f),
                   juce::Justification::centred);
      } else {
        bool gate = proc.getSequenceByte(32 + s * 2) & 0x80;
        bool legato = proc.getSequenceByte(33 + s * 2) & 0x80;
        auto left = cell.withWidth(cell.getWidth() * 0.5f).reduced(2.0f, 2.0f);
        auto right = left.withX(left.getRight() + 4.0f);
        g.setColour(gate ? kAccent : juce::Colour(0xff3a1714));
        g.fillEllipse(left.withSizeKeepingCentre(8.0f, 8.0f));
        g.setColour(legato ? juce::Colour(0xff58c26a) : juce::Colour(0xff17301b));
        g.fillEllipse(right.withSizeKeepingCentre(8.0f, 8.0f));
      }
    }
  }
  g.setColour(kInkDim);
  g.setFont(juce::FontOptions(10.0f));
  g.drawText("drag bars to edit  |  note row: drag pitch  |  G/L: left dot = gate, right dot = legato",
             getLocalBounds().removeFromBottom(14).toFloat(), juce::Justification::centred);
}

void SequenceEditor::mouseDown(const juce::MouseEvent& e) {
  dragRow = -1;
  for (int r = 0; r < 4; ++r)
    if (rowArea(r).contains(e.position)) dragRow = r;
  edit(e, true);
}

void SequenceEditor::mouseDrag(const juce::MouseEvent& e) { edit(e, false); }

void SequenceEditor::edit(const juce::MouseEvent& e, bool initial) {
  if (dragRow < 0) return;
  auto area = rowArea(dragRow);
  int s = juce::jlimit(0, 15, static_cast<int>((e.position.x - area.getX()) / (area.getWidth() / 16.0f)));
  float rel = juce::jlimit(0.0f, 1.0f, (area.getBottom() - e.position.y) / area.getHeight());
  if (dragRow < 2) {
    proc.setSequenceByte(dragRow * 16 + s, static_cast<uint8_t>(juce::roundToInt(rel * 255.0f)));
  } else if (dragRow == 2) {
    int note = 60 + juce::roundToInt((rel - 0.5f) * 48.0f);
    uint8_t old = proc.getSequenceByte(32 + s * 2);
    proc.setSequenceByte(32 + s * 2, static_cast<uint8_t>((old & 0x80) | juce::jlimit(0, 127, note)));
  } else if (initial) {
    float w = area.getWidth() / 16.0f;
    bool leftHalf = (e.position.x - area.getX() - s * w) < w * 0.5f;
    if (leftHalf) {
      uint8_t v = proc.getSequenceByte(32 + s * 2);
      proc.setSequenceByte(32 + s * 2, v ^ 0x80);
    } else {
      uint8_t v = proc.getSequenceByte(33 + s * 2);
      proc.setSequenceByte(33 + s * 2, v ^ 0x80);
    }
  }
  repaint();
}

// ----------------------------------------------------------- chord grid --
namespace {
const int kNoteTop = 6;     // chord notes are listed from here, 12 px per row
const int kVelocityTop = 96;
}  // namespace

void ChordGrid::paint(juce::Graphics& g) {
  auto r = getLocalBounds().toFloat();
  g.setColour(juce::Colour(0xff111213));
  g.fillRoundedRectangle(r, 6.0f);
  const auto seq = proc.chordSequence();
  const int playing = proc.chordPlaybackStep();
  const float colW = r.getWidth() / static_cast<float>(ambika::kChordSteps);
  const float barBottom = r.getHeight() - 34.0f;
  for (int i = 0; i < ambika::kChordSteps; ++i) {
    auto col = juce::Rectangle<float>(i * colW + 2.0f, 2.0f, colW - 4.0f, r.getHeight() - 4.0f);
    const bool active = i < seq.length;
    g.setColour(active ? juce::Colour(0xff1f2226) : juce::Colour(0xff161718));
    g.fillRoundedRectangle(col, 4.0f);
    if (i == playing) {
      g.setColour(kAccent.withAlpha(0.22f));
      g.fillRoundedRectangle(col, 4.0f);
    }
    const ambika::ChordStep& st = seq.step[i];
    // Chord notes, one row per note.
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    int row = 0;
    for (uint8_t note : st.note) {
      if (!note) continue;
      g.setColour(active ? kInk : kInkDim.withAlpha(0.5f));
      g.drawText(juce::MidiMessage::getMidiNoteName(note, true, true, 4),
                 juce::Rectangle<float>(col.getX(), kNoteTop + row * 12.0f, col.getWidth(), 12.0f),
                 juce::Justification::centred);
      ++row;
    }
    // Velocity bar.
    const float span = barBottom - kVelocityTop;
    const float h = span * st.velocity / 127.0f;
    g.setColour(i == selected ? kAccent : kInkDim.withAlpha(0.7f));
    g.fillRect(juce::Rectangle<float>(col.getX() + 6.0f, barBottom - h, col.getWidth() - 12.0f, h));
    // Step length: one square per tick.
    const float sq = (col.getWidth() - 10.0f) / ambika::kChordMaxLength;
    for (int k = 0; k < st.length; ++k) {
      g.setColour(kInkDim);
      g.fillRect(juce::Rectangle<float>(col.getX() + 5.0f + k * sq, barBottom + 6.0f, sq - 2.0f, 6.0f));
    }
    // Step number.
    g.setColour(i == selected ? kInk : kInkDim);
    g.setFont(juce::FontOptions(10.0f));
    g.drawText(juce::String(i + 1), juce::Rectangle<float>(col.getX(), r.getHeight() - 16.0f, col.getWidth(), 14.0f),
               juce::Justification::centred);
    if (i == selected) {
      g.setColour(kInk);
      g.drawRoundedRectangle(col.reduced(1.0f), 4.0f, 1.5f);
    }
  }
}

int ChordGrid::stepAt(juce::Point<int> p) const {
  const float colW = getWidth() / static_cast<float>(ambika::kChordSteps);
  int s = static_cast<int>(p.x / colW);
  return s >= 0 && s < ambika::kChordSteps ? s : -1;
}

void ChordGrid::mouseDown(const juce::MouseEvent& e) {
  int s = stepAt(e.getPosition());
  if (s < 0) return;
  selected = s;
  if (onSelect) onSelect(s);
  repaint();
}

void ChordGrid::mouseDrag(const juce::MouseEvent& e) {
  // Dragging the selected column sets its velocity.
  const float barBottom = getHeight() - 34.0f;
  const float span = barBottom - kVelocityTop;
  const float v = 127.0f * (barBottom - e.position.y) / span;
  const int velocity = juce::jlimit(1, 127, juce::roundToInt(v));
  const int step = selected;
  proc.editChordSequence([step, velocity](ambika::ChordSequence& seq) { seq.step[step].velocity = static_cast<uint8_t>(velocity); });
  repaint();
}

// ----------------------------------------------------------------- editor --
AmbikaEditor::AmbikaEditor(AmbikaProcessor& p)
    : AudioProcessorEditor(&p), proc(p), seqEditor(p), chordGrid(p) {
  setLookAndFeel(&lnf);
  pages = uiPages();
  currentSub.assign(pages.size(), 0);

  addAndMakeVisible(lcd);
  lcd.onCellClicked = [this](int cell) { setCursorCell(cell); };
  addAndMakeVisible(encoder);
  encoder.onTurn = [this](int steps) { encoderTurn(steps); };
  encoder.onPush = [this] { encoderPush(); };
  encoderLabel.setText("PUSH", juce::dontSendNotification);
  encoderLabel.setJustificationType(juce::Justification::centred);
  encoderLabel.setFont(juce::FontOptions(9.0f, juce::Font::bold));
  encoderLabel.setColour(juce::Label::textColourId, kInkDim);
  addAndMakeVisible(encoderLabel);
  pageTitle.setFont(juce::FontOptions(12.0f, juce::Font::bold));
  pageTitle.setColour(juce::Label::textColourId, kInkDim);
  addAndMakeVisible(pageTitle);

  for (size_t i = 0; i < kKnobsPerSubpage; ++i) {
    auto& k = knobs[i];
    k.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    k.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    k.setMouseDragSensitivity(220);
    addAndMakeVisible(k);
    auto& l = knobLabels[i];
    l.setJustificationType(juce::Justification::centred);
    l.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    addAndMakeVisible(l);
    auto& vl = knobValues[i];
    vl.setJustificationType(juce::Justification::centred);
    vl.setFont(juce::FontOptions(11.0f));
    vl.setColour(juce::Label::textColourId, kInkDim);
    addAndMakeVisible(vl);
  }
  for (size_t i = 0; i < pages.size(); ++i) {
    auto b = std::make_unique<juce::TextButton>(pages[i].button);
    b->onClick = [this, i] { selectPage(static_cast<int>(i), true); };
    addAndMakeVisible(*b);
    pageButtons.push_back(std::move(b));
  }
  addChildComponent(seqEditor);
  addChildComponent(chordGrid);
  chordGrid.onSelect = [this](int s) { selectChordStep(s); };
  chordInfo.setFont(juce::FontOptions(10.0f, juce::Font::bold));
  chordInfo.setColour(juce::Label::textColourId, kInkDim);
  addAndMakeVisible(chordInfo);
  addChildComponent(resetChordButton);
  resetChordButton.onClick = [this] { proc.resetChordSequence(); };

  // Right panel.
  addAndMakeVisible(presetBox);
  refreshPresetBox();
  presetBox.onChange = [this] {
    int id = presetBox.getSelectedId();
    if (id > 0) proc.loadPreset(id - 1);
  };
  for (auto* b : {&prevButton, &nextButton, &loadButton, &saveButton, &randomButton}) addAndMakeVisible(*b);
  prevButton.onClick = [this] {
    int n = proc.getNumPrograms();
    proc.loadPreset((proc.getCurrentProgram() + n - 1) % n);
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
  };
  nextButton.onClick = [this] {
    int n = proc.getNumPrograms();
    proc.loadPreset((proc.getCurrentProgram() + 1) % n);
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
  };
  randomButton.onClick = [this] { proc.randomizePatch(); };
  saveButton.onClick = [this] {
    chooser = std::make_unique<juce::FileChooser>("Save Ambika patch", juce::File(), "*.ambk");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                         [this](const juce::FileChooser& fc) {
                           auto f = fc.getResult();
                           if (f != juce::File()) proc.savePatchFile(f.withFileExtension("ambk"));
                         });
  };
  loadButton.onClick = [this] {
    chooser = std::make_unique<juce::FileChooser>("Load Ambika patch", juce::File(), "*.ambk;*.pro;*.PRO;*.syx;*.mul;*.MUL");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                         [this](const juce::FileChooser& fc) {
                           auto f = fc.getResult();
                           if (f.existsAsFile()) proc.loadPatchFile(f);
                         });
  };

  boardBox.addItemList({"SMR4  (LM13700 4-pole LP)", "4P  (SSM2164 4-pole multimode)", "SVF  (SSM2164 2-pole multimode)"}, 1);
  addAndMakeVisible(boardBox);
  boardAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state(), pid::board, boardBox);

  const char* setupIds[4] = {pid::output, pid::spread, pid::noise, pid::voices};
  const char* setupNames[4] = {"OUTPUT", "STEREO", "HISS", "VOICES"};
  for (size_t i = 0; i < 4; ++i) {
    auto& k = setupKnobs[i];
    k.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    k.setTextBoxStyle(juce::Slider::TextBoxBelow, true, 60, 14);
    k.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(k);
    setupAttachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.state(), setupIds[i], k);
    setupLabels[i].setText(setupNames[i], juce::dontSendNotification);
    setupLabels[i].setJustificationType(juce::Justification::centred);
    setupLabels[i].setFont(juce::FontOptions(10.0f, juce::Font::bold));
    setupLabels[i].setColour(juce::Label::textColourId, kInkDim);
    addAndMakeVisible(setupLabels[i]);
  }

  setSize(kWidth, kHeight);
  selectPage(0, false);
  startTimerHz(30);
}

AmbikaEditor::~AmbikaEditor() {
  stopTimer();
  for (auto& a : knobAttachments) a.reset();
  setLookAndFeel(nullptr);
}

void AmbikaEditor::refreshPresetBox() {
  presetBox.clear(juce::dontSendNotification);
  auto* root = presetBox.getRootMenu();
  juce::String currentBank;
  juce::PopupMenu sub;
  auto flush = [&] {
    if (currentBank.isNotEmpty()) root->addSubMenu(currentBank + "  (" + juce::String(sub.getNumItems()) + ")", sub);
    sub = juce::PopupMenu();
  };
  for (int i = 0; i < proc.getNumPrograms(); ++i) {
    juce::String bank = proc.getProgramBank(i);
    if (bank != currentBank) { flush(); currentBank = bank; }
    juce::String name = proc.getProgramName(i).fromLastOccurrenceOf(" / ", false, false);
    sub.addItem(i + 1, juce::String(i + 1).paddedLeft('0', 4) + "  " + name);
  }
  flush();
  presetBox.setTextWhenNothingSelected("Presets");
  presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
}

bool AmbikaEditor::onChordPage() const { return pages[static_cast<size_t>(currentPage)].button == "CHORD"; }

const UiSubpage& AmbikaEditor::currentSubpage() const {
  return pages[static_cast<size_t>(currentPage)].subpages[static_cast<size_t>(currentPageSub())];
}

void AmbikaEditor::setCursorCell(int cell) {
  cursorCell = juce::jlimit(0, kKnobsPerSubpage - 1, cell);
  lcd.setCursor(pages[static_cast<size_t>(currentPage)].button == "SEQ" ? -1 : cursorCell);
}

// Chord sequencer values as the knobs see them. The step is selected from the
// grid or by the "step" knob; everything else edits the selected step.
namespace {
juce::String chordKey(const char* id) { return juce::String(id).substring(6); }  // after "chord:"
}

int AmbikaEditor::getChordValue(const char* id) const {
  const juce::String key = chordKey(id);
  if (key == "step") return selectedStep;
  const auto seq = proc.chordSequence();
  if (key == "slen") return seq.length;
  const ambika::ChordStep& st = seq.step[selectedStep];
  if (key == "vel") return st.velocity;
  if (key == "len") return st.length;
  if (key.startsWithChar('n')) return st.note[static_cast<size_t>(key.substring(1).getIntValue() - 1)];
  return 0;
}

void AmbikaEditor::setChordValue(const char* id, int value) {
  const juce::String key = chordKey(id);
  if (key == "step") { selectChordStep(juce::jlimit(0, ambika::kChordSteps - 1, value)); return; }
  const int step = selectedStep;
  proc.editChordSequence([key, value, step](ambika::ChordSequence& seq) {
    ambika::ChordStep& st = seq.step[step];
    if (key == "slen") seq.length = static_cast<uint8_t>(juce::jlimit(1, static_cast<int>(ambika::kChordSteps), value));
    else if (key == "vel") st.velocity = static_cast<uint8_t>(juce::jlimit(1, 127, value));
    else if (key == "len") st.length = static_cast<uint8_t>(juce::jlimit(1, static_cast<int>(ambika::kChordMaxLength), value));
    else if (key.startsWithChar('n')) st.note[static_cast<size_t>(key.substring(1).getIntValue() - 1)] = static_cast<uint8_t>(juce::jlimit(0, 127, value));
  });
}

void AmbikaEditor::selectChordStep(int step) {
  selectedStep = juce::jlimit(0, ambika::kChordSteps - 1, step);
  chordGrid.selected = selectedStep;
  chordGrid.repaint();
}

juce::String AmbikaEditor::chordShortName(const char* id) const {
  const juce::String key = chordKey(id);
  if (key == "step") return "STEP";
  if (key == "slen") return "SEQ LEN";
  if (key == "vel") return "VELO";
  if (key == "len") return "LENGTH";
  return "NOTE " + key.substring(1);
}

juce::String AmbikaEditor::chordValueText(const char* id, int value) const {
  const juce::String key = chordKey(id);
  if (key == "step") return juce::String(value + 1);
  if (key == "slen") return juce::String(value) + " steps";
  if (key == "vel") return juce::String(value);
  if (key == "len") return juce::String(value) + (value == 1 ? " tick" : " ticks");
  return value == 0 ? juce::String("off") : juce::MidiMessage::getMidiNoteName(value, true, true, 4);
}

void AmbikaEditor::encoderPush() {
  const auto& sp = currentSubpage();
  for (int n = 1; n <= kKnobsPerSubpage; ++n) {
    int c = (cursorCell + n) % kKnobsPerSubpage;
    if (sp.params[static_cast<size_t>(c)] != nullptr) { setCursorCell(c); return; }
  }
}

void AmbikaEditor::encoderTurn(int steps) {
  // On the sequencer page (no parameter cells) the encoder browses programs.
  if (pages[static_cast<size_t>(currentPage)].button == "SEQ") {
    int n = proc.getNumPrograms();
    proc.loadPreset(((proc.getCurrentProgram() + steps) % n + n) % n);
    return;
  }
  const char* id = currentSubpage().params[static_cast<size_t>(cursorCell)];
  if (id == nullptr) return;
  if (isChordId(id)) {
    int v = getChordValue(id);
    int nv = v + steps;
    if (chordKey(id) == "step") nv = juce::jlimit(0, ambika::kChordSteps - 1, nv);
    if (nv != v) setChordValue(id, nv);
    return;
  }
  auto* param = proc.state().getParameter(id);
  const ParamDef* def = findParam(id);
  if (param == nullptr || def == nullptr) return;
  int v = juce::roundToInt(param->convertFrom0to1(param->getValue()));
  int nv = juce::jlimit(def->minValue, def->maxValue, v + steps);
  if (nv == v) return;
  param->beginChangeGesture();
  param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(nv)));
  param->endChangeGesture();
  touchedParam = def;
  touchedTicks = 45;
}

void AmbikaEditor::selectPage(int page, bool cycle) {
  if (cycle && page == currentPage && pages[static_cast<size_t>(page)].subpages.size() > 1) {
    auto& sub = currentSub[static_cast<size_t>(page)];
    sub = (sub + 1) % static_cast<int>(pages[static_cast<size_t>(page)].subpages.size());
  }
  currentPage = page;
  const bool seq = pages[static_cast<size_t>(page)].button == "SEQ";
  const bool chord = onChordPage();
  seqEditor.setVisible(seq);
  chordGrid.setVisible(chord);
  resetChordButton.setVisible(chord);
  for (auto& k : knobs) k.setVisible(!seq);
  for (auto& l : knobLabels) l.setVisible(!seq);
  for (auto& l : knobValues) l.setVisible(!seq);
  attachKnobs();
  if (currentSubpage().params[static_cast<size_t>(cursorCell)] == nullptr) cursorCell = 0;
  setCursorCell(cursorCell);
  resized();
  updateLcd();
  repaint();
}

void AmbikaEditor::attachKnobs() {
  const auto& sp = currentSubpage();
  pageTitle.setText(juce::String(sp.title).toUpperCase(), juce::dontSendNotification);
  touchedParam = nullptr;
  for (size_t i = 0; i < kKnobsPerSubpage; ++i) {
    knobAttachments[i].reset();
    const char* id = sp.params[i];
    auto& k = knobs[i];
    k.onDragStart = nullptr;
    k.onValueChange = nullptr;
    if (id == nullptr) {
      k.setEnabled(false);
      k.setAlpha(0.25f);
      knobLabels[i].setText({}, juce::dontSendNotification);
      continue;
    }
    k.setEnabled(true);
    k.setAlpha(1.0f);
    if (isChordId(id)) {
      // Chord values are not APVTS parameters: the knob writes them directly.
      const juce::String key = chordKey(id);
      double lo = 0, hi = 127;
      if (key == "step") hi = ambika::kChordSteps - 1;
      else if (key == "slen") { lo = 1; hi = ambika::kChordSteps; }
      else if (key == "vel") { lo = 1; hi = 127; }
      else if (key == "len") { lo = 1; hi = ambika::kChordMaxLength; }
      k.setRange(lo, hi, 1.0);
      k.setValue(getChordValue(id), juce::dontSendNotification);
      k.onDragStart = [this, i] { setCursorCell(static_cast<int>(i)); };
      k.onValueChange = [this, id, &k] { setChordValue(id, juce::roundToInt(k.getValue())); };
      knobLabels[i].setText(chordShortName(id), juce::dontSendNotification);
    } else {
      knobAttachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.state(), id, k);
      const ParamDef* def = findParam(id);
      k.onDragStart = [this, def, i] { touchedParam = def; touchedTicks = 45; setCursorCell(static_cast<int>(i)); };
      k.onValueChange = [this, def] { touchedParam = def; touchedTicks = 45; };
      knobLabels[i].setText(def ? juce::String(def->shortName).toUpperCase() : juce::String(), juce::dontSendNotification);
    }
  }
}

void AmbikaEditor::updateLcd() {
  const auto& sp = currentSubpage();
  juce::String lines[2];
  if (pages[static_cast<size_t>(currentPage)].button == "SEQ") {
    auto v = [this](const char* id) { return juce::roundToInt(proc.state().getRawParameterValue(id)->load()); };
    const ParamDef* mode = findParam("arp_mode");
    lines[0] = (juce::String("a/sq ") + formatValue(*mode, v("arp_mode"))).paddedRight(' ', 20) +
               (juce::String("grid ") + formatValue(*findParam("arp_grid"), v("arp_grid"))).paddedRight(' ', 20);
    lines[1] = ("len1" + juce::String(v("seq1_len")).paddedLeft(' ', 4)).paddedRight(' ', 10) +
               ("len2" + juce::String(v("seq2_len")).paddedLeft(' ', 4)).paddedRight(' ', 10) +
               ("lenp" + juce::String(v("patt_len")).paddedLeft(' ', 4)).paddedRight(' ', 10) +
               (proc.lastMidiNote.load() >= 0 ? "key " + juce::MidiMessage::getMidiNoteName(proc.lastMidiNote.load(), true, true, 4) : juce::String());
  } else if (onChordPage()) {
    const auto seq = proc.chordSequence();
    const ambika::ChordStep& st = seq.step[selectedStep];
    juce::String notes;
    for (uint8_t n : st.note)
      if (n) notes += juce::MidiMessage::getMidiNoteName(n, true, true, 4) + " ";
    if (notes.isEmpty()) notes = "rest";
    lines[0] = ("STEP " + juce::String(selectedStep + 1).paddedLeft('0', 2) + "/" + juce::String(seq.length) +
                "   NOTES " + notes.trimEnd()).paddedRight(' ', 40);
    const int oct = juce::roundToInt(proc.state().getRawParameterValue(pid::chordOctave)->load());
    const bool run = juce::roundToInt(proc.state().getRawParameterValue(pid::chordRun)->load()) == 1;
    lines[1] = ("VEL " + juce::String(st.velocity) + "   LEN " + juce::String(st.length) + "   OCT " +
                (oct > 0 ? "+" : "") + juce::String(oct) + "   " + (run ? "RUN" : "STOP") +
                (run && proc.chordPlaybackStep() >= 0 ? "  play " + juce::String(proc.chordPlaybackStep() + 1) : juce::String()))
                   .paddedRight(' ', 40);
  } else {
    for (size_t i = 0; i < kKnobsPerSubpage; ++i) {
      const char* id = sp.params[i];
      juce::String cell;
      if (id != nullptr) {
        if (isChordId(id)) {
          cell = chordShortName(id).substring(0, 4).paddedRight(' ', 5) + chordValueText(id, getChordValue(id)).substring(0, 5);
        } else if (const ParamDef* d = findParam(id)) {
          int v = juce::roundToInt(proc.state().getRawParameterValue(id)->load());
          juce::String name = juce::String(d->shortName).substring(0, 4).paddedRight(' ', 4);
          juce::String val = formatValue(*d, v).substring(0, 5);
          cell = name + val.paddedLeft(' ', 5);
        }
      }
      lines[0] += cell.paddedRight(' ', 10);
    }
    lines[1] = ("submenu " + juce::String(currentPageSub() + 1) + " of " + juce::String(static_cast<int>(pages[static_cast<size_t>(currentPage)].subpages.size())))
                   .paddedRight(' ', 40);
  }
  lcd.setLines(lines[0].paddedRight(' ', 40).substring(0, 40), lines[1].paddedRight(' ', 40).substring(0, 40));
}

void AmbikaEditor::timerCallback() {
  updateLcd();
  // Title line: full name and value of the parameter being edited.
  const auto& sp = currentSubpage();
  const juce::String title = juce::String(sp.title).toUpperCase();
  if (touchedParam != nullptr && touchedTicks > 0) {
    --touchedTicks;
    int v = juce::roundToInt(proc.state().getRawParameterValue(touchedParam->id)->load());
    pageTitle.setText(title + "   >   " + juce::String(touchedParam->longName).toUpperCase() +
                      ":  " + formatValue(*touchedParam, v), juce::dontSendNotification);
  } else {
    pageTitle.setText(title, juce::dontSendNotification);
  }
  for (size_t i = 0; i < kKnobsPerSubpage; ++i) {
    const char* id = sp.params[i];
    juce::String text;
    if (id != nullptr && isChordId(id)) {
      const int v = getChordValue(id);
      // Keep the knob in step with the grid, but never fight the user's drag.
      if (!knobs[i].isMouseButtonDown()) knobs[i].setValue(v, juce::dontSendNotification);
      text = chordValueText(id, v);
    } else if (id != nullptr) {
      if (const ParamDef* d = findParam(id))
        text = formatValue(*d, juce::roundToInt(proc.state().getRawParameterValue(id)->load()));
    }
    knobValues[i].setText(text, juce::dontSendNotification);
  }
  bool dirty = false;
  for (size_t i = 0; i < 6; ++i) {
    float target = proc.voiceLevel[i].load() / 255.0f;
    if (std::abs(target - ledLevels[i]) > 0.01f) { ledLevels[i] = target; dirty = true; }
  }
  for (size_t i = 0; i < 3; ++i) {
    float target = proc.lfoValue[i].load() / 255.0f;
    if (std::abs(target - lfoLeds[i]) > 0.01f) { lfoLeds[i] = target; dirty = true; }
  }
  if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
  chordInfo.setText(proc.chordSequenceEdited() ? "CHORD PRESET: EDITED" : "CHORD PRESET: BUILT-IN", juce::dontSendNotification);
  if (dirty) repaint(getLocalBounds().withTrimmedLeft(660));
  if (seqEditor.isVisible()) seqEditor.repaint();
  if (chordGrid.isVisible()) chordGrid.repaint();
}

void AmbikaEditor::paint(juce::Graphics& g) {
  auto r = getLocalBounds().toFloat();
  g.setGradientFill(juce::ColourGradient(kPanelLight, 0, 0, kPanel, 0, r.getHeight(), false));
  g.fillAll();
  // Brushed strip on top.
  g.setColour(juce::Colour(0xff121314));
  g.fillRect(0.0f, 0.0f, r.getWidth(), 44.0f);
  g.setColour(kInk);
  g.setFont(juce::FontOptions(26.0f, juce::Font::bold));
  g.drawText("AMBIKA", 24, 6, 200, 32, juce::Justification::centredLeft);
  g.setColour(kInkDim);
  g.setFont(juce::FontOptions(11.0f));
  g.drawText("6-voice hybrid polysynth  -  voicecard firmware port  (unofficial)", 150, 14, 460, 18,
             juce::Justification::centredLeft);

  // Screws.
  for (auto p : {juce::Point<float>(10, 54), juce::Point<float>(r.getWidth() - 10, 54),
                 juce::Point<float>(10, r.getHeight() - 10), juce::Point<float>(r.getWidth() - 10, r.getHeight() - 10)}) {
    g.setColour(juce::Colour(0xff55585c));
    g.fillEllipse(juce::Rectangle<float>(7, 7).withCentre(p));
    g.setColour(juce::Colour(0xff222324));
    g.drawLine(p.x - 2.5f, p.y, p.x + 2.5f, p.y, 1.0f);
  }

  // Page button LEDs.
  for (size_t i = 0; i < pageButtons.size(); ++i) {
    auto b = pageButtons[i]->getBounds().toFloat();
    auto led = juce::Rectangle<float>(8, 8).withCentre({b.getCentreX(), b.getY() - 8});
    bool on = static_cast<int>(i) == currentPage;
    g.setColour(on ? kAccent : juce::Colour(0xff3b1a17));
    g.fillEllipse(led);
    if (on) {
      g.setColour(kAccent.withAlpha(0.3f));
      g.fillEllipse(led.expanded(3));
      // Submenu dots.
      int n = static_cast<int>(pages[i].subpages.size());
      if (n > 1) {
        const float dot = 4.0f, gap = 3.0f;
        const float x0 = b.getCentreX() - n * (dot + gap) / 2.0f;
        for (int s = 0; s < n; ++s) {
          g.setColour(s == currentSub[i] ? kInk : kInkDim.withAlpha(0.4f));
          g.fillEllipse(x0 + s * (dot + gap), b.getBottom() + 4, dot, dot);
        }
      }
    }
  }

  // Right panel: voicecards.
  auto panel = juce::Rectangle<float>(660, 56, 300, 400);
  g.setColour(juce::Colour(0xff17181a));
  g.fillRoundedRectangle(panel, 6.0f);
  g.setColour(kInkDim);
  g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
  g.drawText("VOICECARDS", juce::Rectangle<float>(676, 150, 120, 14), juce::Justification::centredLeft);
  int numVoices = juce::roundToInt(proc.state().getRawParameterValue(pid::voices)->load());
  for (int i = 0; i < 6; ++i) {
    float x = 680.0f + i * 44.0f;
    auto slot = juce::Rectangle<float>(x - 4, 168, 36, 52);
    g.setColour(i < numVoices ? juce::Colour(0xff0f3d1f) : juce::Colour(0xff1f2022));
    g.fillRoundedRectangle(slot, 3.0f);
    auto led = juce::Rectangle<float>(12, 12).withCentre({slot.getCentreX(), slot.getY() + 16});
    float l = i < numVoices ? ledLevels[static_cast<size_t>(i)] : 0.0f;
    g.setColour(juce::Colour(0xff3b1a17).interpolatedWith(kAccent, l));
    g.fillEllipse(led);
    if (l > 0.05f) {
      g.setColour(kAccent.withAlpha(0.35f * l));
      g.fillEllipse(led.expanded(4));
    }
    g.setColour(kInkDim);
    g.drawText(juce::String(i + 1), slot.withTrimmedTop(30), juce::Justification::centred);
  }
  g.drawText("LFO", juce::Rectangle<float>(676, 230, 40, 14), juce::Justification::centredLeft);
  for (int i = 0; i < 3; ++i) {
    auto led = juce::Rectangle<float>(9, 9).withCentre({720.0f + i * 22.0f, 237.0f});
    g.setColour(juce::Colour(0xff17301b).interpolatedWith(juce::Colour(0xff58e07a), lfoLeds[static_cast<size_t>(i)]));
    g.fillEllipse(led);
  }
}

void AmbikaEditor::resized() {
  lcd.setBounds(24, 74, 540, 96);
  encoder.setBounds(574, 74, 72, 72);
  encoderLabel.setBounds(574, 148, 72, 14);
  pageTitle.setBounds(28, 52, 600, 18);
  const int cellW = 620 / kKnobsPerSubpage;
  if (onChordPage()) {
    // The grid takes the top of the content area; step knobs sit below it.
    chordGrid.setBounds(24, 176, 620, 170);
    for (int i = 0; i < kKnobsPerSubpage; ++i) {
      const int x = 24 + i * cellW;
      knobs[static_cast<size_t>(i)].setBounds(x + (cellW - 80) / 2, 368, 80, 80);
      knobLabels[static_cast<size_t>(i)].setBounds(x, 352, cellW, 16);
      knobValues[static_cast<size_t>(i)].setBounds(x, 452, cellW, 16);
    }
  } else {
    seqEditor.setBounds(24, 178, 620, 186);
    for (int i = 0; i < kKnobsPerSubpage; ++i) {
      const int x = 24 + i * cellW;
      knobs[static_cast<size_t>(i)].setBounds(x + (cellW - 120) / 2, 204, 120, 120);
      knobLabels[static_cast<size_t>(i)].setBounds(x, 182, cellW, 16);
      knobValues[static_cast<size_t>(i)].setBounds(x, 330, cellW, 16);
    }
  }
  const int btnW = 620 / static_cast<int>(pageButtons.size());
  for (size_t i = 0; i < pageButtons.size(); ++i)
    pageButtons[i]->setBounds(24 + static_cast<int>(i) * btnW + 3, 470, btnW - 6, 32);

  presetBox.setBounds(676, 70, 268, 26);
  prevButton.setBounds(676, 104, 30, 26);
  nextButton.setBounds(710, 104, 30, 26);
  loadButton.setBounds(748, 104, 60, 26);
  saveButton.setBounds(812, 104, 60, 26);
  randomButton.setBounds(876, 104, 68, 26);
  boardBox.setBounds(676, 258, 268, 26);
  for (int i = 0; i < 4; ++i) {
    setupLabels[static_cast<size_t>(i)].setBounds(676 + i * 68, 296, 64, 14);
    setupKnobs[static_cast<size_t>(i)].setBounds(676 + i * 68, 310, 64, 78);
  }
  chordInfo.setBounds(676, 398, 268, 14);
  resetChordButton.setBounds(676, 416, 268, 26);
}
