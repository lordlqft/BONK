#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace bonk;

BonkAudioProcessor::BonkAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BONK_STATE", createLayout())
{
    auto get = [this] (const char* s) { return apvts.getRawParameterValue (s); };
    p = { get (id::inGain), get (id::outGain), get (id::mix),
          get (id::punchAttack), get (id::punchSustain), get (id::punchAmount), get (id::punchDetect),
          get (id::crunchDrive), get (id::crunchAmount), get (id::crunchTone), get (id::crunchMode),
          get (id::clipIntensity), get (id::clipCeiling), get (id::clipMode) };
}

bool BonkAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void BonkAudioProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    sampleRate = sr;
    maxBlock   = juce::jmax (samplesPerBlock, 64);

    shaper.prepare (sr);

    inGainSm.prepare (sr, 5.f);  outGainSm.prepare (sr, 5.f);  mixSm.prepare (sr, 5.f);
    driveSm.prepare (sr * 2, 5.f);  crunchAmtSm.prepare (sr * 2, 5.f);
    clipPreSm.prepare (sr * 2, 5.f); ceilSm.prepare (sr * 2, 5.f);

    inGainSm.reset  (dsp::dbToLin (p.inGain->load()));
    outGainSm.reset (dsp::dbToLin (p.outGain->load()));
    mixSm.reset     (p.mix->load() * 0.01f);
    driveSm.reset   (dsp::dbToLin (p.crunchDrive->load()));
    crunchAmtSm.reset (p.crunchAmount->load() * 0.01f);
    clipPreSm.reset (dsp::dbToLin (p.clipIntensity->load() * 0.18f));
    ceilSm.reset    (dsp::dbToLin (p.clipCeiling->load()));

    oversampling.initProcessing ((size_t) maxBlock);
    oversampling.reset();

    const float latency = oversampling.getLatencyInSamples();
    setLatencySamples (juce::roundToInt (latency));

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlock, 2 };
    dryDelay.prepare (spec);
    dryDelay.setMaximumDelayInSamples (4096);
    dryDelay.setDelay ((float) juce::roundToInt (latency));
    dryDelay.reset();

    dryBuf.assign ((size_t) maxBlock * 2, 0.f);
    toneState[0] = toneState[1] = 0.f;
}

void BonkAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int total = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || total == 0)
        return;

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    // Hosts may exceed the promised block size: process in chunks, never allocate.
    for (int pos = 0; pos < total; pos += maxBlock)
        processChunk (L + pos, R + pos, juce::jmin (maxBlock, total - pos));
}

void BonkAudioProcessor::processChunk (float* L, float* R, int n)
{
    using namespace bonk::dsp;

    // ---- read parameters (atomics) ----
    inGainSm.set  (dbToLin (p.inGain->load()));
    outGainSm.set (dbToLin (p.outGain->load()));
    mixSm.set     (p.mix->load() * 0.01f);

    shaper.setDetect (p.punchDetect->load());
    shaper.setParams (p.punchAttack->load() * 0.01f,
                      p.punchSustain->load() * 0.01f,
                      p.punchAmount->load() * 0.01f);

    driveSm.set     (dbToLin (p.crunchDrive->load()));
    crunchAmtSm.set (p.crunchAmount->load() * 0.01f);
    clipPreSm.set   (dbToLin (p.clipIntensity->load() * 0.18f));            // 0..18 dB push into the clipper
    ceilSm.set      (juce::jmax (0.05f, dbToLin (p.clipCeiling->load())));

    const bool hardCrunch = p.crunchMode->load() > 0.5f;
    const bool hardClip   = p.clipMode->load()   > 0.5f;

    const float tone = p.crunchTone->load() * 0.01f;
    float toneCoef = 1.f;                                                    // fully open = bypass
    if (tone < 0.999f)
    {
        const float fc = 800.f * std::pow (25.f, tone);                      // 800 Hz .. 20 kHz
        toneCoef = 1.f - std::exp (-juce::MathConstants<float>::twoPi * fc / (float) (sampleRate * 2.0));
    }

    float* dry[2] = { dryBuf.data(), dryBuf.data() + maxBlock };

    // ---- stage 1: input gain, dry capture, transient shaping ----
    float inPk = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const float l = L[i], r = R[i];
        inPk = juce::jmax (inPk, std::abs (l), std::abs (r));

        dryDelay.pushSample (0, l);  dry[0][i] = dryDelay.popSample (0);
        dryDelay.pushSample (1, r);  dry[1][i] = dryDelay.popSample (1);

        const float g  = inGainSm.next();
        const float xl = l * g, xr = r * g;
        const float tg = shaper.process (juce::jmax (std::abs (xl), std::abs (xr)));

        L[i] = xl * tg;
        R[i] = xr * tg;
    }

    // ---- stage 2: crunch + clip at 2x oversampling ----
    float* chans[2] = { L, R };
    juce::dsp::AudioBlock<float> block (chans, 2, (size_t) n);
    auto up = oversampling.processSamplesUp (block);

    float* u[2] = { up.getChannelPointer (0), up.getChannelPointer (1) };
    const int un = (int) up.getNumSamples();

    for (int i = 0; i < un; ++i)
    {
        const float drive = driveSm.next();
        const float amt   = crunchAmtSm.next();
        const float pre   = clipPreSm.next();
        const float ceil  = ceilSm.next();
        const float comp  = 1.f / std::sqrt (drive);                         // partial level compensation

        for (int ch = 0; ch < 2; ++ch)
        {
            const float x = u[ch][i];
            const float s = saturate (x * drive, hardCrunch) * comp;
            float y = x + (s - x) * amt;

            toneState[ch] += toneCoef * (y - toneState[ch]);
            y = toneState[ch];

            u[ch][i] = clip (y * pre, ceil, hardClip);
        }
    }

    oversampling.processSamplesDown (block);

    // ---- stage 3: dry/wet, output gain, metering ----
    float outPk = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const float m = mixSm.next();
        const float o = outGainSm.next();

        const float l = (dry[0][i] * (1.f - m) + L[i] * m) * o;
        const float r = (dry[1][i] * (1.f - m) + R[i] * m) * o;

        L[i] = l;  R[i] = r;
        outPk = juce::jmax (outPk, std::abs (l), std::abs (r));
    }

    inPeak.store  (juce::jmax (inPeak.load(),  inPk),  std::memory_order_relaxed);
    outPeak.store (juce::jmax (outPeak.load(), outPk), std::memory_order_relaxed);
}

void BonkAudioProcessor::randomize()
{
    juce::Random rnd;

    auto setRandom = [&] (const char* paramId, float lo = 0.f, float hi = 1.f)
    {
        if (auto* prm = apvts.getParameter (paramId))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (lo + (hi - lo) * rnd.nextFloat());
            prm->endChangeGesture();
        }
    };

    setRandom (id::punchAttack);   setRandom (id::punchSustain);
    setRandom (id::punchAmount, 0.4f, 1.f);  setRandom (id::punchDetect);
    setRandom (id::crunchDrive, 0.f, 0.7f);  setRandom (id::crunchAmount);
    setRandom (id::crunchTone, 0.3f, 1.f);   setRandom (id::crunchMode);
    setRandom (id::clipIntensity, 0.f, 0.8f);
    setRandom (id::clipCeiling, 0.6f, 1.f);  setRandom (id::clipMode);
}

void BonkAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void BonkAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* BonkAudioProcessor::createEditor() { return new BonkEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BonkAudioProcessor(); }
