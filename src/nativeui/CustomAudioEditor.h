#pragma once

#include "JuceHeader.h"
#include "RNBO.h"
#include "RNBO_JuceAudioProcessor.h"

// Knob con scatti (step) e curva (skew < 1 = più preciso sui valori piccoli)
class SteppedKnob : public juce::Slider
{
public:
    double step = 0.0;
    double skew = 1.0;

    double snapValue (double value, DragMode) override
    {
        if (step <= 0.0)
            return value;

        return getMinimum() + step * std::round ((value - getMinimum()) / step);
    }

    double proportionOfLengthToValue (double proportion) override
    {
        if (skew == 1.0)
            return juce::Slider::proportionOfLengthToValue (proportion);

        return getMinimum() + (getMaximum() - getMinimum()) * std::pow (proportion, 1.0 / skew);
    }

    double valueToProportionOfLength (double value) override
    {
        if (skew == 1.0)
            return juce::Slider::valueToProportionOfLength (value);

        return std::pow ((value - getMinimum()) / (getMaximum() - getMinimum()), skew);
    }
};

// Stile: knob neri con arco rosso scuro luminoso
class DarkLook : public juce::LookAndFeel_V4
{
public:
    DarkLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float position, float startAngle, float endAngle,
                           juce::Slider&) override;
};

class CustomAudioEditor : public juce::AudioProcessorEditor
{
public:
    CustomAudioEditor (RNBO::JuceAudioProcessor* const p, RNBO::CoreObject& rnboObject);
    ~CustomAudioEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Control
    {
        SteppedKnob knob;
        juce::Label label;
        std::unique_ptr<juce::SliderParameterAttachment> attachment;
    };

    static constexpr int numKnobs = 14;

    // L'ordine conta: stile, poi controlli, poi collegamenti ai parametri
    DarkLook _look;

    std::array<Control, numKnobs> _controls;
    juce::TextButton _filter, _slope;
    std::unique_ptr<juce::ButtonParameterAttachment> _filterAtt, _slopeAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CustomAudioEditor)
};
