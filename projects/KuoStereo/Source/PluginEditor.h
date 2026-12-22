#pragma once
#include "../../Shared/PresetStrip.h"
#include "../../Shared/EditorDimming.h"
#include "../../Shared/PluginGpuRenderer.h"
#include "../../Shared/EditorTooltips.h"
#include "PluginProcessor.h"

class KuoLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float,
                           juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float,
                           const juce::Slider::SliderStyle, juce::Slider&) override;
};

class KuoBypassButton final : public juce::ToggleButton
{
public:
    KuoBypassButton() : ToggleButton ("BYPASS") {}
    void paintButton (juce::Graphics&, bool, bool) override;
};

class KuoStereoEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KuoStereoEditor (KuoStereoProcessor&);
    ~KuoStereoEditor() override { stopTimer(); gpu.detach(); setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    pluginGpu::Renderer gpu;
    static constexpr int designWidth = 548, designHeight = 682;
    void timerCallback() override;
    void paintScope (juce::Graphics&, int, juce::Rectangle<float>);
    using Scope = std::array<juce::Point<float>, KuoStereoProcessor::scopePoints>;
    std::array<Scope,3> scopes {};
    std::array<float,3> scopeGain {};
    float visualDelay = 0;
    double displayTime = 0;
    KuoStereoProcessor& processor;
    KuoLookAndFeel look;
    juce::TooltipWindow tooltipWindow { this };
    suitePresets::Strip comparison { 313, 175 }; // Xuan’s 25:14 split with a 12 px gap.
    editorTooltips::TitleHint titleHint { JucePlugin_VersionString };
    KuoBypassButton bypass;
    std::array<juce::Slider, 8> sliders;
    std::array<juce::Label, 8> labels;
    using State = juce::AudioProcessorValueTreeState;
    std::array<std::unique_ptr<State::SliderAttachment>, 8> attachments;
    std::array<juce::Slider,3> field;
    std::array<std::unique_ptr<State::SliderAttachment>,3> fieldLinks;
    std::array<juce::Slider, 3> bandSliders;
    std::array<std::unique_ptr<State::SliderAttachment>, 3> bandAttachments;
    std::unique_ptr<State::ButtonAttachment> bypassAttachment;
    editorDimming::Overlay dimmer;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KuoStereoEditor)
};
