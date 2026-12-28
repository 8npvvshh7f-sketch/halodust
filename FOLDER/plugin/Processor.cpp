#include "Processor.h"
#include "Editor.h"
using namespace hd;

// JUCE's integer parameter is not flagged discrete, so VST3 hosts would treat it as continuous.
struct DiscreteInt : juce::AudioParameterInt {
  using juce::AudioParameterInt::AudioParameterInt;
  bool isDiscrete() const override { return true; }
};

static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
  juce::AudioProcessorValueTreeState::ParameterLayout out;
  for (int i = 0; i < numParams; ++i) {
    const auto& p = table()[i];
    const juce::ParameterID id { p.id, 1 };
    if (isChoice(i)) {
      juce::StringArray items;
      if (isDestChoice(i)) for (int k = 0; k < numDests(); ++k) items.add(table()[destParam(k)].name);
      else items = juce::StringArray::fromTokens(p.choices, "|", "");
      out.add(std::make_unique<juce::AudioParameterChoice>(id, p.name, items, (int)p.def));
    } else if (isInteger(i)) {
      out.add(std::make_unique<DiscreteInt>(id, p.name, (int)p.lo, (int)p.hi, (int)p.def));
    } else {
      juce::NormalisableRange<float> range(p.lo, p.hi, isInteger(i) ? 1.0f : 0.0f, skewOf(p));
      auto text = [i](float v, int) { return isInteger(i) ? juce::String((int)std::round(v))
                                             : juce::String(v, std::abs(v) >= 100 ? 0 : std::abs(v) >= 10 ? 1 : 2); };
      out.add(std::make_unique<juce::AudioParameterFloat>(id, p.name, range, p.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction(text)));
    }
  }
  return out;
}

HalodustProcessor::HalodustProcessor()
  : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                    .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
    apvts(*this, nullptr, "params", layout()) {
  for (int i = 0; i < numParams; ++i) raw[i] = apvts.getRawParameterValue(table()[i].id);
}

bool HalodustProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
  auto o = l.getMainOutputChannelSet();
  return (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()) && l.getMainInputChannelSet() == o;
}

void HalodustProcessor::prepareToPlay(double sr, int) {
  engine.prepare(sr);
  engine.setSeed(engineSeed = seed.load());
  setLatencySamples(engine.latency());
  bypassDelay.setSize(2, engine.latency()); bypassDelay.clear(); bypassPos = 0;
}

Values HalodustProcessor::current() const {
  Values v; for (int i = 0; i < numParams; ++i) v[i] = raw[i]->load(); return v;
}

void HalodustProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
  juce::ScopedNoDenormals noDenormals;
  const int n = buffer.getNumSamples();
  if (n == 0 || buffer.getNumChannels() == 0) return;
  if (const auto s = seed.load(); s != engineSeed) engine.setSeed(engineSeed = s);
  Transport t;
  if (auto* head = getPlayHead())
    if (auto pos = head->getPosition()) {
      t.bpm = pos->getBpm().orFallback(120.0);
      t.ppq = pos->getPpqPosition().orFallback(0.0);
      t.playing = pos->getIsPlaying() && pos->getPpqPosition().hasValue();
    }
  float* l = buffer.getWritePointer(0);
  float* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : l;
  engine.process(current(), t, l, r, n);
  int w = scopePos.load(std::memory_order_relaxed);
  for (int i = 0; i < n; ++i) { scope[w].store((l[i] + r[i]) * 0.5f, std::memory_order_relaxed); w = (w + 1) % scopeSize; }
  scopePos.store(w, std::memory_order_relaxed);
}

void HalodustProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
  const int size = bypassDelay.getNumSamples();
  if (size == 0) return;
  const int chans = juce::jmin(2, buffer.getNumChannels());
  int p = bypassPos;
  for (int c = 0; c < chans; ++c) {
    auto* d = buffer.getWritePointer(c); auto* m = bypassDelay.getWritePointer(c); p = bypassPos;
    for (int i = 0; i < buffer.getNumSamples(); ++i) { std::swap(d[i], m[p]); p = (p + 1) % size; }
  }
  bypassPos = p;
}

void HalodustProcessor::apply(const Values& v) {
  for (int i = 0; i < numParams; ++i)
    if (auto* p = apvts.getParameter(table()[i].id)) {
      p->beginChangeGesture();
      p->setValueNotifyingHost(p->convertTo0to1(v[i]));
      p->endChangeGesture();
    }
}

void HalodustProcessor::loadFactory(int index) {
  int count; const auto* list = presets(count);
  if (index < 0 || index >= count) return;
  Values v; loadPreset(list[index], v);
  base = v; presetName = list[index].name; apply(v);
}

void HalodustProcessor::randomise(int group) {
  auto v = current();
  Values target = v;
  hd::randomise(target, base, group, intensity, seed.load(), locked);
  apply(target);
}

std::unique_ptr<juce::XmlElement> HalodustProcessor::stateXml() {
  auto xml = apvts.copyState().createXml();
  juce::String locks, baseText;
  for (int i = 0; i < numParams; ++i) {
    if (locked[i]) locks << table()[i].id << " ";
    baseText << table()[i].id << "=" << juce::String(base[i], 6) << " ";
  }
  xml->setAttribute("seed", (int)seed.load());
  xml->setAttribute("intensity", intensity);
  xml->setAttribute("locks", locks);
  xml->setAttribute("base", baseText);
  xml->setAttribute("preset", presetName);
  return xml;
}

bool HalodustProcessor::restore(const juce::XmlElement& xml) {
  if (!xml.hasTagName("params")) return false;
  apvts.replaceState(juce::ValueTree::fromXml(xml));
  seed = (uint32_t)xml.getIntAttribute("seed", 1);
  intensity = juce::jlimit(0.0f, 1.0f, (float)xml.getDoubleAttribute("intensity", 0.5));
  presetName = xml.getStringAttribute("preset", "Init");
  auto locks = juce::StringArray::fromTokens(xml.getStringAttribute("locks"), " ", "");
  for (int i = 0; i < numParams; ++i) locked[i] = locks.contains(table()[i].id);
  base = Values();
  for (auto& kv : juce::StringArray::fromTokens(xml.getStringAttribute("base"), " ", "")) {
    const int i = findParam(kv.upToFirstOccurrenceOf("=", false, false).toRawUTF8());
    if (i >= 0) base[i] = kv.fromFirstOccurrenceOf("=", false, false).getFloatValue();
  }
  return true;
}

void HalodustProcessor::getStateInformation(juce::MemoryBlock& dest) { copyXmlToBinary(*stateXml(), dest); }
void HalodustProcessor::setStateInformation(const void* data, int size) {
  if (auto xml = getXmlFromBinary(data, size)) restore(*xml);
}

juce::AudioProcessorEditor* HalodustProcessor::createEditor() { return new HalodustEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HalodustProcessor(); }
