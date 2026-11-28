#include "PluginEditor.h"

using namespace bonk;

//==============================================================================
BonkLookAndFeel::BonkLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId,    cream);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId,            cream);
    setColour (juce::ComboBox::backgroundColourId,   ink);
    setColour (juce::ComboBox::textColourId,         yellow);
    setColour (juce::ComboBox::outlineColourId,      orange);
    setColour (juce::ComboBox::arrowColourId,        orange);
    setColour (juce::TextButton::buttonColourId,     red);
    setColour (juce::TextButton::textColourOffId,    cream);
    setColour (juce::PopupMenu::backgroundColourId,  ink);
    setColour (juce::PopupMenu::textColourId,        cream);
}

juce::Font BonkLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (16.f, juce::Font::bold));
}

void BonkLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float startAngle, float endAngle, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto  c = b.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    // hard comic drop shadow
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - r + 4.f, c.y - r + 5.f, r * 2.f, r * 2.f);

    // ink outline + body
    g.setColour (ink);
    g.fillEllipse (c.x - r, c.y - r, r * 2.f, r * 2.f);
    g.setColour (orange);
    g.fillEllipse (c.x - r + 5.f, c.y - r + 5.f, r * 2.f - 10.f, r * 2.f - 10.f);

    // value arc
    juce::Path arc;
    arc.addCentredArc (c.x, c.y, r * 0.78f, r * 0.78f, 0.f, startAngle, angle, true);
    g.setColour (yellow);
    g.strokePath (arc, juce::PathStrokeType (juce::jmax (3.f, r * 0.12f),
                                             juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // pointer
    const juce::Point<float> tip { c.x + std::sin (angle) * r * 0.62f, c.y - std::cos (angle) * r * 0.62f };
    g.setColour (ink);
    g.drawLine (c.x, c.y, tip.x, tip.y, juce::jmax (3.f, r * 0.14f));
    g.fillEllipse (c.x - 4.f, c.y - 4.f, 8.f, 8.f);
}

//==============================================================================
BonkKnob::BonkKnob (juce::AudioProcessorValueTreeState& apvts, const char* paramId, const juce::String& name)
    : attachment (apvts, paramId, slider)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                juce::MathConstants<float>::pi * 2.8f, true);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);

    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (juce::FontOptions (15.f, juce::Font::bold)));

    addAndMakeVisible (slider);
    addAndMakeVisible (label);
}

void BonkKnob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (18));
    slider.setBounds (r);
}

//==============================================================================
BonkEditor::BonkEditor (BonkAudioProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    auto addKnob = [this, &p] (std::vector<juce::Component*>& row, const char* paramId, const char* name)
    {
        auto* k = knobs.add (new BonkKnob (p.apvts, paramId, name));
        addAndMakeVisible (k);
        row.push_back (k);
    };

    crunchMode.addItemList ({ "Soft", "Hard" }, 1);
    clipMode.addItemList   ({ "Soft", "Hard" }, 1);
    crunchModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, id::crunchMode, crunchMode);
    clipModeAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, id::clipMode,   clipMode);
    addAndMakeVisible (crunchMode);
    addAndMakeVisible (clipMode);

    rows.resize (4);
    addKnob (rows[0], id::punchAttack,  "ATTACK");
    addKnob (rows[0], id::punchSustain, "SUSTAIN");
    addKnob (rows[0], id::punchAmount,  "PUNCH");
    addKnob (rows[0], id::punchDetect,  "DETECT");

    addKnob (rows[1], id::crunchDrive,  "DRIVE");
    addKnob (rows[1], id::crunchAmount, "CRUNCH");
    addKnob (rows[1], id::crunchTone,   "TONE");
    rows[1].push_back (&crunchMode);

    addKnob (rows[2], id::clipIntensity, "CLIP");
    addKnob (rows[2], id::clipCeiling,   "CEILING");
    rows[2].push_back (&clipMode);

    addKnob (rows[3], id::inGain,      "INPUT");
    addKnob (rows[3], id::outGain,     "OUTPUT");
    addKnob (rows[3], id::mix,         "DRY/WET");
    addKnob (rows[3], id::overloadThr, "OVERLOAD");

    randomBtn.onClick = [this] { proc.randomize(); };
    addAndMakeVisible (randomBtn);

    setResizable (true, true);
    setResizeLimits (570, 450, 1520, 1200);
    getConstrainer()->setFixedAspectRatio (760.0 / 600.0);
    setSize (760, 600);

    startTimerHz (30);
}

