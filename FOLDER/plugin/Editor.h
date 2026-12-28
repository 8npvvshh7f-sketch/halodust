#pragma once
#include "Processor.h"
#include <juce_gui_basics/juce_gui_basics.h>

struct HalodustLook : juce::LookAndFeel_V4 {
  HalodustLook();
  void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};

class Visualiser : public juce::Component, private juce::Timer {
public:
  explicit Visualiser(HalodustProcessor&);
  void paint(juce::Graphics&) override;
  void tick();
private:
  void timerCallback() override { tick(); repaint(); }
  HalodustProcessor& proc;
  hd::Fft fft;
  float bands[96] {};
};

struct Section { juce::String title; std::vector<int> ids; int columns; bool vertical; };
class ControlPage;

class HalodustEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
  explicit HalodustEditor(HalodustProcessor&);
  ~HalodustEditor() override;
  void paint(juce::Graphics&) override;
  void resized() override;
  void showTab(int);
  Visualiser& visualiser() { return vis; }
private:
  void timerCallback() override;
  void savePreset();
  void openPreset();
  HalodustProcessor& proc;
  HalodustLook look;
  juce::TooltipWindow tips { this, 500 };
  Visualiser vis;
  juce::TabbedComponent tabs { juce::TabbedButtonBar::TabsAtTop };
  std::vector<std::unique_ptr<juce::TextButton>> dice;
  juce::Slider intensity, seedBox, mix, output;
  juce::Label intensityLabel, seedLabel, mixLabel, outputLabel, nameLabel;
  juce::TextButton newSeed { "New seed" };
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAtt, outAtt;
  std::unique_ptr<juce::FileChooser> chooser;
};
