#include "Editor.h"
using namespace hd;
namespace col {
const juce::Colour bg(0xff0d0e14), panel(0xff151722), line(0xff272a3b), text(0xffd9dbe8), dim(0xff8a8ea8),
                   accent(0xffa99bff), cyan(0xff72e0d1), rose(0xffff9ec4);
}

HalodustLook::HalodustLook() {
  setColour(juce::ResizableWindow::backgroundColourId, col::bg);
  setColour(juce::Slider::textBoxTextColourId, col::text);
  setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
  setColour(juce::Slider::trackColourId, col::accent);
  setColour(juce::Slider::backgroundColourId, col::line);
  setColour(juce::Slider::thumbColourId, col::cyan);
  setColour(juce::Label::textColourId, col::dim);
  setColour(juce::ComboBox::backgroundColourId, col::panel);
  setColour(juce::ComboBox::outlineColourId, col::line);
  setColour(juce::ComboBox::textColourId, col::text);
  setColour(juce::PopupMenu::backgroundColourId, col::panel);
  setColour(juce::PopupMenu::highlightedBackgroundColourId, col::line);
  setColour(juce::TextButton::buttonColourId, col::panel);
  setColour(juce::TextButton::buttonOnColourId, col::accent.darker(0.4f));
  setColour(juce::TextButton::textColourOffId, col::text);
  setColour(juce::ComboBox::outlineColourId, col::line);
  setColour(juce::TabbedComponent::outlineColourId, col::line);
  setColour(juce::TabbedButtonBar::tabTextColourId, col::dim);
  setColour(juce::TabbedButtonBar::frontTextColourId, col::accent);
  setColour(juce::ScrollBar::thumbColourId, col::line.brighter(0.3f));
}

void HalodustLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) {
  auto r = juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h).reduced(4);
  const float radius = juce::jmin(r.getWidth(), r.getHeight()) * 0.5f, angle = a0 + pos * (a1 - a0);
  const auto c = r.getCentre();
  auto arc = [&](float from, float to, juce::Colour colour) {
    juce::Path p; p.addCentredArc(c.x, c.y, radius - 2, radius - 2, 0, from, to, true);
    g.setColour(colour); g.strokePath(p, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
  };
  arc(a0, a1, col::line);
  const bool bipolar = s.getMinimum() < 0;
  const float zero = bipolar ? a0 + (float)s.valueToProportionOfLength(0.0) * (a1 - a0) : a0;
  arc(juce::jmin(zero, angle), juce::jmax(zero, angle), col::accent);
  g.setColour(col::cyan);
  g.fillEllipse(juce::Rectangle<float>(6, 6).withCentre(c.getPointOnCircumference(radius - 7, angle)));
}

Visualiser::Visualiser(HalodustProcessor& p) : proc(p) { fft.prepare(1024); setOpaque(true); startTimerHz(30); }

void Visualiser::tick() {
  float re[1024], im[1024] {};
  const int w = proc.scopePos.load();
  for (int i = 0; i < 1024; ++i)
    re[i] = proc.scope[(w - 1024 + i + HalodustProcessor::scopeSize) % HalodustProcessor::scopeSize].load()
            * (0.5f - 0.5f * std::cos(2 * kPi * i / 1024.0f));
  fft.run(re, im, false);
  for (int b = 0; b < 96; ++b) {
    const int lo = (int)std::pow(500.0f, b / 96.0f), hi = juce::jmax(lo + 1, (int)std::pow(500.0f, (b + 1) / 96.0f));
    float m = 0; for (int k = lo; k < hi; ++k) m = juce::jmax(m, std::sqrt(re[k] * re[k] + im[k] * im[k]));
    const float v = juce::jlimit(0.0f, 1.0f, (juce::Decibels::gainToDecibels(m / 256.0f) + 72.0f) / 72.0f);
    bands[b] = juce::jmax(v, bands[b] * 0.86f);
  }
}

