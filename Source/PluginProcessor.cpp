#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

namespace
{
    constexpr float kBandFreqDefault[6] = { 100.f, 280.f, 700.f, 1800.f, 3600.f, 9000.f };
    constexpr float kBandQDefault[6]    = { 1.0f, 0.9f, 0.8f, 0.8f, 0.8f, 0.7f };

    struct Preset
    {
        const char* name;
        float turbo, body, pres, weight, de, sat, noise, lowcut, outdrive, thr, ratio;
        float eq[6];
    };

    const Preset kPresets[5] = {
        { "VOZ QUENTE",  70.f, 2.0f, 2.5f, 40.f, 15.f, 25.f,  0.f, 70.f, 3.0f, -20.f, 3.0f, { 1.5f, -1.0f,  0.5f, 1.0f, 1.5f, 0.5f } },
        { "VOZ MEDIA",   45.f, 1.5f, 1.8f, 15.f, 12.f, 10.f,  0.f, 50.f, 2.0f, -16.f, 2.2f, { 1.0f, -1.5f,  0.0f, 0.5f, 1.0f, 0.5f } },
        { "VOZ LIMPA",   25.f, 0.5f, 1.2f,  0.f, 15.f,  2.f, 10.f, 80.f, 1.0f, -12.f, 1.6f, { 0.0f, -0.7f,  0.0f, 0.3f, 0.8f, 1.0f } },
        { "VOZ HYPE",    60.f, 1.0f, 3.0f, 10.f, 20.f, 15.f,  5.f, 90.f, 3.0f, -18.f, 3.0f, { 0.0f, -1.0f, -0.5f, 1.5f, 2.5f, 2.0f } },
        { "MASTER FINAL",45.f, 0.8f, 1.4f,  0.f, 12.f,  5.f,  0.f, 25.f, 1.5f, -14.f, 1.6f, { 1.4f, -1.8f, -0.7f, 0.6f, 1.2f, 0.8f } },
    };
}

//==============================================================================
AudioProcessorValueTreeState::ParameterLayout VocalForgeProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto addF = [&] (const String& id, const String& name, float lo, float hi, float def, float step = 0.01f)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                                                            NormalisableRange<float> (lo, hi, step), def));
    };
    auto addLog = [&] (const String& id, const String& name, float lo, float hi, float def)
    {
        NormalisableRange<float> r (lo, hi, 0.01f);
        r.setSkewForCentre (std::sqrt (lo * hi));
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def));
    };

    addF ("turbo",      "Turbo",        0.f, 100.f, 45.f);
    addF ("body",       "Body",         0.f,   6.f, 0.8f);
    addF ("presence",   "Presence",     0.f,   6.f, 1.4f);
    addF ("weight",     "Weight",       0.f, 100.f, 0.f);
    addF ("deesser",    "De-esser",     0.f, 100.f, 12.f);
    addF ("saturation", "Saturation",   0.f, 100.f, 5.f);
    addF ("noise",      "Noise Gate",   0.f, 100.f, 0.f);
    addF ("input",      "Input",      -12.f,  12.f, 0.f);
    addLog ("lowcut",   "Low Cut",     20.f, 300.f, 25.f);
    addF ("outdrive",   "Output Drive", 0.f,  12.f, 1.5f);
    addF ("ceiling",    "Ceiling",     -6.f,   0.f, -1.f);
    addF ("width",      "Stereo Width", 0.f, 200.f, 100.f);

    addF ("thresh",     "Comp Thresh", -40.f,  0.f, -14.f);
    addF ("ratio",      "Comp Ratio",    1.f, 10.f, 1.6f);
    addF ("attack",     "Comp Attack",   1.f,100.f, 30.f);
    addF ("release",    "Comp Release", 20.f,500.f, 130.f);
    addF ("limrel",     "Limiter Release", 10.f, 300.f, 90.f);

    const float defGain[6] = { 1.4f, -1.8f, -0.7f, 0.6f, 1.2f, 0.8f };
    for (int i = 0; i < 6; ++i)
    {
        auto n = String (i + 1);
        addF   ("eqg" + n, "EQ " + n + " Gain", -12.f, 12.f, defGain[i], 0.05f);
        addLog ("eqf" + n, "EQ " + n + " Freq", 40.f, 16000.f, kBandFreqDefault[i]);
        addF   ("eqq" + n, "EQ " + n + " Q",   0.3f, 4.f, kBandQDefault[i]);
    }

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    return { p.begin(), p.end() };
}

