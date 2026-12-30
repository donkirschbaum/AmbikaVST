// Ambika VST - editor. Every synth parameter is a visible knob in the panel
// sections; the modulation matrix, the sequencer and the chord sequencer open as
// full views from the tiles on the panel. GPL v3.
#include "PluginEditor.h"
#include "Presets.h"

#include <algorithm>
#include <array>

using namespace ambika_plugin;

namespace {
const juce::Colour kPanel(0xff1d1f22);
const juce::Colour kPanelLight(0xff2a2d31);
const juce::Colour kInk(0xffd8d4cb);
const juce::Colour kInkDim(0xff8e8a82);
const juce::Colour kAccent(0xffe2463a);   // LED red
const juce::Colour kLcdBack(0xff2747c4);
const juce::Colour kLcdInk(0xffe9f0ff);

const int kWidth = 1280;
const int kMainTop = 146;   // y of the sections / overlays below the transport bar
const int kMaxBodyH = 800;  // tallest main area; taller sections scroll
const int kBottomBar = 40;  // LED strip at the bottom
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

// ---------------------------------------------------------------- knobs --
KnobCell::KnobCell(AmbikaProcessor& p, const char* id, juce::String name) : proc(&p), paramId(id) {
  knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
  knob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
  knob.setMouseDragSensitivity(220);
  addAndMakeVisible(knob);
  attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state(), id, knob);
  nameLabel.setText(name.toUpperCase(), juce::dontSendNotification);
  valueLabel.setText({}, juce::dontSendNotification);
  for (auto* l : {&nameLabel, &valueLabel}) {
    l->setJustificationType(juce::Justification::centred);
    addAndMakeVisible(*l);
  }
  nameLabel.setFont(juce::FontOptions(9.0f, juce::Font::bold));
  nameLabel.setColour(juce::Label::textColourId, kInkDim);
  valueLabel.setFont(juce::FontOptions(10.0f));
  valueLabel.setColour(juce::Label::textColourId, kInk);
  knob.onValueChange = [this] {
    if (const ParamDef* d = findParam(paramId.toRawUTF8())) {
      if (onTouch) onTouch(paramId.toRawUTF8(), juce::String(d->longName) + ":  " + formatValue(*d, juce::roundToInt(knob.getValue())));
    }
  };
}

KnobCell::KnobCell(juce::String name, double lo, double hi, std::function<int()> get, std::function<void(int)> set,
                   std::function<juce::String(int)> text)
    : getter(std::move(get)), setter(std::move(set)), textFn(std::move(text)) {
  knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
  knob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
  knob.setMouseDragSensitivity(220);
  knob.setRange(lo, hi, 1.0);
  addAndMakeVisible(knob);
  nameLabel.setText(name.toUpperCase(), juce::dontSendNotification);
  for (auto* l : {&nameLabel, &valueLabel}) {
    l->setJustificationType(juce::Justification::centred);
    addAndMakeVisible(*l);
  }
  nameLabel.setFont(juce::FontOptions(9.0f, juce::Font::bold));
  nameLabel.setColour(juce::Label::textColourId, kInkDim);
  valueLabel.setFont(juce::FontOptions(10.0f));
  valueLabel.setColour(juce::Label::textColourId, kInk);
  knob.onValueChange = [this, name] {
    if (setter) setter(juce::roundToInt(knob.getValue()));
    if (onTouch && textFn) onTouch(name.toRawUTF8(), name.toUpperCase() + ":  " + textFn(juce::roundToInt(knob.getValue())));
    refresh();
  };
}

void KnobCell::resized() {
  auto b = getLocalBounds();
  nameLabel.setBounds(b.removeFromTop(14));
  valueLabel.setBounds(b.removeFromBottom(14));
  auto k = b.withSizeKeepingCentre(56, 56);
  knob.setBounds(k);
}

void KnobCell::refresh() {
  if (proc != nullptr) {
    if (const ParamDef* d = findParam(paramId.toRawUTF8()))
      valueLabel.setText(formatValue(*d, juce::roundToInt(proc->state().getRawParameterValue(paramId.toRawUTF8())->load())),
                         juce::dontSendNotification);
    return;
  }
  if (getter && !knob.isMouseButtonDown()) knob.setValue(getter(), juce::dontSendNotification);
  if (textFn) valueLabel.setText(textFn(getter ? getter() : 0), juce::dontSendNotification);
}

