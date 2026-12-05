#pragma once
#include "PluginProcessor.h"
#include <map>

//==============================================================================
// Look & feel: brushed-metal knobs with a red pointer, red linear sliders
class ForgeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ForgeLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
};

//==============================================================================
// Analog-style VU meter with needle ballistics
class VuMeter : public juce::Component
{
public:
    explicit VuMeter (juce::String t) : title (std::move (t)) {}
    void setLevelDb (float dbfs);   // dBFS RMS, 0 VU = -18 dBFS
    void paint (juce::Graphics&) override;
private:
    juce::String title;
    float needle = -20.f;
};

//==============================================================================
class VocalForgeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VocalForgeEditor (VocalForgeProcessor&);
    ~VocalForgeEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    enum Page { Main = 0, Advanced, Magic };

    struct Ctl
    {
        juce::Slider s;
        juce::Label l;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a;  // destroyed first
        int page = Main;
        bool linear = false;
    };

    VocalForgeProcessor& proc;
    ForgeLookAndFeel lnf;
    Page page = Main;

    std::map<juce::String, std::unique_ptr<Ctl>> ctls;
    VuMeter vuIn { "INPUT VU" }, vuOut { "OUTPUT VU" };

    juce::OwnedArray<juce::TextButton> tabs;           // 5 presets + Advanced + Magic
    juce::ToggleButton bypassBtn { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt;
    juce::TextButton saveBtn { "SAVE PRESET" }, loadBtn { "LOAD PRESET" }, magicBtn { "ANALISAR MINHA VOZ" };
    std::unique_ptr<juce::FileChooser> chooser;

    std::vector<float> history;
    float tubeGlow = 0.f;

    void addCtl (const juce::String& id, const juce::String& text, int page,
                 bool linear, const juce::String& suffix, int decimals);
    void place (const juce::String& id, juce::Rectangle<int> r);
    void updateVisibility();
    void timerCallback() override;
    void drawEqCurve (juce::Graphics&, juce::Rectangle<float>);
    void drawMagic (juce::Graphics&);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalForgeEditor)
};
