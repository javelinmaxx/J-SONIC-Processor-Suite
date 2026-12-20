#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
juce::String ruleId (int bank, int degree)
{
    return "noteRule"+juce::String (bank+1)+"_"+juce::String (degree);
}

void writeRule (juce::AudioParameterChoice& parameter, ang::Rule rule)
{
    if (parameter.getIndex() == int (rule)) return;
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost (parameter.convertTo0to1 (float (rule)));
    parameter.endChangeGesture();
}
}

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
    add ("low", "Low boundary", 24,96,1,48,"");
    add ("lowMorph", "Low morph", -6,6,.1f,0,"st");
    add ("high", "High boundary", 24,96,1,72,"");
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
    for (int bank = 0; bank < 4; ++bank)
        for (int degree = 0; degree < 12; ++degree)
            result.add (std::make_unique<juce::AudioParameterChoice> (
                juce::ParameterID {ruleId (bank,degree),1},
                "Bank "+juce::String (bank+1)+" root +"+juce::String (degree),
                juce::StringArray {"Scale","On","Off","Tune down","Tune up"},0));
    add ("curve", "Correction onset curve", -100,100,1,0,"%");
    add ("formantShift", "Global formant shift", -12,12,.1f,0,"st");
    add ("lowFade", "Low morph fade range", 1,24,1,4,"st");
    add ("highFade", "High morph fade range", 1,24,1,4,"st");
    add ("inertia", "Inertia", 0,100,1,50,"%");
    add ("pitchShift", "Global pitch shift", -12,12,.01f,0,"st");
    add ("gender", "Bender", -100,100,1,0,"%");
    add ("warp", "Bender Warp", 0,100,1,100,"%");
    add ("bandwidth", "Bender Width", -100,100,1,0,"%");
    add ("glottal", "Bender Source", 0,100,1,60,"%");
    add ("registerFollow", "Bender Register", 0,100,1,75,"%");
    add ("breath", "Bender Breath", -100,100,1,0,"%");
    add ("levelMatch", "Bender Match", 0,100,1,100,"%");
    add ("vibrato","Preserve vibrato",0,100,1,0,"%");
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
                          "root3","scale3","root4","scale4","bypass","curve","formantShift","lowFade","highFade","inertia","pitchShift","gender",
                          "warp","bandwidth","glottal","registerFollow","breath","levelMatch","vibrato"})
        controls[i++] = parameters.getRawParameterValue (id);
    for (int bank = 0; bank < 4; ++bank)
        for (int degree = 0; degree < 12; ++degree)
            noteRules[size_t (bank)][size_t (degree)] = static_cast<juce::AudioParameterChoice*> (
                parameters.getParameter (ruleId (bank,degree)));
}

ang::Scale ANGProcessor::bankScale (int bank) const
{
    const auto index = size_t (std::clamp (bank,0,3));
    ang::Scale map;
    map.key = juce::roundToInt (controls[13+2*index]->load());
    map.scale = juce::roundToInt (controls[14+2*index]->load());
    for (size_t i = 0; i < 12; ++i)
        map.edits[i] = ang::Rule (noteRules[index][i]->getIndex());
    return map;
}

void ANGProcessor::cycleNote (int bank, int note)
{
    if (bank < 0 || bank >= 4) return;
    auto map = bankScale (bank);
    const auto degree = map.degree (note);
    const auto current = map.rule (note);
    const auto next = current == ang::Rule::up ? ang::Rule::on : ang::Rule (int (current)+1);
    map.edits[degree] = ang::Rule::inherit;
    writeRule (*noteRules[size_t (bank)][degree],next == map.rule (note) ? ang::Rule::inherit : next);
}

void ANGProcessor::resetNotes (int bank)
{
    if (bank < 0 || bank >= 4) return;
    for (auto* rule : noteRules[size_t (bank)]) writeRule (*rule,ang::Rule::inherit);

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
    if (auto xml = parameters.copyState().createXml())
    {
        xml->setAttribute ("benderDetailsOpen", benderDetailsOpen.load());
        copyXmlToBinary (*xml, data);
    }
}
void ANGProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (parameters.state.getType()))
        {
            benderDetailsOpen = xml->getBoolAttribute ("benderDetailsOpen", false);
            xml->removeAttribute ("benderDetailsOpen");
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
        }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ANGProcessor(); }

void ANGProcessor::prepareToPlay (double rate, int)
{
    setLatencySamples (engine.prepare (std::isfinite (rate) && rate >= 8000 && rate <= 384000 ? rate : 48000,!isNonRealtime()));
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
    ang::Settings s;
    static_cast<ang::Scale&> (s) = bankScale (juce::roundToInt (read (12)));
    s.amount = read (0); s.speed = read (1); s.separation = read (2);
    s.transient = read (3); s.phase = read (4); s.preserve = read (5);
    s.low = read (6); s.lowMorph = read (7); s.high = read (8); s.highMorph = read (9);
    s.mix = read (10); s.output = read (11); s.bypass = hostBypass || read (21) > .5f;
    s.curve = read (22); s.formantShift = read (23);
    s.lowFade = read (24); s.highFade = read (25);
    s.vibrato = read (35);
    s.inertia = read (26); s.pitchShift = read (27); s.gender = read (28);
    s.warp = read (29);
    s.bandwidth = read (30);
    s.glottal = read (31);
    s.registerFollow = read (32);
    s.breath = read (33);
    s.levelMatch = read (34);
    engine.setOffline (isNonRealtime());
    engine.process (buffer,s);
}
