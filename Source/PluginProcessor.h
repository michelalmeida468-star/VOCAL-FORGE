#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

class VocalForgeProcessor : public juce::AudioProcessor
{
public:
    VocalForgeProcessor();
    ~VocalForgeProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VocalForge"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---------- parameters / presets ----------
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void setParam (const juce::String& id, float plainValue);
    float getParam (const juce::String& id) const;
    void applyPreset (int index);
    static const char* presetName (int index);
    int currentPreset = 4;

    // ---------- meters (read by the editor) ----------
    std::atomic<float> inputDb { -100.f }, outputDb { -100.f }, gainReductionDb { 0.f };

    // ---------- Magic Audio (automatic analysis) ----------
    // 0 idle, 1 analysing, 2 results ready, 3 applied
    std::atomic<int>   magicState { 0 };
    std::atomic<float> magicProgress { 0.f };
    void startMagic();
    void cancelMagic();
    void applyMagicResults();

    // EQ response for the editor curve
    float getEqResponseDb (float freq) const;

    static constexpr int numBands = 6;

private:
    double sr = 44100.0;

    struct Chain
    {
        juce::dsp::IIR::Filter<float> hp, body, weight, presence;
        std::array<juce::dsp::IIR::Filter<float>, numBands> band;
    };
    std::array<Chain, 2> chain;

    juce::dsp::StateVariableTPTFilter<float> deessBand;
    juce::dsp::Limiter<float> limiter;

    float prevIn = 1.f, prevOut = 1.f;
    float gateEnv = 0.f, gateGain = 1.f, deessEnv = 0.f, compGr = 0.f;

    // Magic analysis state (audio thread only, except the atomics)
    juce::dsp::IIR::Filter<float> magicLP, magicHP;
    double magSum = 0, magLo = 0, magHi = 0, magActive = 0, magTotal = 0;
    float magMinDb = 0.f;
    std::atomic<float> resIn { 0.f }, resDe { 0.f }, resBody { 0.f }, resPres { 0.f },
                       resNoise { 0.f }, resLowCut { 0.f };

    void updateFilters (float lowcut, float body, float weightPct, float pres);
    void runMagicAnalysis (const juce::AudioBuffer<float>& buf);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalForgeProcessor)
};