BonkEditor::~BonkEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void BonkEditor::timerCallback()
{
    proc.inPeak.exchange (0.f);
    const float out = proc.outPeak.exchange (0.f);
    outLevel = juce::jmax (out, outLevel * 0.85f);

    const float thr = juce::Decibels::decibelsToGain (proc.apvts.getRawParameterValue (id::overloadThr)->load());
    if (out > thr)                overloadHold = 15;
    else if (overloadHold > 0)    --overloadHold;

    repaint (titleArea.getUnion (meterArea));
}

void BonkEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b2724), 0.f, 0.f,
                                             juce::Colour (0xff131110), 0.f, (float) getHeight(), false));
    g.fillAll();

    // title with comic outline
    const auto titleFont = juce::Font (juce::FontOptions (titleArea.getHeight() * 0.95f, juce::Font::bold | juce::Font::italic));
    g.setFont (titleFont);
    g.setColour (BonkLookAndFeel::ink);
    for (int dx = -3; dx <= 3; dx += 3)
        for (int dy = -3; dy <= 4; dy += 3)
            g.drawText ("BONK!", titleArea.translated (dx + 3, dy + 3), juce::Justification::centredLeft);
    g.setColour (overloadHold > 0 ? BonkLookAndFeel::red : BonkLookAndFeel::orange);
    g.drawText ("BONK!", titleArea, juce::Justification::centredLeft);

    // output meter
    auto m = meterArea.toFloat();
    g.setColour (BonkLookAndFeel::ink);
    g.fillRoundedRectangle (m, 6.f);
    const float db   = juce::Decibels::gainToDecibels (outLevel, -48.f);
    const float fill = juce::jlimit (0.f, 1.f, (db + 48.f) / 48.f);
    g.setColour (fill > 0.92f ? BonkLookAndFeel::red : BonkLookAndFeel::yellow);
    g.fillRoundedRectangle (m.reduced (3.f).withWidth (juce::jmax (0.f, (m.getWidth() - 6.f) * fill)), 4.f);
    g.setColour (overloadHold > 0 ? BonkLookAndFeel::red : BonkLookAndFeel::cream.withAlpha (0.5f));
    g.setFont (juce::Font (juce::FontOptions (13.f, juce::Font::bold)));
    g.drawText (overloadHold > 0 ? "OVERLOAD!" : "OUT", m.toNearestInt(), juce::Justification::centred);

    // section headers
    for (int i = 0; i < 4; ++i)
    {
        auto h = sectionHeaders[i].toFloat();
        g.setColour (BonkLookAndFeel::ink);
        g.fillRoundedRectangle (h, 5.f);
        g.setColour (BonkLookAndFeel::yellow);
        g.setFont (juce::Font (juce::FontOptions (h.getHeight() * 0.8f, juce::Font::bold)));
        g.drawText (sectionNames[i], h.toNearestInt().reduced (8, 0), juce::Justification::centredLeft);
    }
}

void BonkEditor::resized()
{
    auto r = getLocalBounds().reduced (14);

    auto header = r.removeFromTop (proportionOfHeight (0.14f));
    titleArea = header.removeFromLeft (proportionOfWidth (0.34f));
    randomBtn.setBounds (header.removeFromRight (proportionOfWidth (0.16f)).reduced (0, header.getHeight() / 5));
    meterArea = header.reduced (12, header.getHeight() / 3);

    const int rowH = r.getHeight() / 4;
    for (int i = 0; i < 4; ++i)
    {
        auto row = r.removeFromTop (rowH);
        sectionHeaders[i] = row.removeFromTop (juce::jmax (18, rowH / 7));
        const int cellW = row.getWidth() / 4;

        for (auto* comp : rows[(size_t) i])
        {
            auto cell = row.removeFromLeft (cellW).reduced (4);
            if (dynamic_cast<juce::ComboBox*> (comp) != nullptr)
                cell = cell.withSizeKeepingCentre (cell.getWidth(), 30);
            comp->setBounds (cell);
        }
    }
}
