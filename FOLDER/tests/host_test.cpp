// Loads the built .vst3 the way a DAW does, then processes audio and round-trips state.
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>
int main(int argc, char** argv) {
  if (argc < 2) return 2;
  juce::ScopedJuceInitialiser_GUI gui;
  int fails = 0;
  auto check = [&](bool ok, const char* what) { printf("%s %s\n", ok ? "ok  " : "FAIL", what); if (!ok) ++fails; };
  juce::VST3PluginFormat format;
  juce::OwnedArray<juce::PluginDescription> found;
  format.findAllTypesForFile(found, argv[1]);
  check(found.size() == 1, "host finds the plugin");
  if (found.isEmpty()) return 1;
  juce::String error;
  auto plugin = format.createInstanceFromDescription(*found[0], 48000, 512, error);
  check(plugin != nullptr, "instance created");
  if (plugin == nullptr) { puts(error.toRawUTF8()); return 1; }
  plugin->enableAllBuses();
  plugin->prepareToPlay(48000, 512);
  for (auto* q : plugin->getParameters()) if (q->getName(64) == "Burst Grains" || q->getName(64) == "Envelope") printf("     %s: steps=%d discrete=%d\n", q->getName(64).toRawUTF8(), q->getNumSteps(), (int)q->isDiscrete());
  printf("     %d parameters, latency %d samples\n", plugin->getParameters().size(), plugin->getLatencySamples());
  check(plugin->getLatencySamples() == 1024, "latency reported to host");
  juce::AudioBuffer<float> buffer(juce::jmax(2, plugin->getTotalNumInputChannels()), 512);
  juce::MidiBuffer midi;
  juce::Random random(5);
  // Hosts only send valid steps to discrete parameters, so the test does too.
  auto randomValue = [&](juce::AudioProcessorParameter* p) {
    const float v = random.nextFloat(); const int steps = p->getNumSteps();
    return (steps > 1 && steps < 1000) ? std::round(v * (float)(steps - 1)) / (float)(steps - 1) : v; };
  double energy = 0; bool finite = true;
  for (int block = 0; block < 400; ++block) {
    for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) buffer.setSample(c, i, 0.3f * std::sin(0.03f * (float)(block * 512 + i)));
    if (block % 20 == 10) for (auto* p : plugin->getParameters()) if (random.nextFloat() < 0.3f && p->getName(64) != "Bypass") p->setValueNotifyingHost(randomValue(p));
    plugin->processBlock(buffer, midi);
    for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) { auto v = buffer.getSample(c, i); finite = finite && std::isfinite(v) && std::abs(v) <= 1.0f; energy += v * v; }
  }
  check(finite, "output finite and below 0 dBFS during heavy automation");
  check(energy > 1.0, "plugin produces audio");
  juce::MemoryBlock state; plugin->getStateInformation(state);
  std::vector<float> saved; for (auto* p : plugin->getParameters()) saved.push_back(p->getValue());
  for (auto* p : plugin->getParameters()) p->setValueNotifyingHost(randomValue(p));
  plugin->processBlock(buffer, midi);
  plugin->setStateInformation(state.getData(), (int)state.getSize());
  plugin->processBlock(buffer, midi);
  auto second = format.createInstanceFromDescription(*found[0], 48000, 512, error);
  second->setStateInformation(state.getData(), (int)state.getSize());
  int wrong = 0;
  for (int i = 0; i < second->getParameters().size(); ++i)
    if (second->getParameters()[i]->getName(64) != "Bypass" && std::abs(second->getParameters()[i]->getValue() - saved[(size_t)i]) > 1.0e-3f) {
      if (++wrong <= 6) printf("     mismatch %s: saved %.4f restored %.4f\n", second->getParameters()[i]->getName(64).toRawUTF8(), saved[(size_t)i], second->getParameters()[i]->getValue()); }
  check(wrong == 0, "saved state restores into a new instance");
  plugin->releaseResources();
  printf("%s\n", fails ? "HOST TEST FAILED" : "HOST TEST PASSED");
  return fails ? 1 : 0;
}