// ---------------------------------------------------------------- tiles --
void PreviewTile::paint(juce::Graphics& g) {
  auto r = getLocalBounds().toFloat().reduced(1.0f);
  g.setColour(kPanelLight);
  g.fillRoundedRectangle(r, 6.0f);
  g.setColour(kInkDim);
  g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
  g.drawText(title, r.reduced(8.0f, 4.0f).removeFromTop(14.0f), juce::Justification::centredLeft);
  auto area = r.reduced(8.0f, 4.0f).withTrimmedTop(18.0f);
  g.setFont(juce::FontOptions(11.0f));
  g.setColour(kInk);
  switch (kind) {
    case Kind::matrix: {
      int shown = 0;
      auto raw = [this](const juce::String& id) { return juce::roundToInt(proc.state().getRawParameterValue(id.toRawUTF8())->load()); };
      for (int slot = 1; slot <= 14 && shown < 3; ++slot) {
        const juce::String n = juce::String(slot);
        const int amt = raw("mod" + n + "_amt");
        if (amt == 0) continue;
        const int src = raw("mod" + n + "_src");
        const int dst = raw("mod" + n + "_dst");
        g.drawText(formatValue(*findParam("mod" + n + "_src"), src) + "  >  " + formatValue(*findParam("mod" + n + "_dst"), dst) +
                       "  " + juce::String(amt),
                   area.removeFromTop(16.0f), juce::Justification::centredLeft);
        ++shown;
      }
      if (shown == 0) { g.setColour(kInkDim); g.drawText("no active slots", area, juce::Justification::centredLeft); }
      break;
    }
    case Kind::chord: {
      const auto seq = proc.chordSequence();
      const int playing = proc.chordPlaybackStep();
      const float colW = area.getWidth() / ambika::kChordSteps;
      for (int i = 0; i < seq.length; ++i) {
        const float h = area.getHeight() * seq.step[i].velocity / 127.0f;
        g.setColour(i == playing ? kAccent : kInkDim.withAlpha(0.6f));
        g.fillRect(juce::Rectangle<float>(area.getX() + i * colW + 1.0f, area.getBottom() - h, colW - 3.0f, h));
      }
      break;
    }
    case Kind::sequencer: {
      auto v = [this](const char* id) { return juce::roundToInt(proc.state().getRawParameterValue(id)->load()); };
      g.drawText("SEQ 1: " + juce::String(v("seq1_len")) + " steps    SEQ 2: " + juce::String(v("seq2_len")) +
                     " steps    PATTERN: " + juce::String(v("patt_len")) + " steps",
                 area, juce::Justification::centredLeft);
      break;
    }
  }
}

