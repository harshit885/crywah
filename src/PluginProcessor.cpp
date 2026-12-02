#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
constexpr int kPedalCC = 4; // MIDI "Foot Controller" - what most expression pedals send
}

juce::AudioProcessorValueTreeState::ParameterLayout CryWahProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back(std::make_unique<AudioParameterBool>(ParameterID{ "active", 1 }, "Active", true));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID{ "mode", 1 }, "Mode",
                                                       StringArray{ "Manual (Pedal)", "Auto-Wah", "LFO" }, 0));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{ "position", 1 }, "Pedal",
                                                      NormalisableRange<float>(0.f, 1.f, 0.001f), 0.5f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{ "q", 1 }, "Resonance (Q)",
                                                      NormalisableRange<float>(1.f, 12.f, 0.01f, 0.7f), 5.f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{ "heel", 1 }, "Heel Freq",
                                                      NormalisableRange<float>(250.f, 800.f, 1.f, 0.7f), 450.f,
                                                      AudioParameterFloatAttributes().withLabel("Hz")));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{ "toe", 1 }, "Toe Freq",
                                                      NormalisableRange<float>(1000.f, 3500.f, 1.f, 0.7f), 1800.f,
                                                      AudioParameterFloatAttributes().withLabel("Hz")));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{ "sens", 1 }, "Auto Sensitivity",
                                                      NormalisableRange<float>(0.f, 1.f, 0.001f), 0.5f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{ "decay", 1 }, "Auto Decay",
                                                      NormalisableRange<float>(20.f, 600.f, 1.f, 0.6f), 120.f,
                                                      AudioParameterFloatAttributes().withLabel("ms")));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{ "rate", 1 }, "LFO Rate",
                                                      NormalisableRange<float>(0.1f, 10.f, 0.01f, 0.5f), 1.5f,
                                                      AudioParameterFloatAttributes().withLabel("Hz")));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{ "level", 1 }, "Level",
                                                      NormalisableRange<float>(-12.f, 12.f, 0.1f), 0.f,
                                                      AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{ "mix", 1 }, "Mix",
                                                      NormalisableRange<float>(0.f, 1.f, 0.001f), 1.f));
    return { p.begin(), p.end() };
}

CryWahProcessor::CryWahProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", createLayout())
{
    positionParam = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("position"));
}

bool CryWahProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (in != out) return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void CryWahProcessor::prepareToPlay(double sr, int)
{
    for (auto& e : engines) e.prepare(sr);
}

void CryWahProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    // MIDI expression pedal -> Pedal parameter
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isController() && m.getControllerNumber() == kPedalCC && positionParam != nullptr)
            positionParam->setValueNotifyingHost(m.getControllerValue() / 127.0f);
    }

    const int numCh = juce::jmin(buffer.getNumChannels(), 2);

    if (*apvts.getRawParameterValue("active") < 0.5f)
        return;

    wah::Params p;
    p.mode        = static_cast<wah::Mode>(juce::roundToInt(apvts.getRawParameterValue("mode")->load()));
    p.position    = apvts.getRawParameterValue("position")->load();
    p.q           = apvts.getRawParameterValue("q")->load();
    p.minHz       = apvts.getRawParameterValue("heel")->load();
    p.maxHz       = juce::jmax(p.minHz + 100.0, (double) apvts.getRawParameterValue("toe")->load());
    p.autoSens    = apvts.getRawParameterValue("sens")->load();
    p.autoDecayMs = apvts.getRawParameterValue("decay")->load();
    p.lfoRateHz   = apvts.getRawParameterValue("rate")->load();
    p.outputGain  = juce::Decibels::decibelsToGain((double) apvts.getRawParameterValue("level")->load());
    p.mix         = apvts.getRawParameterValue("mix")->load();

    for (int ch = 0; ch < numCh; ++ch)
    {
        auto& e = engines[(size_t) ch];
        e.setParams(p);
        auto* d = buffer.getWritePointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            d[i] = e.processSample(d[i]);
    }

    displayPosition.store((float) engines[0].currentPosition());
}

juce::AudioProcessorEditor* CryWahProcessor::createEditor()
{
    return new CryWahEditor(*this);
}

void CryWahProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, dest);
}

void CryWahProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CryWahProcessor();
}
