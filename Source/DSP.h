#pragma once
#include "Common.h"
#include <cmath>

namespace bonk::dsp
{
    // One-pole parameter smoother. Real-time safe, no allocation.
    struct Smoother
    {
        float current = 0.f, target = 0.f, coef = 1.f;

        void prepare (double sampleRate, float ms)
        {
            coef = 1.f - std::exp (-1.f / (ms * 0.001f * (float) sampleRate));
        }
        void reset (float v) { current = target = v; }
        void set (float t)   { target = t; }
        float next()         { current += (target - current) * coef; return current; }
    };

    inline float dbToLin (float db) { return std::exp (db * 0.11512925465f); }

    // Soft = tanh, Hard = superelliptic curve with a much sharper knee.
    inline float saturate (float x, bool hard)
    {
        if (! hard)
            return std::tanh (x);

        const float a = x * x;
        return x / std::sqrt (std::sqrt (1.f + a * a)); // x / (1 + x^4)^(1/4)
    }

    // ceiling > 0. Soft: transparent up to half the ceiling, then tanh knee.
    inline float clip (float x, float ceiling, bool hard)
    {
        if (hard)
            return juce::jlimit (-ceiling, ceiling, x);

        const float knee = 0.5f * ceiling;
        const float a = std::abs (x);
        if (a <= knee)
            return x;

        const float y = knee + (ceiling - knee) * std::tanh ((a - knee) / (ceiling - knee));
        return std::copysign (y, x);
    }

    // Differential-envelope transient shaper (fast vs slow follower), stereo-linked.
    class TransientShaper
    {
    public:
        void prepare (double sr)
        {
            sampleRate = (float) sr;
            gainSmoother.prepare (sr, 1.0f);
            lastDetect = -1.f;
            reset();
            setDetect (8.f);
        }

        void reset()
        {
            fast = slow = 0.f;
            gainSmoother.reset (1.f);
        }

        void setDetect (float ms)
        {
            if (ms == lastDetect) return;
            lastDetect = ms;
            fastA = coefFor (0.3f);
            fastR = coefFor (ms);
            slowA = coefFor (ms * 5.f);
            slowR = coefFor (ms * 20.f);
        }

        // attack/sustain in -1..1, amount in 0..1
        void setParams (float a, float s, float amt) { attack = a; sustain = s; amount = amt; }

        float process (float detectorInput)
        {
            const float cf = detectorInput > fast ? fastA : fastR;
            fast = detectorInput + cf * (fast - detectorInput);
            const float cs = detectorInput > slow ? slowA : slowR;
            slow = detectorInput + cs * (slow - detectorInput);

            constexpr float eps = 1.0e-4f;
            const float db = 8.685889638f * std::log ((fast + eps) / (slow + eps));
            const float n  = juce::jlimit (-1.f, 1.f, db / 9.f);

            const float gainDb = (n > 0.f ? attack * n : sustain * -n) * 12.f * amount;
            gainSmoother.set (dbToLin (gainDb));
            return gainSmoother.next();
        }

    private:
        float coefFor (float ms) const { return std::exp (-1.f / (ms * 0.001f * sampleRate)); }

        float sampleRate = 44100.f;
        float fast = 0.f, slow = 0.f;
        float fastA = 0.f, fastR = 0.f, slowA = 0.f, slowR = 0.f;
        float attack = 0.f, sustain = 0.f, amount = 1.f, lastDetect = -1.f;
        Smoother gainSmoother;
    };
}