// ------------------------------------------------------------- editor --
int AmbikaEditor::layoutMainGrid(int width) {
  static constexpr int cellW = 92, cellH = 92, titleH = 22, pad = 10, gap = 12, margin = 16, blockHeaderH = 38;
  using ambika_plugin::UiSection;
  const auto& sections = ambika_plugin::mainSections();
  auto sectionW = [](const UiSection& s) { return s.columns * cellW + 2 * pad; };
  auto sectionH = [](const UiSection& s) {
    const int n = static_cast<int>(s.params.size());
    return titleH + ((n + s.columns - 1) / s.columns) * cellH + pad;
  };
  // Block size: the widest page row and the tallest page, so switching pages never moves other sections.
  std::array<int, 3> pageRowW{}, pageRowH{};
  for (const auto& s : sections) {
    if (s.page < 0) continue;
    pageRowW[static_cast<size_t>(s.page)] += sectionW(s) + (pageRowW[static_cast<size_t>(s.page)] ? gap : 0);
    pageRowH[static_cast<size_t>(s.page)] = std::max(pageRowH[static_cast<size_t>(s.page)], sectionH(s));
  }
  int blockInnerW = 0, blockInnerH = 0;
  for (size_t p = 0; p < 3; ++p) {
    blockInnerW = std::max(blockInnerW, pageRowW[p]);
    blockInnerH = std::max(blockInnerH, pageRowH[p]);
  }
  const int blockW = blockInnerW + 2 * pad, blockH = blockHeaderH + blockInnerH + pad;

  auto cellIndex = [this](const char* id) {
    for (size_t i = 0; i < sectionKnobParam.size(); ++i)
      if (sectionKnobParam[i] == id) return static_cast<int>(i);
    return -1;
  };
  auto placeKnobs = [&](const UiSection& s, int sx, int sy, bool visible) {
    const int cols = s.columns;
    for (size_t i = 0; i < s.params.size(); ++i) {
      const int idx = cellIndex(s.params[i]);
      if (idx < 0) continue;
      const juce::Rectangle<int> r(sx + pad + (static_cast<int>(i) % cols) * cellW, sy + titleH + (static_cast<int>(i) / cols) * cellH, cellW, cellH);
      sectionKnobRects[static_cast<size_t>(idx)] = r;
      sectionKnobs[static_cast<size_t>(idx)]->setBounds(r);
      sectionKnobs[static_cast<size_t>(idx)]->setVisible(visible);
    }
  };

  sectionBoxes.clear();
  sectionKnobRects.assign(sectionKnobs.size(), {});
  int x = margin, y = 0, rowH = 0;
  for (const auto& s : sections) {
    if (s.page >= 0) continue;  // placed inside the block below
    if (s.page == -2) {
      if (x + blockW > width - margin) { x = margin; y += rowH + gap; rowH = 0; }
      sectionBoxes.push_back({juce::Rectangle<int>(x, y, blockW, blockH), juce::String()});
      for (size_t p = 0; p < 3; ++p) {
        pageButtons[p].setBounds(x + pad + static_cast<int>(p) * 118, y + 7, 110, 24);
        int px = x + pad;
        for (const auto& ps : sections) {
          if (ps.page != static_cast<int>(p)) continue;
          const bool current = static_cast<int>(p) == currentPage;
          if (current) sectionBoxes.push_back({juce::Rectangle<int>(px, y + blockHeaderH, sectionW(ps), sectionH(ps)), juce::String(ps.title)});
          placeKnobs(ps, px, y + blockHeaderH, current);
          px += sectionW(ps) + gap;
        }
      }
      x += blockW + gap;
      rowH = std::max(rowH, blockH);
      continue;
    }
    const int w = sectionW(s), h = sectionH(s);
    if (x + w > width - margin) { x = margin; y += rowH + gap; rowH = 0; }
    sectionBoxes.push_back({juce::Rectangle<int>(x, y, w, h), juce::String(s.title)});
    placeKnobs(s, x, y, true);
    x += w + gap;
    rowH = std::max(rowH, h);
  }
  return y + rowH + margin;
}


