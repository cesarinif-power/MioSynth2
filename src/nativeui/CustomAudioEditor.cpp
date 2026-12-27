#include "CustomAudioEditor.h"

namespace
{
    const juce::Colour background { 0xff0c0c0e };
    const juce::Colour knobBlack  { 0xff050506 };
    const juce::Colour rim        { 0xff2a2a2f };
    const juce::Colour darkRed    { 0xff9e1220 };
    const juce::Colour textColour { 0xffc9c6c4 };

    juce::RangedAudioParameter& findParameter (RNBO::JuceAudioProcessor* p, const juce::String& name)
    {
        for (auto* param : p->getParameters())
            if (param->getName (128) == name)
                return static_cast<juce::RangedAudioParameter&> (*param);

        // Succede solo se rinomini un param nella patch
        jassertfalse;
        throw std::runtime_error ("Parametro non trovato: " + name.toStdString());
    }
}

DarkLook::DarkLook()
{
    setColour (juce::Slider::textBoxTextColourId, textColour);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, textColour);
    setColour (juce::TextButton::buttonColourId, knobBlack);
    setColour (juce::TextButton::buttonOnColourId, darkRed);
    setColour (juce::TextButton::textColourOffId, textColour);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::ComboBox::outlineColourId, rim);
}

void DarkLook::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                 float position, float startAngle, float endAngle,
                                 juce::Slider& slider)
{
    auto area = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (10.0f);
    const auto radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto centre = area.getCentre();
    const auto angle  = startAngle + position * (endAngle - startAngle);

    // Se il range è bipolare (Transpose) l'arco parte dal centro
    const bool bipolar = slider.getMinimum() < 0.0;
    const auto from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;

    auto arc = [&] (float a, float b)
    {
        juce::Path path;
        path.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, a, b, true);
        return path;
    };

    auto stroke = [&] (const juce::Path& path, juce::Colour colour, float thickness)
    {
        g.setColour (colour);
        g.strokePath (path, juce::PathStrokeType (thickness, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    };

    stroke (arc (startAngle, endAngle), rim, 4.0f);

    // Bagliore: tre tratti larghi e trasparenti sotto quello pieno
    const auto lit = arc (juce::jmin (from, angle), juce::jmax (from, angle));
    stroke (lit, darkRed.withAlpha (0.12f), 16.0f);
    stroke (lit, darkRed.withAlpha (0.22f), 11.0f);
    stroke (lit, darkRed.withAlpha (0.45f), 7.0f);
    stroke (lit, darkRed.brighter (0.25f), 4.0f);

    // Corpo nero del knob
    const auto body = juce::Rectangle<float> (radius * 1.55f, radius * 1.55f).withCentre (centre);
    g.setColour (knobBlack);
    g.fillEllipse (body);
    g.setColour (rim);
    g.drawEllipse (body, 1.5f);

    // Indicatore
    juce::Path pointer;
    pointer.addRoundedRectangle (-2.0f, -radius * 0.70f, 4.0f, radius * 0.35f, 2.0f);
    g.setColour (darkRed.brighter (0.5f));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

CustomAudioEditor::CustomAudioEditor (RNBO::JuceAudioProcessor* const p, RNBO::CoreObject&)
    : AudioProcessorEditor (p)
{
    setLookAndFeel (&_look);

    enum class Kind { wave, semitones, pitch, hertz, plain, percent, time };
    struct Info { const char* id; const char* name; Kind kind; };

    // Stesso ordine della disposizione sullo schermo
    const Info info[numKnobs] = {
        { "selection",       "Onda",         Kind::wave },
        { "transpose",       "Transpose",    Kind::semitones },
        { "pitch_env_depth", "Pitch Env",    Kind::pitch },
        { "cutoff1",         "Cutoff",       Kind::hertz },
        { "risonance1",      "Risonanza",    Kind::plain },
        { "flt_env_depth",   "Env Filtro",   Kind::hertz },
        { "attack",          "Attack",       Kind::time },
        { "decay",           "Decay",        Kind::time },
        { "sustain",         "Sustain",      Kind::percent },
        { "release",         "Release",      Kind::time },
        { "filt_attack",     "Attack",       Kind::time },
        { "filt_decay",      "Decay",        Kind::time },
        { "filt_sustain",    "Sustain",      Kind::percent },
        { "filt_release",    "Release",      Kind::time }
    };

    for (int i = 0; i < numKnobs; ++i)
    {
        auto& control = _controls[(size_t) i];
        auto& knob = control.knob;
        const auto kind = info[i].kind;

        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 100, 22);

        if (kind == Kind::wave)      knob.step = 1.0;
        if (kind == Kind::semitones) knob.step = 12.0;
        if (kind == Kind::time)      knob.skew = 0.35;

        control.attachment = std::make_unique<juce::SliderParameterAttachment> (findParameter (p, info[i].id), knob);

        knob.textFromValueFunction = [kind] (double v)
        {
            const int n = juce::roundToInt (v);

            switch (kind)
            {
                case Kind::wave:
                {
                    const char* names[] = { "Sinusoide", "Triangolo", "Sega", "Quadra" };
                    return juce::String (names[juce::jlimit (0, 3, (int) v)]);
                }
                case Kind::semitones: return (n > 0 ? "+" : "") + juce::String (n);
                case Kind::pitch:     return juce::String (v, 1) + " st";
                case Kind::hertz:     return juce::String (n) + " Hz";
                case Kind::percent:   return juce::String (juce::roundToInt (v * 100.0)) + " %";
                case Kind::time:      return juce::String (n) + " ms";
                case Kind::plain:     break;
            }

            return juce::String (v, 2);
        };
        knob.updateText();

        control.label.setText (info[i].name, juce::dontSendNotification);
        control.label.setJustificationType (juce::Justification::centred);

        addAndMakeVisible (knob);
        addAndMakeVisible (control.label);
    }

    for (auto* button : { &_filter, &_slope })
    {
        button->setClickingTogglesState (true);
        addAndMakeVisible (button);
    }

    _filter.onStateChange = [this] { _filter.setButtonText (_filter.getToggleState() ? "Filtro acceso" : "Filtro spento"); };
    _slope.onStateChange  = [this] { _slope.setButtonText (_slope.getToggleState() ? "24 dB/ott" : "12 dB/ott"); };

    _filterAtt = std::make_unique<juce::ButtonParameterAttachment> (findParameter (p, "seq"), _filter);
    _slopeAtt  = std::make_unique<juce::ButtonParameterAttachment> (findParameter (p, "sel_12_24"), _slope);

    _filter.onStateChange();
    _slope.onStateChange();

    setSize (880, 420);
}

CustomAudioEditor::~CustomAudioEditor()
{
    setLookAndFeel (nullptr);
}

void CustomAudioEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));

    auto title = [&] (const char* text, int x, int y, int width)
    {
        g.setColour (textColour);
        g.drawText (text, x, y, width, 24, juce::Justification::centred);
        g.setColour (darkRed);
        g.fillRect (x + 12, y + 26, width - 24, 1);
    };

    title ("OSCILLATORE",         20,  16, 315);
    title ("FILTRO",              335, 16, 525);
    title ("INVILUPPO AMPIEZZA",  20,  214, 420);
    title ("INVILUPPO FILTRO",    440, 214, 420);
}

void CustomAudioEditor::resized()
{
    auto place = [this] (int index, int column, int y)
    {
        auto& control = _controls[(size_t) index];
        const int x = 20 + column * 105;
        control.label.setBounds (x, y, 105, 22);
        control.knob.setBounds (x, y + 22, 105, 128);
    };

    for (int i = 0; i < 6; ++i)
        place (i, i, 50);

    for (int i = 6; i < numKnobs; ++i)
        place (i, i - 6, 250);

    _filter.setBounds (665, 88, 180, 36);
    _slope.setBounds (665, 140, 180, 36);
}