void Visualiser::paint(juce::Graphics& g) {
  g.fillAll(col::bg);
  auto r = getLocalBounds().toFloat().reduced(1);
  g.setColour(col::panel); g.fillRoundedRectangle(r, 8);
  // spectral cloud
  juce::Path spec; spec.startNewSubPath(r.getX(), r.getBottom());
  for (int b = 0; b < 96; ++b) spec.lineTo(r.getX() + r.getWidth() * b / 95.0f, r.getBottom() - bands[b] * r.getHeight() * 0.75f);
  spec.lineTo(r.getRight(), r.getBottom()); spec.closeSubPath();
  g.setGradientFill(juce::ColourGradient(col::accent.withAlpha(0.34f), 0, r.getY(), col::accent.withAlpha(0.03f), 0, r.getBottom(), false));
  g.fillPath(spec);
  // output waveform
  juce::Path wave; const int w = proc.scopePos.load();
  for (int i = 0; i < 512; ++i) {
    const float v = proc.scope[(w + i * 4) % HalodustProcessor::scopeSize].load();
    const float x = r.getX() + r.getWidth() * i / 511.0f, y = r.getCentreY() - v * r.getHeight() * 0.45f;
    if (i == 0) wave.startNewSubPath(x, y); else wave.lineTo(x, y);
  }
  g.setColour(col::cyan.withAlpha(0.35f)); g.strokePath(wave, juce::PathStrokeType(1.0f));
  // grains: right edge = newest audio, height = pitch, colour = pan
  int live = 0;
  for (auto& v : proc.engine.gran.view) {
    const float age = v.age.load(); if (age < 0) continue;
    ++live;
    const float env = std::sin(kPi * age);
    const float x = r.getRight() - 12 - std::sqrt(v.where.load()) * (r.getWidth() - 24);
    const float y = r.getCentreY() - juce::jlimit(-1.0f, 1.0f, v.pitch.load() / 36.0f) * (r.getHeight() * 0.42f) + (age - 0.5f) * 8;
    const auto c = col::accent.interpolatedWith(v.pan.load() > 0 ? col::rose : col::cyan, juce::jmin(1.0f, std::abs(v.pan.load())));
    const float size = 3 + env * 6;
    g.setColour(c.withAlpha(env * 0.18f)); g.fillEllipse(x - size * 1.5f, y - size * 1.5f, size * 3, size * 3);
    g.setColour(c.withAlpha(0.3f + env * 0.7f)); g.fillEllipse(x - size * 0.5f, y - size * 0.5f, size, size);
  }
  // LFO 1 position and grain count
  g.setColour(col::rose.withAlpha(0.8f));
  g.fillRect(r.getCentreX(), r.getY() + 5, proc.engine.meterLfo.load() * 60.0f, 2.0f);
  g.setColour(col::dim); g.setFont(12.0f);
  g.drawText(juce::String(live) + (live == 96 ? "+" : "") + " grains", r.reduced(10, 6), juce::Justification::topRight);
  g.drawText("older  <  buffer position  >  newer", r.reduced(10, 6), juce::Justification::bottomRight);
  g.drawText("height = pitch", r.reduced(10, 6), juce::Justification::topLeft);
}

// One parameter: label, control, and a lock that protects it from randomising.
class Cell : public juce::Component {
public:
  Cell(HalodustProcessor& p, int i, bool vertical) : proc(p), id(i) {
    const auto& info = table()[i];
    name.setText(info.name, juce::dontSendNotification);
    name.setJustificationType(juce::Justification::centred);
    name.setFont(juce::Font(juce::FontOptions(12.0f)));
    name.setMinimumHorizontalScale(0.8f);
    addAndMakeVisible(name);
    if (isChoice(i)) {
      auto* choice = dynamic_cast<juce::AudioParameterChoice*>(p.apvts.getParameter(info.id));
      box.addItemList(choice->choices, 1); box.setTooltip(info.tip); addAndMakeVisible(box);
      boxAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, info.id, box);
    } else {
      slider.setSliderStyle(vertical ? juce::Slider::LinearBarVertical : juce::Slider::RotaryHorizontalVerticalDrag);
      if (vertical) slider.setSliderStyle(juce::Slider::LinearVertical);
      slider.setTextBoxStyle(vertical ? juce::Slider::NoTextBox : juce::Slider::TextBoxBelow, false, 72, 16);
      slider.setTooltip(info.tip); addAndMakeVisible(slider);
      sliderAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, info.id, slider);
      slider.setDoubleClickReturnValue(true, info.def);
    }
    if (info.group != gNone) {
      lock.setClickingTogglesState(true); lock.setButtonText("L");
      lock.setTooltip("Lock: keep this setting when randomising");
      lock.setToggleState(p.locked[i], juce::dontSendNotification);
      lock.onClick = [this] { proc.locked[id] = lock.getToggleState(); };
      addAndMakeVisible(lock);
    }
  }
  void refresh() { lock.setToggleState(proc.locked[id], juce::dontSendNotification); }
  void resized() override {
    auto r = getLocalBounds().reduced(2);
    name.setBounds(r.removeFromTop(16));
    lock.setBounds(getWidth() - 16, 18, 14, 14);
    if (isChoice(id)) box.setBounds(r.withSizeKeepingCentre(juce::jmin(r.getWidth() - 14, 150), 26));
    else slider.setBounds(r);
  }
