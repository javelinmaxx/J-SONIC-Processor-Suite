#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

juce::AudioProcessorValueTreeState::ParameterLayout ANGProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout result;
    const auto add = [&] (const char* id, const char* name, float lo, float hi, float step,
                          float initial, const char* unit)
    {
        result.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> { lo, hi, step }, initial,
            juce::AudioParameterFloatAttributes().withLabel (unit)));
    };
    add ("amount", "Correction", 0,100,.1f,100,"%");
    add ("speed", "Retune", 1,300,1,35,"ms");
    add ("separation", "Harmonic selectivity", 0,100,1,55,"%");
    add ("transient", "Transient protection", 0,100,.1f,70,"%");
    add ("phase", "Phase alignment", 0,100,.1f,20,"%");
    add ("preserve", "Preserve formants", 0,100,.1f,100,"%");
    add ("low", "Low boundary", 28,60,1,48,"");
    add ("lowMorph", "Low morph", -6,6,.1f,0,"st");
    add ("high", "High boundary", 60,96,1,72,"");
    add ("highMorph", "High morph", -6,6,.1f,0,"st");
    add ("mix", "Mix", 0,100,.1f,100,"%");
    add ("output", "Output", -18,12,.1f,0,"dB");
    result.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID {"bank",1},
        "Key bank", juce::StringArray {"I","II","III","IV"}, 0));
    for (int i = 0; i < 4; ++i)
    {
        const auto number = juce::String (i+1);
        result.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID {"root"+number,1},
            "Root "+number, roots(), std::array<int,4>{0,7,9,5}[size_t (i)]));
        result.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID {"scale"+number,1},
            "Scale "+number, scales(), std::array<int,4>{0,1,2,1}[size_t (i)]));
    }
    result.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
    return result;
}
ANGProcessor::ANGProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "ANGState", createParameterLayout())
{
    size_t i = 0;
    for (const char* id : {"amount","speed","separation","transient","phase","preserve","low","lowMorph",
                          "high","highMorph","mix","output","bank","root1","scale1","root2","scale2",
                          "root3","scale3","root4","scale4","bypass"})
        controls[i++] = parameters.getRawParameterValue (id);
}

juce::StringArray ANGProcessor::roots()
{
    return {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
}
juce::StringArray ANGProcessor::scales()
{
    return {"Chromatic","Major","Minor","Harm. minor","Major pent.","Minor pent.","Dorian","Mixolydian"};
}
juce::String ANGProcessor::noteName (int midi)
{
    return juce::MidiMessage::getMidiNoteName (midi,true,true,3);
}

juce::AudioProcessorParameter* ANGProcessor::getBypassParameter() const { return parameters.getParameter ("bypass"); }
juce::AudioProcessorEditor* ANGProcessor::createEditor() { return new ANGEditor (*this); }
void ANGProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = parameters.copyState().createXml()) copyXmlToBinary (*xml, data);
}
void ANGProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (parameters.state.getType()))
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ANGProcessor(); }

void ANGProcessor::prepareToPlay (double rate, int)
{
    setLatencySamples (engine.prepare (std::isfinite (rate) && rate >= 8000 && rate <= 384000 ? rate : 48000));
}
bool ANGProcessor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    const auto input = layout.getMainInputChannelSet();
    return input == layout.getMainOutputChannelSet()
        && (input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo());
}
void ANGProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) { process (buffer, false); }
void ANGProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) { process (buffer, true); }
void ANGProcessor::process (juce::AudioBuffer<float>& buffer, bool hostBypass)
{
    const auto read = [this] (size_t i) { return controls[i]->load (std::memory_order_relaxed); };
    const auto key = size_t (13 + 2*std::clamp (juce::roundToInt (read (12)),0,3));
    ang::Settings s;
    s.key = juce::roundToInt (read (key));
    s.scale = juce::roundToInt (read (key+1));
    s.amount = read (0); s.speed = read (1); s.separation = read (2);
    s.transient = read (3); s.phase = read (4); s.preserve = read (5);
    s.low = read (6); s.lowMorph = read (7); s.high = read (8); s.highMorph = read (9);
    s.mix = read (10); s.output = read (11); s.bypass = hostBypass || read (21) > .5f;
    engine.process (buffer,s);
}