AmbikaEditor::AmbikaEditor(AmbikaProcessor& p)
    : AudioProcessorEditor(&p),
      proc(p),
      matrixTile(p, PreviewTile::Kind::matrix, "MODULATION MATRIX  -  click to open"),
      chordTile(p, PreviewTile::Kind::chord, "CHORD SEQUENCER  -  click to open"),
      sequencerTile(p, PreviewTile::Kind::sequencer, "SEQUENCER  -  click to open") {
  setLookAndFeel(&lnf);

  // Top bar: presets and the readout of the last touched control.
  addAndMakeVisible(presetBox);
  refreshPresetBox();
  presetBox.onChange = [this] {
    const int id = presetBox.getSelectedId();
    if (id > 0) proc.loadPreset(id - 1);
  };
  for (auto* b : {&prevButton, &nextButton, &loadButton, &saveButton, &randomButton}) addAndMakeVisible(*b);
  prevButton.onClick = [this] {
    const int n = proc.getNumPrograms();
    proc.loadPreset((proc.getCurrentProgram() + n - 1) % n);
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
  };
  nextButton.onClick = [this] {
    const int n = proc.getNumPrograms();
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
  readout.setFont(juce::FontOptions(14.0f, juce::Font::bold));
  readout.setColour(juce::Label::backgroundColourId, kLcdBack);
  readout.setColour(juce::Label::textColourId, kLcdInk);
  readout.setJustificationType(juce::Justification::centredLeft);
  readout.setBorderSize(juce::BorderSize<int>(0, 10, 0, 10));
  readout.setText("AMBIKA  -  touch a knob", juce::dontSendNotification);
  addAndMakeVisible(readout);

  // Transport: PLAY, HOST and the master tempo.
  playButton.setClickingTogglesState(true);
  hostButton.setClickingTogglesState(true);
  addAndMakeVisible(playButton);
  addAndMakeVisible(hostButton);
  playAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state(), pid::chordRun, playButton);
  hostAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state(), pid::clockSource, hostButton);
  bpmKnob = std::make_unique<KnobCell>(p, pid::bpm, "MASTER BPM");
  addAndMakeVisible(*bpmKnob);
  bpmKnob->onTouch = [this](const char*, juce::String t) { readout.setText(t, juce::dontSendNotification); };
  for (auto* t : {&matrixTile, &chordTile, &sequencerTile}) addAndMakeVisible(*t);
  matrixTile.onOpen = [this] { openView(View::matrix); };
  chordTile.onOpen = [this] { openView(View::chord); };
  sequencerTile.onOpen = [this] { openView(View::sequencer); };

  // Main panel: every parameter knob, grouped in sections.
  addAndMakeVisible(mainView);
  mainView.setViewedComponent(&mainPanel, false);
  mainView.setScrollBarsShown(true, false);
  static const char* const pageNames[3] = {"OSC", "ENVELOPE", "LFO"};
  for (size_t i = 0; i < 3; ++i) {
    pageButtons[i].setButtonText(pageNames[i]);
    pageButtons[i].setClickingTogglesState(true);
    pageButtons[i].setRadioGroupId(7);
    pageButtons[i].setToggleState(i == 0, juce::dontSendNotification);
    pageButtons[i].onClick = [this, i] {
      currentPage = static_cast<int>(i);
      for (size_t j = 0; j < 3; ++j) pageButtons[j].setToggleState(j == i, juce::dontSendNotification);
      layoutMainGrid(kWidth);
      repaint();
    };
    mainPanel.addAndMakeVisible(pageButtons[i]);
  }
  for (const auto& section : ambika_plugin::mainSections()) {
    for (const char* id : section.params) {
      const ParamDef* d = findParam(id);
      auto cell = std::make_unique<KnobCell>(p, id, d ? juce::String(d->longName) : juce::String(id));
      cell->onTouch = [this](const char*, juce::String t) { readout.setText(t, juce::dontSendNotification); };
      mainPanel.addAndMakeVisible(*cell);
      sectionKnobParam.push_back(id);
      sectionKnobs.push_back(std::move(cell));
    }
  }

  // Overlay views: matrix, sequencer, chord sequencer.
  addChildComponent(overlay);
  overlay.addChildComponent(closeButton);
  closeButton.onClick = [this] { openView(View::none); };
  for (int slot = 1; slot <= 14; ++slot) {
    const juce::String n = juce::String(slot);
    auto label = std::make_unique<juce::Label>();
    label->setText("SLOT " + n, juce::dontSendNotification);
    label->setFont(juce::FontOptions(12.0f, juce::Font::bold));
    label->setColour(juce::Label::textColourId, kInkDim);
    overlay.addChildComponent(*label);
    matrixLabels.push_back(std::move(label));
    for (int which = 0; which < 2; ++which) {
      const char* suffix = which == 0 ? "_src" : "_dst";
      const ParamDef* d = findParam(("mod" + n + suffix).toRawUTF8());
      auto box = std::make_unique<juce::ComboBox>();
      if (d != nullptr)
        for (int v = d->minValue; v <= d->maxValue; ++v) box->addItem(formatValue(*d, v), v - d->minValue + 1);
      overlay.addChildComponent(*box);
      matrixAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
          p.state(), "mod" + n + suffix, *box));
      (which == 0 ? matrixSource : matrixDest).push_back(std::move(box));
    }
    auto amount = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
    amount->setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 24);
    overlay.addChildComponent(*amount);
    matrixSliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        p.state(), "mod" + n + "_amt", *amount));
    matrixAmount.push_back(std::move(amount));
  }

  overlay.addChildComponent(sequenceEditor);
  for (const char* id : ambika_plugin::sequencerParams()) {
    const ParamDef* d = findParam(id);
    auto cell = std::make_unique<KnobCell>(p, id, d ? juce::String(d->longName) : juce::String(id));
    cell->onTouch = [this](const char*, juce::String t) { readout.setText(t, juce::dontSendNotification); };
    overlay.addChildComponent(*cell);
    sequencerKnobs.push_back(std::move(cell));
  }

  overlay.addChildComponent(chordGrid);
  chordGrid.onSelect = [this](int s) { selectChordStep(s); };
  auto chordCell = [this](juce::String name, double lo, double hi, const char* id, std::function<int()> get,
                          std::function<void(int)> set, std::function<juce::String(int)> text) {
    auto cell = std::make_unique<KnobCell>(name, lo, hi, std::move(get), std::move(set), std::move(text));
    cell->onTouch = [this](const char*, juce::String t) { readout.setText(t, juce::dontSendNotification); };
    overlay.addChildComponent(*cell);
    chordKnobs.push_back(std::move(cell));
    (void)id;
  };
  const char* noteIds[6] = {"chord:n1", "chord:n2", "chord:n3", "chord:n4", "chord:n5", "chord:n6"};
  chordCell("step", 0, ambika::kChordSteps - 1, "chord:step", [this] { return selectedStep; },
            [this](int v) { selectChordStep(v); }, [](int v) { return juce::String(v + 1); });
  for (int i = 0; i < 6; ++i) {
    const char* id = noteIds[i];
    chordCell("note " + juce::String(i + 1), 0, 127, id, [this, id] { return getChordValue(id); },
              [this, id](int v) { setChordValue(id, v); }, [this, id](int v) { return chordValueText(id, v); });
  }
  chordCell("velocity", 1, 127, "chord:vel", [this] { return getChordValue("chord:vel"); },
            [this](int v) { setChordValue("chord:vel", v); }, [](int v) { return juce::String(v); });
  chordCell("length", 1, ambika::kChordMaxLength, "chord:len", [this] { return getChordValue("chord:len"); },
            [this](int v) { setChordValue("chord:len", v); }, [](int v) { return juce::String(v) + (v == 1 ? " tick" : " ticks"); });
  chordCell("sequence length", 1, ambika::kChordSteps, "chord:slen", [this] { return getChordValue("chord:slen"); },
            [this](int v) { setChordValue("chord:slen", v); }, [](int v) { return juce::String(v) + " steps"; });
  {
    const ParamDef* d = findParam(pid::chordOctave);
    auto cell = std::make_unique<KnobCell>(p, pid::chordOctave, d ? juce::String(d->longName) : juce::String("Octave"));
    cell->onTouch = [this](const char*, juce::String t) { readout.setText(t, juce::dontSendNotification); };
    overlay.addChildComponent(*cell);
    chordKnobs.push_back(std::move(cell));
  }
  for (int i = 0; i < ambika::kChordPresetCount; ++i)
    chordPresetBox.addItem(juce::String(i + 1).paddedLeft('0', 3) + "   " + ambika_plugin::chordPresetName(i), i + 1);
  overlay.addChildComponent(chordPresetBox);
  chordPresetAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state(), pid::chordPreset, chordPresetBox);
  auto stepPreset = [this, &p](int delta) {
    int v = juce::jlimit(0, ambika::kChordPresetCount - 1, proc.chordIndex() + delta);
    if (auto* param = p.state().getParameter(pid::chordPreset))
      param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(v)));
  };
  chordPrev.onClick = [stepPreset] { stepPreset(-1); };
  chordNext.onClick = [stepPreset] { stepPreset(1); };
  chordReset.onClick = [this] { proc.resetChordSequence(); };
  overlay.addChildComponent(chordPrev);
  overlay.addChildComponent(chordNext);
  overlay.addChildComponent(chordReset);
  chordInfo.setFont(juce::FontOptions(10.0f, juce::Font::bold));
  chordInfo.setColour(juce::Label::textColourId, kInkDim);
  overlay.addChildComponent(chordInfo);

  // Size the window to fit the sections.
  const int mainH = layoutMainGrid(kWidth);
  mainContentH = mainH;
  setSize(kWidth, kMainTop + std::min(mainH, kMaxBodyH) + kBottomBar);
  layoutMain();
  startTimerHz(30);
}

