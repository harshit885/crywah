#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// Dark/amber look: round knobs with a lit arc, LED footswitch.
class CryLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    CryLookAndFeel();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float sliderPos,
                          float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
};

// The wah treadle. Drag up/down to rock it; it also follows automation, MIDI,
// Auto-Wah and LFO movement via the processor's displayPosition.
class Treadle final : public juce::Component, private juce::Timer
{
public:
    Treadle(CryWahProcessor& p, juce::Slider& posSlider);
    ~Treadle() override { stopTimer(); }

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent& e) override { setFromMouse(e); }
    void mouseDrag(const juce::MouseEvent& e) override { setFromMouse(e); }

private:
    void timerCallback() override { repaint(); }
    void setFromMouse(const juce::MouseEvent& e);

    CryWahProcessor& proc;
    juce::Slider& slider;
};

class CryWahEditor final : public juce::AudioProcessorEditor
{
public:
    explicit CryWahEditor(CryWahProcessor&);
    ~CryWahEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<SliderAtt> att;
    };

    void addKnob(Knob&, const juce::String& paramId, const juce::String& text);

    CryWahProcessor& proc;
    CryLookAndFeel laf;

    juce::Slider posSlider; // hidden; carries the "position" parameter for the treadle
    std::unique_ptr<SliderAtt> posAtt;
    Treadle treadle;

    juce::ComboBox modeBox;
    std::unique_ptr<ComboAtt> modeAtt;
    juce::ToggleButton activeButton { "ACTIVE" };
    std::unique_ptr<ButtonAtt> activeAtt;

    Knob qK, heelK, toeK, levelK, mixK, sensK, decayK, rateK;
    std::array<Knob*, 8> knobs {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CryWahEditor)
};
