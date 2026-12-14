#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace qin
{
struct Scale
{
    const char* name;
    int division;
    std::array<float,11> offsets;
};

// Deviations in cents above each chromatic degree, rounded to Qin's 0.1 cent resolution.
inline constexpr std::array<Scale,8> scales {{
    {"12 equal",0,{}},
    {"Just intonation (5-limit)",0,{11.7f,3.9f,15.6f,-13.7f,-2.f,-9.8f,2.f,13.7f,-15.6f,17.6f,-11.7f}},
    {"Pythagorean",0,{13.7f,3.9f,-5.9f,7.8f,-2.f,11.7f,2.f,15.6f,5.9f,-3.9f,9.8f}},
    {"Quarter-comma meantone",0,{-24.f,-6.8f,10.3f,-13.7f,3.4f,-20.5f,-3.4f,-27.4f,-10.3f,6.8f,-17.1f}},
    {"Werckmeister III",0,{-9.8f,-7.8f,-5.9f,-9.8f,-2.f,-11.7f,-3.9f,-7.8f,-11.7f,-3.9f,-7.8f}},
    {"19 EDO",1,{}}, {"24 EDO (quarter tones)",2,{}}, {"31 EDO",3,{}}
}};

class ScaleBrowser final : public juce::Component
{
public:
    explicit ScaleBrowser(juce::AudioProcessorValueTreeState& parameters) : state(parameters)
    {
        for(size_t i=0;i<buttons.size();++i)
        {
            auto& button=buttons[i];
            button.setButtonText(scales[i].name);
            button.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff283847));
            button.setColour(juce::TextButton::textColourOffId,juce::Colour(0xffdcf1ff));
            button.onClick=[this,i] { load(i); };
            addAndMakeVisible(button);
        }
        close.onClick=[this] { setVisible(false); };
        addAndMakeVisible(close);
    }

    void load(size_t index)
    {
        const auto& scale=scales.at(index);
        const auto set=[this](const juce::String& id,float value)
        {
            auto* param=state.getParameter(id);
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(value));
            param->endChangeGesture();
        };
        if(scale.division==0)
            for(int i=1;i<12;++i) set("tune"+juce::String(i),scale.offsets[size_t(i-1)]);
        set("tuneDivision",float(scale.division));
        setVisible(false);
        if(onLoad) onLoad();
    }

    void resized() override
    {
        close.setBounds(360,18,88,26);
        for(int i=0;i<int(buttons.size());++i)
            buttons[size_t(i)].setBounds(22+(i%2)*218,85+(i/2)*57,210,46);
    }
    void paint(juce::Graphics& g) override
    {
        g.setColour(juce::Colour(0xff151c27));
        g.fillRoundedRectangle(getLocalBounds().toFloat(),8);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(20.f));
        g.drawText("Tuning library",22,16,300,32,juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(14.f));
        g.setColour(juce::Colour(0xffabdfff));
        g.drawText("Select a scale to load it. Root and A4 stay as set.",22,46,424,24,juce::Justification::centredLeft);
        g.drawFittedText("EDO means equal divisions of the octave. In 19, 24 and 31 EDO each MIDI key advances one step from the root in the middle C octave.",
                         24,315,424,70,juce::Justification::centredLeft,3);
    }
    std::function<void()> onLoad;
private:
    juce::AudioProcessorValueTreeState& state;
    std::array<juce::TextButton,scales.size()> buttons;
    juce::TextButton close {"Cancel"};
};
}