AmbikaEditor::~AmbikaEditor() {
  stopTimer();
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

void AmbikaEditor::layoutMain() {
  const int w = getWidth();
  presetBox.setBounds(20, 12, 300, 30);
  prevButton.setBounds(326, 12, 30, 30);
  nextButton.setBounds(360, 12, 30, 30);
  loadButton.setBounds(400, 12, 70, 30);
  saveButton.setBounds(476, 12, 70, 30);
  randomButton.setBounds(552, 12, 90, 30);
  readout.setBounds(w - 430, 12, 410, 30);

  playButton.setBounds(20, 60, 120, 64);
  hostButton.setBounds(152, 60, 120, 64);
  bpmKnob->setBounds(290, 56, 110, 84);
  matrixTile.setBounds(420, 60, 280, 64);
  chordTile.setBounds(712, 60, 280, 64);
  sequencerTile.setBounds(1004, 60, 256, 64);

  const int bodyH = getHeight() - kMainTop - kBottomBar;
  mainView.setBounds(0, kMainTop, w, bodyH);
  mainPanel.setBounds(0, 0, w, std::max(mainContentH, bodyH));
  overlay.setBounds(0, kMainTop, w, bodyH);
  // Knobs in mainPanel coordinates.
  layoutMainGrid(w);

  // Overlay layout (origin: overlay top-left).
  closeButton.setBounds(w - 130, 10, 110, 30);
  for (int slot = 0; slot < 14; ++slot) {
    const int y = 56 + slot * 40;
    matrixLabels[static_cast<size_t>(slot)]->setBounds(20, y, 90, 30);
    matrixSource[static_cast<size_t>(slot)]->setBounds(110, y + 3, 300, 26);
    matrixDest[static_cast<size_t>(slot)]->setBounds(430, y + 3, 360, 26);
    matrixAmount[static_cast<size_t>(slot)]->setBounds(810, y + 3, 440, 26);
  }
  sequenceEditor.setBounds(20, 56, w - 40, 300);
  for (size_t i = 0; i < sequencerKnobs.size(); ++i)
    sequencerKnobs[i]->setBounds(20 + static_cast<int>(i) * 110, 380, 104, 92);
  chordGrid.setBounds(20, 56, w - 40, 300);
  for (size_t i = 0; i < chordKnobs.size(); ++i) {
    const int col = static_cast<int>(i % 6), row = static_cast<int>(i / 6);
    chordKnobs[i]->setBounds(20 + col * 110, 380 + row * 96, 104, 92);
  }
  chordPresetBox.setBounds(20, 580, 360, 30);
  chordPrev.setBounds(390, 580, 30, 30);
  chordNext.setBounds(424, 580, 30, 30);
  chordReset.setBounds(470, 580, 150, 30);
  chordInfo.setBounds(640, 580, 400, 30);
}

void AmbikaEditor::resized() { layoutMain(); }

void AmbikaEditor::openView(View v) {
  currentView = (currentView == v) ? View::none : v;
  const bool open = currentView != View::none;
  overlay.setVisible(open);
  mainView.setVisible(!open);
  const bool matrix = currentView == View::matrix, seq = currentView == View::sequencer, chord = currentView == View::chord;
  for (auto& c : matrixSource) c->setVisible(matrix);
  for (auto& c : matrixDest) c->setVisible(matrix);
  for (auto& s : matrixAmount) s->setVisible(matrix);
  for (auto& l : matrixLabels) l->setVisible(matrix);
  sequenceEditor.setVisible(seq);
  for (auto& k : sequencerKnobs) k->setVisible(seq);
  chordGrid.setVisible(chord);
  for (auto& k : chordKnobs) k->setVisible(chord);
  chordPresetBox.setVisible(chord);
  chordPrev.setVisible(chord);
  chordNext.setVisible(chord);
  chordReset.setVisible(chord);
  chordInfo.setVisible(chord);
  repaint();
}

void AmbikaEditor::selectChordStep(int step) {
  selectedStep = juce::jlimit(0, ambika::kChordSteps - 1, step);
  chordGrid.selected = selectedStep;
  chordGrid.repaint();
}

int AmbikaEditor::getChordValue(const char* id) const {
  const juce::String key = juce::String(id).substring(6);  // after "chord:"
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
  const juce::String key = juce::String(id).substring(6);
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

juce::String AmbikaEditor::chordShortName(const char* id) const { return juce::String(id).substring(6); }

juce::String AmbikaEditor::chordValueText(const char* id, int value) const {
  const juce::String key = juce::String(id).substring(6);
  if (key == "step") return juce::String(value + 1);
  if (key == "slen") return juce::String(value) + " steps";
  if (key == "vel") return juce::String(value);
  if (key == "len") return juce::String(value) + (value == 1 ? " tick" : " ticks");
  return value == 0 ? juce::String("off") : juce::MidiMessage::getMidiNoteName(value, true, true, 4);
}

void AmbikaEditor::setReadout(const char*, juce::String text) { readout.setText(text, juce::dontSendNotification); }

void AmbikaEditor::timerCallback() {
  if (currentView == View::none) {
    for (auto& k : sectionKnobs) k->refresh();
  } else if (currentView == View::sequencer) {
    for (auto& k : sequencerKnobs) k->refresh();
    sequenceEditor.repaint();
  } else if (currentView == View::chord) {
    for (auto& k : chordKnobs) k->refresh();
    chordGrid.repaint();
    chordInfo.setText(proc.chordSequenceEdited() ? "PRESET: EDITED" : "PRESET: BUILT-IN", juce::dontSendNotification);
  }
  bpmKnob->refresh();
  matrixTile.repaint();
  chordTile.repaint();
  sequencerTile.repaint();
  bool dirty = false;
  for (size_t i = 0; i < 6; ++i) {
    const float target = proc.voiceLevel[i].load() / 255.0f;
    if (std::abs(target - ledLevels[i]) > 0.01f) { ledLevels[i] = target; dirty = true; }
  }
  for (size_t i = 0; i < 3; ++i) {
    const float target = proc.lfoValue[i].load() / 255.0f;
    if (std::abs(target - lfoLeds[i]) > 0.01f) { lfoLeds[i] = target; dirty = true; }
  }
  if (dirty) repaint(0, getHeight() - kBottomBar, getWidth(), kBottomBar);
  if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
}

void AmbikaEditor::paint(juce::Graphics& g) {
  auto r = getLocalBounds().toFloat();
  g.setGradientFill(juce::ColourGradient(kPanelLight, 0, 0, kPanel, 0, r.getHeight(), false));
  g.fillAll();
  // Top bar and transport band.
  g.setColour(juce::Colour(0xff121314));
  g.fillRect(0.0f, 0.0f, r.getWidth(), 52.0f);
  g.setColour(juce::Colour(0xff17181a));
  g.fillRect(0.0f, static_cast<float>(kMainTop - 8), r.getWidth(), 86.0f);

  if (currentView == View::none) {
    // Section boxes with titles.
    for (const auto& box : sectionBoxes) {
      auto b = box.first.translated(0, kMainTop).toFloat();
      g.setColour(juce::Colour(0xff17181a));
      g.fillRoundedRectangle(b, 6.0f);
      g.setColour(juce::Colour(0xff2f3236));
      g.drawRoundedRectangle(b.reduced(0.5f), 6.0f, 1.0f);
      g.setColour(kInkDim);
      g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
      if (box.second.isNotEmpty())
        g.drawText(box.second, b.reduced(10.0f, 0.0f).withHeight(20.0f).translated(0, 2.0f), juce::Justification::centredLeft);
    }
  } else {
    g.setColour(juce::Colour(0xff17181a));
    g.fillRect(0.0f, static_cast<float>(kMainTop), r.getWidth(), r.getHeight() - kMainTop - kBottomBar + 4);
    const juce::String title = currentView == View::matrix ? "MODULATION MATRIX"
                               : currentView == View::sequencer ? "SEQUENCER"
                                                                : "CHORD SEQUENCER";
    g.setColour(kInk);
    g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
    g.drawText(title, juce::Rectangle<float>(20, static_cast<float>(kMainTop + 10), 500, 26), juce::Justification::centredLeft);
  }

  // Title and screws.
  // LEDs (voicecards and LFOs) at the bottom.
  const int numVoices = juce::roundToInt(proc.state().getRawParameterValue(pid::voices)->load());
  for (int i = 0; i < 6; ++i) {
    auto led = juce::Rectangle<float>(12, 12).withCentre({20.0f + 22.0f * i + 6.0f, static_cast<float>(getHeight() - 14)});
    g.setColour(i < numVoices ? juce::Colour(0xff3b1a17).interpolatedWith(kAccent, ledLevels[static_cast<size_t>(i)])
                              : juce::Colour(0xff222426));
    g.fillEllipse(led);
  }
  g.setColour(kInkDim);
  g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
  g.drawText("VOICECARDS", juce::Rectangle<float>(160, static_cast<float>(getHeight() - 24), 110, 20), juce::Justification::centredLeft);
  for (int i = 0; i < 3; ++i) {
    auto led = juce::Rectangle<float>(10, 10).withCentre({300.0f + 22.0f * i, static_cast<float>(getHeight() - 14)});
    g.setColour(juce::Colour(0xff17301b).interpolatedWith(juce::Colour(0xff58e07a), lfoLeds[static_cast<size_t>(i)]));
    g.fillEllipse(led);
  }
  g.drawText("LFO 1-3", juce::Rectangle<float>(360, static_cast<float>(getHeight() - 24), 80, 20), juce::Justification::centredLeft);
}
