#include "../plugin/Editor.h"
#include <cstdio>
int main(int argc, char** argv) {
  juce::ScopedJuceInitialiser_GUI gui;
  if (argc < 2) return 2;
  HalodustProcessor proc;
  proc.prepareToPlay(48000, 512);
  proc.loadFactory(2);
  std::unique_ptr<HalodustEditor> ed(dynamic_cast<HalodustEditor*>(proc.createEditor()));
  juce::AudioBuffer<float> b(2, 512); juce::MidiBuffer m;
  for (int k = 0; k < 500; ++k) {
    for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample(c, i, 0.3f * std::sin(0.031f * (float)(k * 512 + i)) + 0.1f * std::sin(0.093f * (float)(k * 512 + i)));
    proc.processBlock(b, m);
  }
  const char* names[] = { "grain","noise","rhythm","pitch","mod","fx","presets" };
  for (int t = 0; t < 7; ++t) {
    ed->showTab(t); ed->visualiser().tick();
    auto img = ed->createComponentSnapshot(ed->getLocalBounds());
    juce::File f = juce::File(argv[1]).getChildFile(juce::String(names[t]) + ".png"); f.deleteFile();
    juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os);
  }
  puts("screenshots written");
  return 0;
}