//==============================================================================
VocalForgeProcessor::VocalForgeProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool VocalForgeProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto out = l.getMainOutputChannelSet();
    return (out == AudioChannelSet::mono() || out == AudioChannelSet::stereo()) && out == l.getMainInputChannelSet();
}

void VocalForgeProcessor::setParam (const String& id, float v)
{
    if (auto* prm = apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

float VocalForgeProcessor::getParam (const String& id) const
{
    return apvts.getRawParameterValue (id)->load();
}

const char* VocalForgeProcessor::presetName (int i) { return kPresets[jlimit (0, 4, i)].name; }

void VocalForgeProcessor::applyPreset (int i)
{
    i = jlimit (0, 4, i);
    currentPreset = i;
    const auto& s = kPresets[i];
    setParam ("turbo", s.turbo);   setParam ("body", s.body);       setParam ("presence", s.pres);
    setParam ("weight", s.weight); setParam ("deesser", s.de);      setParam ("saturation", s.sat);
    setParam ("noise", s.noise);   setParam ("lowcut", s.lowcut);   setParam ("outdrive", s.outdrive);
    setParam ("thresh", s.thr);    setParam ("ratio", s.ratio);
    for (int b = 0; b < 6; ++b)
    {
        setParam ("eqg" + String (b + 1), s.eq[b]);
        setParam ("eqf" + String (b + 1), kBandFreqDefault[b]);
        setParam ("eqq" + String (b + 1), kBandQDefault[b]);
    }
}

//==============================================================================
void VocalForgeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    dsp::ProcessSpec spec { sampleRate, (uint32) samplesPerBlock, 2 };

    auto def = [&] { return dsp::IIR::Coefficients<float>::makeHighPass (sr, 100.f); };
    for (auto& c : chain)
    {
        c.hp.coefficients = def();       c.hp.reset();
        c.body.coefficients = def();     c.body.reset();
        c.weight.coefficients = def();   c.weight.reset();
        c.presence.coefficients = def(); c.presence.reset();
        for (auto& b : c.band) { b.coefficients = def(); b.reset(); }
    }

    deessBand.prepare (spec);
    deessBand.setType (dsp::StateVariableTPTFilterType::bandpass);
    deessBand.setCutoffFrequency (6500.f);
    deessBand.setResonance (0.9f);
    deessBand.reset();

    limiter.prepare (spec);
    limiter.reset();

    magicLP.coefficients = dsp::IIR::Coefficients<float>::makeLowPass (sr, 250.f);
    magicHP.coefficients = dsp::IIR::Coefficients<float>::makeHighPass (sr, 5000.f);
    magicLP.reset(); magicHP.reset();

    prevIn = prevOut = 1.f;
    gateEnv = 0.f; gateGain = 1.f; deessEnv = 0.f; compGr = 0.f;
}

void VocalForgeProcessor::updateFilters (float lowcut, float body, float weightPct, float pres)
{
    using C = dsp::IIR::Coefficients<float>;
    for (auto& c : chain)
    {
        *c.hp.coefficients       = *C::makeHighPass (sr, lowcut);
        *c.body.coefficients     = *C::makeLowShelf (sr, 120.f, 0.7f, Decibels::decibelsToGain (body));
        *c.weight.coefficients   = *C::makeLowShelf (sr, 70.f, 0.7f, Decibels::decibelsToGain (weightPct * 0.06f));
        *c.presence.coefficients = *C::makePeakFilter (sr, 3800.f, 0.8f, Decibels::decibelsToGain (pres));

        for (int b = 0; b < numBands; ++b)
        {
            auto n = String (b + 1);
            *c.band[(size_t) b].coefficients = *C::makePeakFilter (
                sr, jmin (getParam ("eqf" + n), (float) (sr * 0.45)), getParam ("eqq" + n),
                Decibels::decibelsToGain (getParam ("eqg" + n)));
        }
    }
}

float VocalForgeProcessor::getEqResponseDb (float f) const
{
    using C = dsp::IIR::Coefficients<float>;
    const double s = sr > 0 ? sr : 44100.0;
    double mag = 1.0;
    mag *= C::makeLowShelf (s, 120.f, 0.7f, Decibels::decibelsToGain (getParam ("body")))->getMagnitudeForFrequency (f, s);
    mag *= C::makeLowShelf (s, 70.f, 0.7f, Decibels::decibelsToGain (getParam ("weight") * 0.06f))->getMagnitudeForFrequency (f, s);
    mag *= C::makePeakFilter (s, 3800.f, 0.8f, Decibels::decibelsToGain (getParam ("presence")))->getMagnitudeForFrequency (f, s);
    for (int b = 1; b <= numBands; ++b)
    {
        auto n = String (b);
        mag *= C::makePeakFilter (s, jmin (getParam ("eqf" + n), (float) (s * 0.45)), getParam ("eqq" + n),
                                  Decibels::decibelsToGain (getParam ("eqg" + n)))->getMagnitudeForFrequency (f, s);
    }
    return Decibels::gainToDecibels ((float) mag, -60.f);
}

//==============================================================================
void VocalForgeProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nch = jmin (2, buffer.getNumChannels());
    if (nch == 0 || n == 0) return;

    for (int c = nch; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);

    auto avgRmsDb = [&]
    {
        float r = 0.f;
        for (int c = 0; c < nch; ++c) r += buffer.getRMSLevel (c, 0, n);
        return Decibels::gainToDecibels (r / (float) nch, -100.f);
    };

    const float inDb = avgRmsDb();
    inputDb.store (inDb);

    if (magicState.load() == 1) runMagicAnalysis (buffer);

    if (getParam ("bypass") > 0.5f)
    {
        outputDb.store (inDb);
        gainReductionDb.store (0.f);
        return;
    }

    // ---- read parameters ----
    const float turbo   = getParam ("turbo") * 0.01f;
    const float inGain  = Decibels::decibelsToGain (getParam ("input"));
    const float outGain = Decibels::decibelsToGain (getParam ("outdrive"));
    const float satAmt  = jmin (100.f, getParam ("saturation") + turbo * 20.f);
    const float deAmt   = getParam ("deesser");
    const float gateThr = Decibels::decibelsToGain (jmap (getParam ("noise"), 0.f, 100.f, -90.f, -40.f));
    const bool  gateOn  = getParam ("noise") > 0.5f;

    updateFilters (getParam ("lowcut"), getParam ("body"), getParam ("weight"), getParam ("presence"));

    // ---- 1) input gain + linear filters ----
    for (int c = 0; c < nch; ++c)
        buffer.applyGainRamp (c, 0, n, prevIn, inGain);
    prevIn = inGain;

    for (int c = 0; c < nch; ++c)
    {
        auto* d = buffer.getWritePointer (c);
        auto& ch = chain[(size_t) c];
        for (int i = 0; i < n; ++i)
        {
            float x = ch.hp.processSample (d[i]);
            x = ch.body.processSample (x);
            x = ch.weight.processSample (x);
            x = ch.presence.processSample (x);
            for (auto& b : ch.band) x = b.processSample (x);
            d[i] = x;
        }
    }

    // ---- 2) gate, de-esser, saturation, compressor (linked) ----
    const float thrDb      = getParam ("thresh") - turbo * 12.f;
    const float ratio      = getParam ("ratio") + turbo * 3.f;
    const float makeupDb   = turbo * 5.f + std::abs (thrDb) * (1.f - 1.f / ratio) * 0.4f;
    const float atkCoef    = std::exp (-1.f / (0.001f * getParam ("attack")  * (float) sr));
    const float relCoef    = std::exp (-1.f / (0.001f * getParam ("release") * (float) sr));
    const float envAtk     = std::exp (-1.f / (0.0005f * (float) sr));
    const float envRel     = std::exp (-1.f / (0.05f   * (float) sr));
    const float deThr      = Decibels::decibelsToGain (-18.f - deAmt * 0.2f);
    const float satDrive   = 1.f + satAmt * 0.04f;
    const float satMix     = jmin (1.f, satAmt * 0.01f);
    const float satNorm    = 1.f / std::tanh (satDrive);
    float grMax = 0.f;

    float x[2] = { 0.f, 0.f };
    for (int i = 0; i < n; ++i)
    {
        for (int c = 0; c < nch; ++c) x[c] = buffer.getReadPointer (c)[i];
        float peak = 0.f;
        for (int c = 0; c < nch; ++c) peak = jmax (peak, std::abs (x[c]));

        // gate
        if (gateOn)
        {
            gateEnv = peak > gateEnv ? peak : peak + (gateEnv - peak) * 0.9995f;
            const float target = gateEnv < gateThr ? 0.1f : 1.f;
            gateGain += (target - gateGain) * (target > gateGain ? 0.01f : 0.0008f);
            for (int c = 0; c < nch; ++c) x[c] *= gateGain;
        }

        // de-esser (sibilance band is attenuated when it exceeds the threshold)
        if (deAmt > 0.5f)
        {
            float bands[2] = { 0.f, 0.f };
            float bpk = 0.f;
            for (int c = 0; c < nch; ++c)
            {
                bands[c] = deessBand.processSample (c, x[c]);
                bpk = jmax (bpk, std::abs (bands[c]));
            }
            deessEnv = bpk > deessEnv ? bpk : bpk + (deessEnv - bpk) * envRel;
            float g = 1.f;
            if (deessEnv > deThr) g = std::pow (deThr / deessEnv, 0.75f);
            for (int c = 0; c < nch; ++c) x[c] -= bands[c] * (1.f - g);
        }

        // saturation
        if (satAmt > 0.5f)
            for (int c = 0; c < nch; ++c)
            {
                const float wet = std::tanh (x[c] * satDrive) * satNorm;
                x[c] += (wet - x[c]) * satMix;
            }

        // compressor
        float det = 0.f;
        for (int c = 0; c < nch; ++c) det = jmax (det, std::abs (x[c]));
        const float lvlDb = Decibels::gainToDecibels (det + 1.0e-9f);
        const float over  = jmax (0.f, lvlDb - thrDb);
        const float grTarget = over * (1.f - 1.f / ratio);
        const float coef = grTarget > compGr ? atkCoef : relCoef;
        compGr = grTarget + (compGr - grTarget) * coef;
        grMax = jmax (grMax, compGr);
        const float gain = Decibels::decibelsToGain (makeupDb - compGr);

        auto* l = buffer.getWritePointer (0);
        l[i] = x[0] * gain;
        if (nch > 1) buffer.getWritePointer (1)[i] = x[1] * gain;
        juce::ignoreUnused (envAtk);
    }
    gainReductionDb.store (grMax);

    // ---- 3) output drive + limiter ----
    for (int c = 0; c < nch; ++c)
        buffer.applyGainRamp (c, 0, n, prevOut, outGain);
    prevOut = outGain;

    limiter.setThreshold (getParam ("ceiling"));
    limiter.setRelease (getParam ("limrel"));
    {
        dsp::AudioBlock<float> block (buffer);
        auto sub = block.getSubsetChannelBlock (0, (size_t) nch);
        limiter.process (dsp::ProcessContextReplacing<float> (sub));
    }

    // ---- 4) stereo width (mid/side) ----
    if (nch == 2)
    {
        const float w = getParam ("width") * 0.01f;
        auto* l = buffer.getWritePointer (0);
        auto* r = buffer.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (l[i] + r[i]);
            const float s = 0.5f * (l[i] - r[i]) * w;
            l[i] = m + s;
            r[i] = m - s;
        }
    }

    outputDb.store (avgRmsDb());
}

