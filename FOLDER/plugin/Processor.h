#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../core/engine.h"
#include "../core/presets.h"
#include "../core/random.h"

class HalodustProcessor : public juce::AudioProcessor {
public:
  HalodustProcessor();
  void prepareToPlay(double, int) override;
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout&) const override;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  void reset() override { engine.reset(); }
  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "Halodust"; }
  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 12.0; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock&) override;
  void setStateInformation(const void*, int) override;

  // Message-thread helpers used by the editor.
  hd::Values current() const;
  void apply(const hd::Values&);
  void loadFactory(int index);
  void randomise(int group);
  std::unique_ptr<juce::XmlElement> stateXml();
  bool restore(const juce::XmlElement&);

  juce::AudioProcessorValueTreeState apvts;
  hd::Engine engine;
  std::atomic<uint32_t> seed { 1 };
  float intensity = 0.5f;
  bool locked[hd::numParams] {};
  hd::Values base;
  juce::String presetName { "Init" };

  static constexpr int scopeSize = 2048;
  std::atomic<float> scope[scopeSize] {};
  std::atomic<int> scopePos { 0 };
private:
  std::atomic<float>* raw[hd::numParams] {};
  uint32_t engineSeed = 0;
  juce::AudioBuffer<float> bypassDelay;
  int bypassPos = 0;
};
