#include "PluginEditor.h"

namespace
{
const juce::Colour kAmber   { 0xffe8a33d };
const juce::Colour kPanel   { 0xff161616 };
const juce::Colour kPanel2  { 0xff262626 };
const juce::Colour kText    { 0xffd8d8d8 };
const juce::Colour kDimText { 0xff8a8a8a };
}

//==============================================================================
CryLookAndFeel::CryLookAndFeel()
{
    setColour(juce::Slider::textBoxTextColourId, kText);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Label::textColourId, kText);
    setColour(juce::ComboBox::backgroundColourId, kPanel2);
    setColour(juce::ComboBox::textColourId, kText);
    setColour(juce::ComboBox::outlineColourId, kAmber.withAlpha(0.6f));
    setColour(juce::ComboBox::arrowColourId, kAmber);
    setColour(juce::PopupMenu::backgroundColourId, kPanel);
    setColour(juce::PopupMenu::textColourId, kText);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kAmber.withAlpha(0.35f));
}

void CryLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                                      float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(6.0f);
    const float r = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    // outer ring + track
    g.setColour(juce::Colour(0xff0b0b0b));
    g.fillEllipse(c.x - r, c.y - r, 2.0f * r, 2.0f * r);

    juce::Path track;
    track.addCentredArc(c.x, c.y, r * 0.9f, r * 0.9f, 0.0f, startAngle, endAngle, true);
    g.setColour(juce::Colour(0xff333333));
    g.strokePath(track, juce::PathStrokeType(3.0f));

    juce::Path arc;
    arc.addCentredArc(c.x, c.y, r * 0.9f, r * 0.9f, 0.0f, startAngle, angle, true);
    g.setColour(kAmber);
    g.strokePath(arc, juce::PathStrokeType(3.0f));

    // knob cap
    const float kr = r * 0.7f;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff515151), c.x - kr, c.y - kr,
                                           juce::Colour(0xff1b1b1b), c.x + kr, c.y + kr, false));
    g.fillEllipse(c.x - kr, c.y - kr, 2.0f * kr, 2.0f * kr);
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    g.drawEllipse(c.x - kr, c.y - kr, 2.0f * kr, 2.0f * kr, 1.0f);

    // pointer
    juce::Path p;
    p.addRoundedRectangle(-1.8f, -kr + 2.0f, 3.6f, kr * 0.45f, 1.5f);
    p.applyTransform(juce::AffineTransform::rotation(angle).translated(c.x, c.y));
    g.setColour(juce::Colours::white);
    g.fillPath(p);
}

void CryLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto area = b.getLocalBounds().toFloat();
    const float d = juce::jmin(area.getHeight() - 8.0f, 26.0f);
    auto led = juce::Rectangle<float>(area.getX() + 4.0f, area.getCentreY() - d * 0.5f, d, d);

    g.setColour(juce::Colour(0xff0b0b0b));
    g.fillEllipse(led.expanded(3.0f));
    const bool on = b.getToggleState();
    g.setColour(on ? juce::Colour(0xffff5533) : juce::Colour(0xff3a1a14));
    g.fillEllipse(led);
    if (on)
    {
        g.setColour(juce::Colour(0xffff5533).withAlpha(0.25f));
        g.fillEllipse(led.expanded(5.0f));
    }

    g.setColour(highlighted ? juce::Colours::white : kText);
    g.setFont(15.0f);
    g.drawText(b.getButtonText(), area.withTrimmedLeft(d + 14.0f).toNearestInt(),
               juce::Justification::centredLeft);
}

//==============================================================================
Treadle::Treadle(CryWahProcessor& p, juce::Slider& s) : proc(p), slider(s)
{
    startTimerHz(30);
}

void Treadle::setFromMouse(const juce::MouseEvent& e)
{
    const float h = (float) juce::jmax(1, getHeight());
    // up = toe down (more treble), like pressing the front of the pedal
    slider.setValue(juce::jlimit(0.0f, 1.0f, 1.0f - e.position.y / h), juce::sendNotificationSync);
}

