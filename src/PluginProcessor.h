#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "WahDsp.h"

class CryWahProcessor final : public juce::AudioProcessor
{
public:
    CryWahProcessor();
    ~CryWahProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Cry Wah"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Current sweep position (0..1) for the editor's treadle animation.
    std::atomic<float> displayPosition { 0.5f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::array<wah::Wah, 2> engines;
    juce::AudioParameterFloat* positionParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CryWahProcessor)
};
