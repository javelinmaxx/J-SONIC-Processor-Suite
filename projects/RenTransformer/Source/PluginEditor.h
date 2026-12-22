#pragma once
#include "../../Shared/ThreeWaySwitch.h"
#include "../../Shared/PresetStrip.h"
#include "../../Shared/EditorDimming.h"
#include "../../Shared/PluginGpuRenderer.h"
#include "../../Shared/EditorTooltips.h"
#include "PluginProcessor.h"
#include "../../Shared/StagePluginStyle.h"
class RenTransformerEditor final : public juce::AudioProcessorEditor
{
public:
    explicit RenTransformerEditor (RenTransformerProcessor&);
    ~RenTransformerEditor() override { gpu.detach(); setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    pluginGpu::Renderer gpu;
    static constexpr int designWidth = 444, designHeight = 366;
    StageLookAndFeel look;
    juce::TooltipWindow tooltipWindow { this };
    suitePresets::Strip comparison;
    editorTooltips::TitleHint titleHint { JucePlugin_VersionString };
    StageBypassButton bypass;
    struct CoreTheme
    {
        juce::Colour control=stageStyle::amber, secondary=stageStyle::foreground, switchSurface=stageStyle::inset;
    };
    ThreeWaySwitch<CoreTheme> material {"MATERIAL",{"Steel","Nickel","Ferrite"}};
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> materialAttachment;
    std::array<juce::Slider, 5> sliders;
    std::array<juce::Label, 5> labels;
    using State = juce::AudioProcessorValueTreeState;
    std::array<std::unique_ptr<State::SliderAttachment>, 5> attachments;
    std::unique_ptr<State::ButtonAttachment> bypassAttachment;
    editorDimming::Overlay dimmer;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RenTransformerEditor)
};