void Treadle::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(4.0f);
    const float pos = juce::jlimit(0.0f, 1.0f, proc.displayPosition.load());

    // pedal body
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2c2c2c), b.getX(), b.getY(),
                                           juce::Colour(0xff0f0f0f), b.getX(), b.getBottom(), false));
    g.fillRoundedRectangle(b, 22.0f);
    g.setColour(juce::Colour(0xff000000));
    g.drawRoundedRectangle(b, 22.0f, 2.0f);

    // treadle plate
    auto plate = b.reduced(26.0f, 22.0f);
    const float shade = 0.35f + 0.45f * pos;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff9a9a9a).withMultipliedBrightness(shade + 0.4f),
                                           plate.getX(), plate.getY(),
                                           juce::Colour(0xff3a3a3a), plate.getX(), plate.getBottom(), false));
    g.fillRoundedRectangle(plate, 12.0f);

    // ridges: spacing squeezes toward the end that is pushed down
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    const int n = 14;
    const float skew = 1.0f + (0.5f - pos) * 0.9f;
    for (int i = 1; i < n; ++i)
    {
        const float t = std::pow((float) i / (float) n, skew);
        const float yy = plate.getY() + t * plate.getHeight();
        g.fillRoundedRectangle(plate.getX() + 14.0f, yy - 1.5f, plate.getWidth() - 28.0f, 3.0f, 1.5f);
    }

    // heel / toe labels
    g.setColour(kDimText);
    g.setFont(13.0f);
    g.drawText("TOE", getLocalBounds().withHeight(22).toNearestInt(), juce::Justification::centred);
    g.drawText("HEEL", getLocalBounds().withTop(getHeight() - 22).toNearestInt(), juce::Justification::centred);

    // frequency readout
    const double heel = proc.apvts.getRawParameterValue("heel")->load();
    const double toe  = juce::jmax(heel + 100.0, (double) proc.apvts.getRawParameterValue("toe")->load());
    const int hz = juce::roundToInt((float) (heel * std::pow(toe / heel, (double) pos)));
    g.setColour(kAmber);
    g.setFont(20.0f);
    g.drawText(juce::String(hz) + " Hz", plate.toNearestInt(), juce::Justification::centred);
}

//==============================================================================
CryWahEditor::CryWahEditor(CryWahProcessor& p)
    : juce::AudioProcessorEditor(&p), proc(p), treadle(p, posSlider)
{
    setLookAndFeel(&laf);

    posSlider.setSliderStyle(juce::Slider::LinearVertical);
    posSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    posAtt = std::make_unique<SliderAtt>(proc.apvts, "position", posSlider);
    addAndMakeVisible(treadle);

    if (auto* modeParam = dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter("mode")))
        modeBox.addItemList(modeParam->choices, 1);
    addAndMakeVisible(modeBox);
    modeAtt = std::make_unique<ComboAtt>(proc.apvts, "mode", modeBox);

    addAndMakeVisible(activeButton);
    activeAtt = std::make_unique<ButtonAtt>(proc.apvts, "active", activeButton);

    knobs = { &qK, &heelK, &toeK, &levelK, &mixK, &sensK, &decayK, &rateK };
    addKnob(qK,     "q",     "RESONANCE");
    addKnob(heelK,  "heel",  "HEEL FREQ");
    addKnob(toeK,   "toe",   "TOE FREQ");
    addKnob(levelK, "level", "LEVEL");
    addKnob(mixK,   "mix",   "MIX");
    addKnob(sensK,  "sens",  "AUTO SENS");
    addKnob(decayK, "decay", "AUTO DECAY");
    addKnob(rateK,  "rate",  "LFO RATE");

    // Size last: setSize() triggers resized(), which needs every child created.
    setSize(640, 580);
}

CryWahEditor::~CryWahEditor()
{
    setLookAndFeel(nullptr);
}

void CryWahEditor::addKnob(Knob& k, const juce::String& id, const juce::String& text)
{
    k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 84, 18);
    k.label.setText(text, juce::dontSendNotification);
    k.label.setJustificationType(juce::Justification::centred);
    k.label.setColour(juce::Label::textColourId, kDimText);
    k.label.setFont(juce::Font(12.0f));
    addAndMakeVisible(k.slider);
    addAndMakeVisible(k.label);
    k.att = std::make_unique<SliderAtt>(proc.apvts, id, k.slider);
}

void CryWahEditor::paint(juce::Graphics& g)
{
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1f1f1f), 0.0f, 0.0f,
                                           juce::Colour(0xff0a0a0a), 0.0f, (float) getHeight(), false));
    g.fillAll();

    g.setColour(kAmber);
    g.setFont(30.0f);
    g.drawText("CRY WAH", 20, 10, 300, 40, juce::Justification::centredLeft);
    g.setColour(kDimText);
    g.setFont(12.0f);
    g.drawText("Cry Baby style wah", 22, 44, 300, 16, juce::Justification::centredLeft);

    g.setColour(kPanel);
    g.fillRoundedRectangle(10.0f, 330.0f, (float) getWidth() - 20.0f, (float) getHeight() - 340.0f, 14.0f);
}

void CryWahEditor::resized()
{
    for (auto* k : knobs)
        if (k == nullptr)
            return;

    auto area = getLocalBounds();
    area.removeFromTop(66);

    auto top = area.removeFromTop(250);
    treadle.setBounds(top.withSizeKeepingCentre(260, 240));

    modeBox.setBounds(top.getX() + 20, top.getY() + 20, 140, 28);
    activeButton.setBounds(top.getRight() - 160, top.getY() + 20, 140, 30);

    area.removeFromTop(14);
    auto grid = area.reduced(14, 4);
    const int cols = 4, rows = 2;
    const int cw = grid.getWidth() / cols, rh = grid.getHeight() / rows;
    for (int i = 0; i < 8; ++i)
    {
        auto cell = juce::Rectangle<int>(grid.getX() + (i % cols) * cw, grid.getY() + (i / cols) * rh, cw, rh);
        knobs[(size_t) i]->label.setBounds(cell.removeFromTop(16));
        knobs[(size_t) i]->slider.setBounds(cell.reduced(8, 0));
    }
}
