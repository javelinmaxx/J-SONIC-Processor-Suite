#pragma once
#include "ReleaseCheck.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace editorTooltips
{
// Transparent hit target over the painted heading; version comes from the
// same CMake metadata used by the host, VST3 bundle and Audio Unit.
class TitleHint final : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit TitleHint (const juce::String& version) : installed (version)
    {
        setName ("Plugin title");
        setTooltip ("Developer: J-Sonic Team\nYear: 2026\nVersion: " + version);
        setTitle ("Plugin information");
        setDescription (getTooltip());
        addChildComponent (update);
        update.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff8ff4da));
        update.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff10241f));
        update.onClick = [this]
        {
            const auto link = "https://github.com/javelinmaxx/Multi-Compressor/releases/tag/" + tag;
            juce::SystemClipboard::copyTextToClipboard (link);
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                "J-Sonic " + tag, "Release link copied to the clipboard.\n\n" + link, "OK", this);
        };
        if (juce::SystemStats::getEnvironmentVariable ("J_SONIC_DISABLE_UPDATES", "") != "1")
            startTimer (1500);
    }

    void resized() override
    {
        update.setBounds (getWidth() - 53, (getHeight() - 21) / 2, 52, 21);
    }

private:
    void timerCallback() override
    {
        if (! isShowing()) return;
        const auto latest = releases->poll();
        if (latest == tag) return;
        tag = latest;
        update.setTooltip ("Copy the release link for J-Sonic " + tag + ".");
        update.setVisible (suiteRelease::newer (tag, installed));
        startTimer (60000);
    }

    juce::SharedResourcePointer<suiteRelease::Check> releases;
    juce::String installed, tag;
    juce::TextButton update { "NEW" };
};

inline void setHint (juce::Slider& slider, const juce::String& hint)
{
    slider.setTooltip (hint);
    // Slider text boxes are child Labels and receive their tooltip when they
    // are created, before the editor assigns the control-specific hint.
    for (auto* child : slider.getChildren())
        if (auto* readout = dynamic_cast<juce::Label*> (child))
            readout->setTooltip (hint);
}

inline void setHint (juce::Slider& slider, juce::Label& caption,
                     const juce::String& hint)
{
    setHint (slider, hint);
    caption.setTooltip (hint);
}
}
