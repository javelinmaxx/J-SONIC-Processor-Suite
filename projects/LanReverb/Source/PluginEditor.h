#pragma once
#include "../../Shared/PresetStrip.h"
#include "../../Shared/EditorDimming.h"
#include "../../Shared/PluginGpuRenderer.h"
#include "PluginProcessor.h"
#include "SpectrumShelfHandle.h"
#include "SpectrumDisplaySmoothing.h"
#include "../../Shared/StagePluginStyle.h"
#include "../../Shared/EditorTooltips.h"
class LanReverbEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LanReverbEditor (LanReverbProcessor&);
    ~LanReverbEditor() override { stopTimer(); processor.setSpectrumMonitor(false); gpu.detach(); setLookAndFeel(nullptr); }
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    pluginGpu::Renderer gpu;
    void timerCallback() override;
    void updateTimeMode();
    void updateShelves();
    void moveShelf (int, juce::Point<float>);
    static constexpr int designWidth = 740;
    int designHeight = 828;
    bool tapsOpen = true;
    void updateTapLayout();
    juce::DrawableButton tapTitle {"Tap Distribution",juce::DrawableButton::ImageFitted};
    LanReverbProcessor& processor;
    StageLookAndFeel look;
    juce::TooltipWindow tooltipWindow { this };
    suitePresets::Strip comparison { 436, 244 }; // Xuan’s 25:14 split with a 12 px gap.
    editorTooltips::TitleHint titleHint { JucePlugin_VersionString };
    StageBypassButton bypass;
    juce::TextButton automatic { "AUTO" };
    struct StyleSwitch final : juce::Slider
    {
        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent& e) override { mouseDrag(e); }
        void mouseDrag(const juce::MouseEvent& e) override
        {
            if (e.mods.isLeftButtonDown())
                setValue(e.y < 34 ? 1. : e.y < 56 ? .5 : 0.,juce::sendNotificationSync);
        }
    } style;
    struct TimeLabel final : juce::TextButton
    {
        TimeLabel() : TextButton("TIME") {}
        void paintButton(juce::Graphics&,bool,bool) override;
    } sync;
    bool timeSynced = false;
    std::array<juce::Slider,14> sliders;
    std::array<juce::Label,14> labels;
    using State = juce::AudioProcessorValueTreeState;
    std::array<std::unique_ptr<State::SliderAttachment>,14> attachments;
    std::unique_ptr<State::SliderAttachment> styleAttachment;
    std::unique_ptr<State::ButtonAttachment> autoAttachment, bypassAttachment, syncAttachment;
    std::array<SpectrumShelfHandle,4> shelfHandles {
        SpectrumShelfHandle(false),SpectrumShelfHandle(true),
        SpectrumShelfHandle(false,true),SpectrumShelfHandle(true,true)};
    lan::Analysis analysis;
    lan::TapDisplay tapDisplay;
    lan::SpectrumDisplaySmoother spectrumDisplay;
    double lastSpectrumTick=0;
    float reduction = 0, outputPeak = 0;
    editorDimming::Overlay dimmer;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LanReverbEditor)
};
