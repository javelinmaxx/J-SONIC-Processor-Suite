#pragma once
#include "PluginProcessor.h"
#include "../../Shared/PresetStrip.h"
#include "../../Shared/EditorDimming.h"
#include "../../Shared/EditorTooltips.h"
#include "../../Shared/PluginGpuRenderer.h"
#include "../../Shared/StagePluginStyle.h"

class ANGEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ANGEditor (ANGProcessor&);
    ~ANGEditor() override { stopTimer(); endEdgeDrag(); gpu.detach(); setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
private:
    void timerCallback() override;
    void updateBank();
    void drawKeyboard (juce::Graphics&);
    static constexpr int keyboardHeight = 138;
    static constexpr int width = 672, expandedHeight = 666 + keyboardHeight;
    int height = expandedHeight;
    bool detailsOpen = false;
    void syncDetailLayout();
    juce::DrawableButton detailTitle {"Bender Detail", juce::DrawableButton::ImageFitted};
    void updateDetails();
    ANGProcessor& owner;
    struct Look final : StageLookAndFeel
    {
        juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::FontOptions (12.f); }
        void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
        {
            label.setBounds (3, 0, box.getWidth()-23, box.getHeight());
            label.setFont (getComboBoxFont (box));
        }
    } look;
    pluginGpu::Renderer gpu;
    juce::TooltipWindow tips {this};
    suitePresets::Strip strip {392,232};
    editorTooltips::TitleHint title {JucePlugin_VersionString};
    StageBypassButton bypass;
    std::array<juce::Slider,23> knobs;
    std::array<juce::ComboBox,8> choices;
    std::array<juce::TextButton,4> banks;
    using State = juce::AudioProcessorValueTreeState;
    std::array<std::unique_ptr<State::SliderAttachment>,23> knobLinks;
    std::array<std::unique_ptr<State::ComboBoxAttachment>,8> choiceLinks;
    std::unique_ptr<State::ButtonAttachment> bypassLink;
    editorDimming::Overlay dimmer;
    juce::Point<float> localPoint (juce::Point<float>) const;
    void beginEdgeDrag (bool low);
    void endEdgeDrag();
    juce::RangedAudioParameter* draggedEdge = nullptr;
    unsigned lastFrame = 0;
    int staleTicks = 0;
    std::array<float,16> trail {};
    int fadeDirection = 0;
    int pendingKey = -1;
    int keyAt (juce::Point<float>) const;
    juce::TextButton reset {"RESET"};
    ang::Scale map;
    int lowFade = 4, highFade = 4;
    int lowEdge = 48, highEdge = 72;
    int selected = -1, targetNote = -1;
};
