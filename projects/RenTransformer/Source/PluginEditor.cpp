#include "PluginEditor.h"
#include "../../Shared/EditorScaling.h"
#include "../../Shared/EditorTooltips.h"
#include "../../Shared/PerceptualPanelPalette.h"
using namespace stageStyle;
RenTransformerEditor::RenTransformerEditor (RenTransformerProcessor& p) : AudioProcessorEditor (&p)
{
    comparison.attach (p.parameters, [this] { repaint(); });
    addAndMakeVisible (comparison);
    addAndMakeVisible (titleHint);
    setOpaque (true); setLookAndFeel (&look);
    look.setColour (juce::TooltipWindow::backgroundColourId, panel);
    look.setColour (juce::TooltipWindow::textColourId, foreground);
    look.setColour (juce::TooltipWindow::outlineColourId, grid);
    addAndMakeVisible (bypass);
    bypass.setTooltip ("Bypasses processing while preserving the plugin's latency.");
    bypassAttachment = std::make_unique<State::ButtonAttachment> (p.parameters, "bypass", bypass);
    constexpr std::array<const char*, 5> ids { "drive", "evenHarmonics", "response", "mix", "output" };
    constexpr std::array<const char*, 5> names { "CORE DRIVE", "DC BIAS", "RESPONSE", "MIX", "OUTPUT" };
    constexpr std::array<const char*, 5> units { " dB", " %", " %", " %", " dB" };
    constexpr std::array<const char*, 5> hints {
        "Increases saturation in Yinyang's oversampled transformer stage.",
        "Adds transformer asymmetry to increase even harmonics.",
        "Blends from drive-only saturation to the full filter and hysteresis response.",
        "Blends transformer coloration with the latency-aligned clean signal.",
        "Adjusts output gain before the transformer, also changing its input level." };
    for (size_t i = 0; i < sliders.size(); ++i)
    {
        auto& slider = sliders[i];
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 18);
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.setColour (juce::Slider::textBoxTextColourId, foreground);
        slider.setTextValueSuffix (units[i]); slider.setName (names[i]); slider.setTitle (names[i]);
        slider.setDoubleClickReturnValue (true, p.parameters.getParameter (ids[i])->convertFrom0to1 (
            p.parameters.getParameter (ids[i])->getDefaultValue()));
        labels[i].setText (names[i], juce::dontSendNotification);
        labels[i].setJustificationType (juce::Justification::centred);
        labels[i].setFont (juce::FontOptions (10.0f));
        labels[i].setColour (juce::Label::textColourId, secondary);
        addAndMakeVisible (slider); addAndMakeVisible (labels[i]);
        attachments[i] = std::make_unique<State::SliderAttachment> (p.parameters, ids[i], slider);
        editorTooltips::setHint (slider, labels[i], hints[i]);
    }
    material.setName ("Core material");
    material.setTooltip ("Select the core saturation and magnetic memory profile.");
    addAndMakeVisible (material);
    materialAttachment = std::make_unique<State::SliderAttachment> (p.parameters, "material", material);
    editorScaling::enable (*this, designWidth, designHeight);
    gpu.attach (*this);
    dimmer.attach (*this, p.parameters, &bypass);
}
void RenTransformerEditor::resized()
{
    titleHint.layoutHeading (JucePlugin_Name, 16, 310);
    bypass.setBounds (346, 10, 82, 28);
    for (size_t i = 0; i < sliders.size(); ++i)
    {
        const auto cell = int(i)+(i>=2 ? 1 : 0);
        const auto x = 44+132*(cell%3), y=110+136*(cell/3);
        labels[i].setBounds (x,y,92,16);
        sliders[i].setBounds (x,y+16,92,82);
    }
    const auto scale = editorScaling::transform (*this, designWidth, designHeight);
    comparison.setBounds (16, 52, designWidth - 32, suitePresets::Strip::barHeight);
    comparison.setTransform (scale);
    titleHint.setTransform (scale);
    bypass.setTransform (scale);
    material.setBounds (308,110,92,96);
    material.setTransform (scale);
    for (auto& slider : sliders) slider.setTransform (scale);
    for (auto& label : labels) label.setTransform (scale);
}
void RenTransformerEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.saveState();
    g.addTransform (editorScaling::transform (*this, designWidth, designHeight));
    g.setGradientFill (juce::ColourGradient (background.brighter (0.015f), 0, 0,
                                            background.darker (0.06f), 0, designHeight, false));
    g.fillRect (0, 0, designWidth, designHeight);
    titleHint.drawHeading (g, secondary, foreground);
    drawPanel (g, { 16, 82, 412, 128 }, perceptualPanel::ren);
    drawPanel (g, { 16, 222, 412, 128 }, perceptualPanel::ren);
    g.setColour (foreground); g.setFont (juce::FontOptions (13.0f).withStyle ("bold"));
    g.drawText ("MAGNETIC CORE", 28, 89, 380, 20, juce::Justification::centredLeft);
    g.drawText ("RESPONSE / OUTPUT", 28, 229, 380, 16, juce::Justification::centredLeft);
    g.restoreState();
}
