#pragma once
#include "Common.h"

namespace bonk::id
{
    inline constexpr const char* inGain        = "inGain";
    inline constexpr const char* outGain       = "outGain";
    inline constexpr const char* mix           = "mix";

    inline constexpr const char* punchAttack   = "punchAttack";
    inline constexpr const char* punchSustain  = "punchSustain";
    inline constexpr const char* punchAmount   = "punchAmount";
    inline constexpr const char* punchDetect   = "punchDetect";

    inline constexpr const char* crunchDrive   = "crunchDrive";
    inline constexpr const char* crunchAmount  = "crunchAmount";
    inline constexpr const char* crunchTone    = "crunchTone";
    inline constexpr const char* crunchMode    = "crunchMode";

    inline constexpr const char* clipIntensity = "clipIntensity";
    inline constexpr const char* clipCeiling   = "clipCeiling";
    inline constexpr const char* clipMode      = "clipMode";

    inline constexpr const char* overloadThr   = "overloadThr";
}

namespace bonk
{
    inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        using APF  = juce::AudioParameterFloat;
        using APC  = juce::AudioParameterChoice;
        using Attr = juce::AudioParameterFloatAttributes;
        using Range = juce::NormalisableRange<float>;

        auto pid = [] (const char* s) { return juce::ParameterID { s, 1 }; };

        juce::AudioProcessorValueTreeState::ParameterLayout l;

        // MIX section
        l.add (std::make_unique<APF> (pid (id::inGain),  "Input",  Range (-24.f, 24.f, 0.1f), 0.f, Attr().withLabel ("dB")));
        l.add (std::make_unique<APF> (pid (id::outGain), "Output", Range (-24.f, 24.f, 0.1f), 0.f, Attr().withLabel ("dB")));
        l.add (std::make_unique<APF> (pid (id::mix),     "Dry/Wet", Range (0.f, 100.f, 0.1f), 100.f, Attr().withLabel ("%")));
        l.add (std::make_unique<APF> (pid (id::overloadThr), "Overload", Range (-24.f, 0.f, 0.1f), -1.f, Attr().withLabel ("dB")));

        // PUNCH
        l.add (std::make_unique<APF> (pid (id::punchAttack),  "Attack",  Range (-100.f, 100.f, 1.f), 40.f, Attr().withLabel ("%")));
        l.add (std::make_unique<APF> (pid (id::punchSustain), "Sustain", Range (-100.f, 100.f, 1.f), 0.f,  Attr().withLabel ("%")));
        l.add (std::make_unique<APF> (pid (id::punchAmount),  "Punch",   Range (0.f, 100.f, 1.f), 100.f,   Attr().withLabel ("%")));
        l.add (std::make_unique<APF> (pid (id::punchDetect),  "Detect",  Range (1.f, 30.f, 0.1f, 0.5f), 8.f, Attr().withLabel ("ms")));

        // CRUNCH
        l.add (std::make_unique<APF> (pid (id::crunchDrive),  "Drive",  Range (0.f, 36.f, 0.1f), 6.f,  Attr().withLabel ("dB")));
        l.add (std::make_unique<APF> (pid (id::crunchAmount), "Crunch", Range (0.f, 100.f, 1.f), 0.f,  Attr().withLabel ("%")));
        l.add (std::make_unique<APF> (pid (id::crunchTone),   "Tone",   Range (0.f, 100.f, 1.f), 100.f, Attr().withLabel ("%")));
        l.add (std::make_unique<APC> (pid (id::crunchMode),   "Crunch Type", juce::StringArray { "Soft", "Hard" }, 0));

        // CLIP
        l.add (std::make_unique<APF> (pid (id::clipIntensity), "Clip",    Range (0.f, 100.f, 1.f), 0.f, Attr().withLabel ("%")));
        l.add (std::make_unique<APF> (pid (id::clipCeiling),   "Ceiling", Range (-24.f, 0.f, 0.1f), 0.f, Attr().withLabel ("dB")));
        l.add (std::make_unique<APC> (pid (id::clipMode),      "Clip Type", juce::StringArray { "Soft", "Hard" }, 0));

        return l;
    }
}
