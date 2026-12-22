#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace ren
{
struct Control
{
    const char *id, *name, *unit;
    float minimum, maximum, initial;
    const char* hint;
};
inline constexpr Control drive {"drive","Core Drive","dB",0,18,6,"Sets the drive into the magnetic stage."};
inline constexpr Control bias {"evenHarmonics","DC Bias","%",0,100,0,"Offsets the magnetic operating point for asymmetric saturation."};
inline constexpr Control response {"response","Response","%",0,100,100,"Blends in magnetic memory and frequency response."};
inline constexpr Control mix {"mix","Mix","%",0,100,100,"Blends the processed signal with the aligned dry signal."};
inline constexpr Control output {"output","Output","dB",-24,24,0,"Adjusts the final output level."};
inline void add (juce::AudioProcessorValueTreeState::ParameterLayout& layout, const Control& c)
{
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID {c.id,1}, c.name,
        juce::NormalisableRange<float> {c.minimum,c.maximum,.1f}, c.initial,
        juce::AudioParameterFloatAttributes().withLabel (c.unit)));
}
}