//==============================================================================
// Magic Audio: listens to ~6 seconds of the voice and derives a starting point
void VocalForgeProcessor::startMagic()
{
    magSum = magLo = magHi = magActive = magTotal = 0.0;
    magMinDb = 0.f;
    magicProgress.store (0.f);
    magicLP.reset(); magicHP.reset();
    magicState.store (1);
}

void VocalForgeProcessor::cancelMagic()
{
    magicState.store (0);
    magicProgress.store (0.f);
}

void VocalForgeProcessor::runMagicAnalysis (const AudioBuffer<float>& buf)
{
    const int n = buf.getNumSamples();
    const int nch = jmin (2, buf.getNumChannels());
    double sum = 0, lo = 0, hi = 0;

    for (int i = 0; i < n; ++i)
    {
        float m = 0.f;
        for (int c = 0; c < nch; ++c) m += buf.getReadPointer (c)[i];
        m /= (float) nch;
        const float l = magicLP.processSample (m);
        const float h = magicHP.processSample (m);
        sum += (double) m * m;
        lo  += (double) l * l;
        hi  += (double) h * h;
    }

    const float blockDb = (float) (10.0 * std::log10 (sum / n + 1.0e-12));
    if (magTotal == 0.0 || blockDb < magMinDb) magMinDb = jmax (blockDb, -100.f);
    magTotal += n;

    if (blockDb > -50.f)   // only count "voice" blocks
    {
        magSum += sum; magLo += lo; magHi += hi; magActive += n;
    }

    magicProgress.store ((float) jmin (1.0, magTotal / (sr * 6.0)));

    if (magTotal >= sr * 6.0)
    {
        if (magActive < sr * 0.5 || magSum <= 0.0)
        {
            magicState.store (0);   // not enough signal
            magicProgress.store (0.f);
            return;
        }
        const float overallDb = (float) (10.0 * std::log10 (magSum / magActive));
        const float lowRatio  = (float) (magLo / magSum);
        const float highRatio = (float) (magHi / magSum);

        resIn.store      (jlimit (-12.f, 12.f, -18.f - overallDb));
        resDe.store      (jlimit (0.f, 70.f, jmap (highRatio, 0.02f, 0.12f, 5.f, 60.f)));
        resBody.store    (jlimit (0.f, 6.f,  jmap (lowRatio, 0.15f, 0.5f, 3.5f, 0.3f)));
        resPres.store    (highRatio < 0.03f ? 3.0f : 1.4f);
        resLowCut.store  (lowRatio > 0.45f ? 90.f : 60.f);
        resNoise.store   (magMinDb < -70.f ? 0.f : jlimit (0.f, 100.f, (magMinDb + 6.f + 90.f) / 50.f * 100.f));
        magicState.store (2);
    }
}

void VocalForgeProcessor::applyMagicResults()
{
    setParam ("input",    resIn.load());
    setParam ("deesser",  resDe.load());
    setParam ("body",     resBody.load());
    setParam ("presence", resPres.load());
    setParam ("lowcut",   resLowCut.load());
    setParam ("noise",    resNoise.load());
    setParam ("turbo",    40.f);
    setParam ("ratio",    2.5f);
    magicState.store (3);
}

//==============================================================================
void VocalForgeProcessor::getStateInformation (MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void VocalForgeProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessorEditor* VocalForgeProcessor::createEditor() { return new VocalForgeEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalForgeProcessor(); }