private:
  HalodustProcessor& proc; int id;
  juce::Label name; juce::Slider slider; juce::ComboBox box; juce::TextButton lock;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAtt;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> boxAtt;
};

// A scrollable set of titled control grids.
class ControlPage : public juce::Component {
public:
  ControlPage(HalodustProcessor& p, std::vector<Section> s) : sections(std::move(s)) {
    for (auto& sec : sections)
      for (int id : sec.ids) { cells.push_back(std::make_unique<Cell>(p, id, sec.vertical)); content.addAndMakeVisible(*cells.back()); }
    for (auto& sec : sections) {
      auto l = std::make_unique<juce::Label>(juce::String(), sec.title.toUpperCase());
      l->setColour(juce::Label::textColourId, col::accent); content.addAndMakeVisible(*l); titles.push_back(std::move(l));
    }
    view.setViewedComponent(&content, false); view.setScrollBarsShown(true, false); addAndMakeVisible(view);
  }
  void refresh() { for (auto& c : cells) c->refresh(); }
  void resized() override {
    view.setBounds(getLocalBounds());
    const int width = getWidth() - 12; int y = 4; size_t k = 0;
    for (size_t s = 0; s < sections.size(); ++s) {
      auto& sec = sections[s];
      titles[s]->setBounds(6, y, width, 18); y += 20;
      const int cw = width / sec.columns, ch = sec.vertical ? 110 : 92;
      for (size_t i = 0; i < sec.ids.size(); ++i, ++k)
        cells[k]->setBounds(6 + (int)(i % (size_t)sec.columns) * cw, y + (int)(i / (size_t)sec.columns) * ch, cw, ch);
      y += ch * (int)((sec.ids.size() + (size_t)sec.columns - 1) / (size_t)sec.columns) + 6;
    }
    content.setSize(width + 6, y);
  }
private:
  std::vector<Section> sections;
  juce::Viewport view; juce::Component content;
  std::vector<std::unique_ptr<Cell>> cells;
  std::vector<std::unique_ptr<juce::Label>> titles;
};

class PresetPage : public juce::Component {
public:
  std::function<void()> onSave, onOpen;
  explicit PresetPage(HalodustProcessor& p) {
    int count; const auto* list = presets(count);
    static const char* cats[] = { "Angelic","Ethereal","Granular Noise","Atmospheric","Frozen","Digital Glitch",
      "Rhythmic Glitch","Abstract Textures","Chaotic","Experimental","Vocal Manipulation","Synth Manipulation" };
    for (auto* c : cats) {
      Group g; g.label = std::make_unique<juce::Label>(juce::String(), juce::String(c).toUpperCase());
      g.label->setColour(juce::Label::textColourId, col::accent); g.label->setFont(juce::Font(juce::FontOptions(12.0f)));
      addAndMakeVisible(*g.label);
      for (int i = 0; i < count; ++i)
        if (juce::String(list[i].category) == c) {
          auto b = std::make_unique<juce::TextButton>(list[i].name);
          b->onClick = [&p, i] { p.loadFactory(i); };
          addAndMakeVisible(*b); g.buttons.push_back(std::move(b));
        }
      groups.push_back(std::move(g));
    }
    save.onClick = [this] { if (onSave) onSave(); };
    open.onClick = [this] { if (onOpen) onOpen(); };
    addAndMakeVisible(save); addAndMakeVisible(open);
  }
  void resized() override {
    auto r = getLocalBounds().reduced(8);
    auto bottom = r.removeFromBottom(26);
    save.setBounds(bottom.removeFromLeft(140)); bottom.removeFromLeft(8); open.setBounds(bottom.removeFromLeft(140));
    const int cw = r.getWidth() / 4, ch = r.getHeight() / 3;
    for (size_t i = 0; i < groups.size(); ++i) {
      juce::Rectangle<int> a(r.getX() + (int)(i % 4) * cw, r.getY() + (int)(i / 4) * ch, cw - 10, ch);
      groups[i].label->setBounds(a.removeFromTop(18));
      for (auto& b : groups[i].buttons) { b->setBounds(a.removeFromTop(23)); a.removeFromTop(2); }
    }
  }
private:
  struct Group { std::unique_ptr<juce::Label> label; std::vector<std::unique_ptr<juce::TextButton>> buttons; };
  std::vector<Group> groups;
  juce::TextButton save { "Save preset..." }, open { "Open preset..." };
};

