#pragma once
#include "AnalogToggleHardware.h"
#include <juce_gui_basics/juce_gui_basics.h>

template<class Theme>
class ThreeWaySwitch : public juce::Slider
{
public:
    static constexpr int pivotOffsetY=38;
    ThreeWaySwitch (const juce::String& label, const std::array<juce::String,3>& names)
        : caption (label)
    {
        setSliderStyle (juce::Slider::LinearVertical);
        setRange (0.0,2.0,1.0);
        setTextBoxStyle (juce::Slider::NoTextBox,false,0,0);
        textFromValueFunction = [names] (double v) { return names[size_t(std::clamp(juce::roundToInt(v),0,2))]; };
        valueFromTextFunction = [names] (const juce::String& text)
        {
            for (size_t i=0;i<names.size();++i)
                if (text.equalsIgnoreCase (names[i])) return double(i);
            return 0.0;
        };
    }
    void setTheme (const Theme& next) { theme=next; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (!e.mods.isLeftButtonDown()) return;
        startedDragging();
        if (e.getNumberOfClicks()>1) setValue (0.0,juce::sendNotificationSync);
        else selectAt (e.position.y);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.mods.isLeftButtonDown()) selectAt (e.position.y);
    }
    void mouseUp (const juce::MouseEvent&) override { stoppedDragging(); }
    void paint (juce::Graphics& g) override
    {
        const auto position = std::clamp (juce::roundToInt (getValue()), 0, 2);
        g.setColour (theme.secondary);
        g.setFont (juce::FontOptions (9.0f));
        g.drawText (caption, 0, 0, getWidth(), 16, juce::Justification::centred);
        const auto cx = static_cast<float> (getWidth()) * 0.5f;
        constexpr auto pivotY = static_cast<float> (pivotOffsetY);
        const auto tipY = pivotY + (1.0f - static_cast<float> (position)) * 13.0f;
        const auto flange = analogToggleHardware::draw (g, cx, pivotY, tipY, 15.0f, 11.0f, 4.4f,
                                                        theme.control, theme.secondary,
                                                        theme.switchSurface, true);
        for (int index = 0; index < 3; ++index)
        {
            g.setColour (index == position ? theme.control : theme.secondary.withAlpha (0.55f));
            g.fillEllipse (cx + 22.0f, pivotY + (1.0f - static_cast<float> (index)) * 11.0f - 1.5f,
                           3.0f, 3.0f);
        }
        g.setColour (theme.control);
        g.setFont (juce::FontOptions (9.5f).withStyle ("bold"));
        g.drawText (getTextFromValue (position), 0, 60, getWidth(), 14, juce::Justification::centred);
        if (hasKeyboardFocus (true))
            g.drawEllipse (flange.expanded (3.0f, 4.0f), 1.0f);
    }
private:
    void selectAt (float y)
    {
        setValue (y<32.f ? 2.0 : y<44.f ? 1.0 : 0.0,juce::sendNotificationSync);
    }
    juce::String caption;
    Theme theme {};
};
