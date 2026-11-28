#pragma once
#include "PluginProcessor.h"
#include <vector>

// Cartoon knob look: thick ink outline, orange body, yellow value arc.
class BonkLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BonkLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;

    static inline const juce::Colour ink    { 0xff0f0d0c };
    static inline const juce::Colour orange { 0xffff8a1f };
    static inline const juce::Colour yellow { 0xffffd23f };
    static inline const juce::Colour red    { 0xffe8392b };
    static inline const juce::Colour cream  { 0xfffff1d6 };
};

class BonkKnob : public juce::Component
{
public:
    BonkKnob (juce::AudioProcessorValueTreeState& apvts, const char* paramId, const juce::String& name);
    void resized() override;

private:
    juce::Slider slider;
    juce::Label  label;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

class BonkEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BonkEditor (BonkAudioProcessor&);
    ~BonkEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    BonkAudioProcessor& proc;
    BonkLookAndFeel lnf;

    juce::OwnedArray<BonkKnob> knobs;
    juce::ComboBox crunchMode, clipMode;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> crunchModeAtt, clipModeAtt;
    juce::TextButton randomBtn { "RANDOM!" };

    std::vector<std::vector<juce::Component*>> rows;
    static constexpr const char* sectionNames[4] = { "PUNCH", "CRUNCH", "CLIP", "MIX" };
    juce::Rectangle<int> sectionHeaders[4], titleArea, meterArea;

    float outLevel = 0.f;
    int overloadHold = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BonkEditor)
};