static std::vector<int> range(int from, int to) { std::vector<int> v; for (int i = from; i <= to; ++i) v.push_back(i); return v; }

HalodustEditor::HalodustEditor(HalodustProcessor& p) : AudioProcessorEditor(p), proc(p), vis(p) {
  setLookAndFeel(&look);
  addAndMakeVisible(vis);
  auto add = [this](const char* name, std::vector<Section> s) { tabs.addTab(name, col::bg, new ControlPage(proc, std::move(s)), true); };
  add("Grain", { { "Grain engine", { grainSize,density,overlap,position,posRand,jitter,grainFb,freeze,
                                     reverse,envShape,envSkew,spread,pan,grainLevel,through }, 8, false } });
  add("Noise & Texture", { { "Noise cloud", { noiseLevel,noiseColor,noiseDensity,noiseSize,noiseFreq,noiseSpread }, 6, false },
                           { "Shape and interaction", { noiseRes,noiseEnv,noiseFollow,noiseImprint }, 6, false } });
  add("Rhythm & Glitch", { { "Pattern", { rhythmDiv,grainSync,burst,steps,hits,rotate,polySteps,polyHits }, 8, false },
                           { "Glitch", { gate,stutter,repeats,skip,revRepeat }, 8, false } });
  add("Pitch & Spectral", { { "Grain pitch", { pitch,pitchRand,scale,detune,octUp,octDown }, 8, false },
                            { "Spectral", { specBlur,specSmear,specDust,specFreeze,vowelAmt,vowel }, 8, false } });
  std::vector<int> lfos = range(lfo1Shape, lfo3Phase);
  add("Modulation", { { "LFOs (shape, rate, sync, phase)", lfos, 8, false },
                      { "Matrix (source, target, amount)", range(mod1Src, mod8Amt), 6, false },
                      { "Step sequencer", range(step1, step16), 16, true },
                      { "Envelope follower", { envSpeed }, 8, false } });
  add("Effects", { { "Chain order (a repeated effect runs once)", range(slot1, slot8), 8, false },
                   { "Crush, drive, ring, shift", { bits,downsample,driveMode,drive,ringFreq,ringMix,shift,width }, 8, false },
                   { "Resonator and filter", { combNote,combFb,combMix,cutoff,filterRes,filterType }, 8, false },
                   { "Delay", { delayDiv,delayFb,delayMix }, 8, false },
                   { "Reverb, shimmer, air", { revSize,revDamp,diffusion,shimmer,revReverse,air,revMix }, 8, false } });
  auto* presetPage = new PresetPage(proc);
  presetPage->onSave = [this] { savePreset(); };
  presetPage->onOpen = [this] { openPreset(); };
  tabs.addTab("Presets", col::bg, presetPage, true);
  tabs.setTabBarDepth(28);
  addAndMakeVisible(tabs);

  const char* names[] = { "All", "Granular", "Texture", "Rhythm", "Modulation", "Pitch", "Spatial" };
  const int groups[] = { gNone, gGrain, gTexture, gRhythm, gMod, gPitch, gSpatial };
  for (int i = 0; i < 7; ++i) {
    auto b = std::make_unique<juce::TextButton>(names[i]);
    b->setTooltip("Randomise " + juce::String(names[i]) + ". Same preset, seed and intensity always give the same result.");
    b->onClick = [this, g = groups[i]] { proc.randomise(g); };
    addAndMakeVisible(*b); dice.push_back(std::move(b));
  }
  auto bar = [this](juce::Slider& s, juce::Label& l, const char* text) {
    s.setSliderStyle(juce::Slider::LinearHorizontal); s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 46, 18);
    l.setText(text, juce::dontSendNotification); addAndMakeVisible(s); addAndMakeVisible(l);
  };
  bar(intensity, intensityLabel, "Intensity"); bar(mix, mixLabel, "Dry / Wet"); bar(output, outputLabel, "Output dB");
  intensity.setRange(0, 1, 0.01); intensity.setValue(proc.intensity, juce::dontSendNotification);
  intensity.onValueChange = [this] { proc.intensity = (float)intensity.getValue(); };
  seedBox.setSliderStyle(juce::Slider::IncDecButtons); seedBox.setRange(1, 999999, 1);
  seedBox.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 62, 22);
  seedBox.setValue((double)proc.seed.load(), juce::dontSendNotification);
  seedBox.onValueChange = [this] { proc.seed = (uint32_t)seedBox.getValue(); };
  seedLabel.setText("Seed", juce::dontSendNotification);
  newSeed.onClick = [this] { seedBox.setValue(1 + juce::Random::getSystemRandom().nextInt(999998)); };
  addAndMakeVisible(seedBox); addAndMakeVisible(seedLabel); addAndMakeVisible(newSeed);
  mixAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "mix", mix);
  outAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "output", output);
  nameLabel.setJustificationType(juce::Justification::centredRight);
  nameLabel.setColour(juce::Label::textColourId, col::text);
  addAndMakeVisible(nameLabel);
  setSize(980, 700);
  startTimerHz(8);
  timerCallback();
}

HalodustEditor::~HalodustEditor() { setLookAndFeel(nullptr); }
void HalodustEditor::showTab(int i) { tabs.setCurrentTabIndex(i); }

void HalodustEditor::timerCallback() {
  nameLabel.setText(proc.presetName, juce::dontSendNotification);
  seedBox.setValue((double)proc.seed.load(), juce::dontSendNotification);
  intensity.setValue(proc.intensity, juce::dontSendNotification);
  if (auto* page = dynamic_cast<ControlPage*>(tabs.getCurrentContentComponent())) page->refresh();
}

void HalodustEditor::savePreset() {
  chooser = std::make_unique<juce::FileChooser>("Save preset", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.halodust");
  chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
    [this](const juce::FileChooser& fc) {
      auto f = fc.getResult(); if (f == juce::File()) return;
      f = f.withFileExtension("halodust"); proc.presetName = f.getFileNameWithoutExtension();
      if (!proc.stateXml()->writeTo(f))
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Halodust", "Could not write that file.");
    });
}

void HalodustEditor::openPreset() {
  chooser = std::make_unique<juce::FileChooser>("Open preset", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.halodust");
  chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
    [this](const juce::FileChooser& fc) {
      auto f = fc.getResult(); if (f == juce::File()) return;
      auto xml = juce::parseXML(f);
      if (xml == nullptr || !proc.restore(*xml))
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Halodust", "That is not a Halodust preset.");
    });
}

void HalodustEditor::paint(juce::Graphics& g) {
  g.fillAll(col::bg);
  g.setColour(col::accent); g.setFont(juce::Font(juce::FontOptions(22.0f, juce::Font::bold)));
  g.drawText("HALODUST", 14, 8, 160, 26, juce::Justification::centredLeft);
  g.setColour(col::dim); g.setFont(12.0f);
  g.drawText("granular glitch and texture processor", 150, 11, 300, 22, juce::Justification::centredLeft);
  g.drawText("RANDOMISE", 14, getHeight() - 68, 80, 26, juce::Justification::centredLeft);
}

void HalodustEditor::resized() {
  auto r = getLocalBounds();
  auto top = r.removeFromTop(40).reduced(14, 8); nameLabel.setBounds(top.removeFromRight(300));
  auto bottom = r.removeFromBottom(74).reduced(10, 4);
  vis.setBounds(r.removeFromTop(178).reduced(10, 0));
  tabs.setBounds(r.reduced(10, 6));
  auto row1 = bottom.removeFromTop(30).reduced(0, 2); row1.removeFromLeft(86);
  for (auto& b : dice) { b->setBounds(row1.removeFromLeft(86)); row1.removeFromLeft(4); }
  intensityLabel.setBounds(row1.removeFromLeft(66)); intensity.setBounds(row1);
  auto row2 = bottom.removeFromTop(34).reduced(0, 4);
  seedLabel.setBounds(row2.removeFromLeft(44)); seedBox.setBounds(row2.removeFromLeft(130));
  row2.removeFromLeft(6); newSeed.setBounds(row2.removeFromLeft(90)); row2.removeFromLeft(30);
  mixLabel.setBounds(row2.removeFromLeft(70)); mix.setBounds(row2.removeFromLeft(240)); row2.removeFromLeft(20);
  outputLabel.setBounds(row2.removeFromLeft(74)); output.setBounds(row2);
}
