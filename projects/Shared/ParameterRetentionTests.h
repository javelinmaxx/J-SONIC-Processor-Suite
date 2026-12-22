#pragma once
#include "PresetStrip.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <cmath>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <vector>

// A DAW may close/recreate the editor and serialize a processor when moving
// an insert. Keep the whole host parameter set through both operations.
template <typename Processor> void verifyParameterRetention()
{
    Processor source;
    const auto& parameters=source.getParameters();
    for(size_t index=0;index<size_t(parameters.size());++index)
        if(auto* ranged=dynamic_cast<juce::RangedAudioParameter*>(parameters[index]))
        {
            constexpr float positions[] {.23f,.59f,.87f,.04f,.96f};
            for(size_t offset=0;offset<std::size(positions);++offset)
            {
                const auto position=positions[(index+offset)%std::size(positions)];
                const auto snapped=ranged->convertTo0to1(ranged->convertFrom0to1(position));
                if(std::abs(snapped-ranged->getDefaultValue())>1.e-4f)
                { ranged->setValueNotifyingHost(snapped); break; }
            }
        }
    std::vector<float> expected;
    expected.reserve(size_t(parameters.size()));
    for(auto* parameter:parameters) expected.push_back(parameter->getValue());
    const auto check=[](const Processor& processor,const std::vector<float>& values)
    {
        const auto& current=processor.getParameters();
        if(size_t(current.size())!=values.size()) throw std::runtime_error("Host parameter count changed during restore");
        for(size_t index=0;index<values.size();++index)
            if(!std::isfinite(current[index]->getValue())
               || std::abs(current[index]->getValue()-values[index])>1.e-5f)
                throw std::runtime_error("Host parameter lost after editor recreation or state restore: "
                                         +current[index]->getName(64).toStdString());
    };
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(source.createEditor());
        if(editor==nullptr) throw std::runtime_error("Plugin editor could not be recreated");
    }
    check(source,expected);
    // Hosts can reprepare an existing insert when it moves within a signal
    // chain or to a track with a different processing block size.
    source.prepareToPlay(48000,256);
    check(source,expected);
    const auto originalLayout=source.getBusesLayout();
    auto monoLayout=originalLayout;
    if(monoLayout.inputBuses.size()>0 && monoLayout.outputBuses.size()>0)
    {
        monoLayout.inputBuses.set(0,juce::AudioChannelSet::mono());
        monoLayout.outputBuses.set(0,juce::AudioChannelSet::mono());
        if(source.isBusesLayoutSupported(monoLayout) && source.setBusesLayout(monoLayout))
        {
            source.prepareToPlay(48000,128);
            check(source,expected);
            if(!source.setBusesLayout(originalLayout))
                throw std::runtime_error("Plugin could not restore its original track layout");
            source.prepareToPlay(48000,256);
            check(source,expected);
        }
    }
    juce::MemoryBlock state;
    source.getStateInformation(state);
    if(state.isEmpty()) throw std::runtime_error("Plugin did not save host parameters");
    Processor moved;
    moved.setStateInformation(state.getData(),int(state.getSize()));
    // Compare copies against the canonical restored tree: some processors
    // include migration metadata in the serialized state, not the live tree.
    const auto completeState=moved.parameters.copyState();
    const auto checkCompleteState=[&completeState](Processor& processor)
    {
        const auto current=processor.parameters.copyState();
        const auto sameProperties=[](const juce::ValueTree& saved,const juce::ValueTree& loaded)
        {
            if(saved.getType()!=loaded.getType() || saved.getNumProperties()!=loaded.getNumProperties()) return false;
            for(int index=0;index<saved.getNumProperties();++index)
            {
                const auto name=saved.getPropertyName(index);
                if(!loaded.hasProperty(name)) return false;
                if(name==juce::Identifier("value"))
                {
                    const auto a=saved.getProperty(name).toString().getDoubleValue();
                    const auto b=loaded.getProperty(name).toString().getDoubleValue();
                    if(std::abs(a-b)>std::max(1.e-6,1.e-6*std::abs(a))) return false;
                }
                else if(saved.getProperty(name).toString()!=loaded.getProperty(name).toString()) return false;
            }
            return true;
        };
        if(!sameProperties(completeState,current) || completeState.getNumChildren()!=current.getNumChildren())
            throw std::runtime_error("Plugin changed saved state metadata or parameter count after copy or move: "
                +juce::String(completeState.getNumProperties()).toStdString()+"/"
                +juce::String(current.getNumProperties()).toStdString()+" properties, "
                +juce::String(completeState.getNumChildren()).toStdString()+"/"
                +juce::String(current.getNumChildren()).toStdString()+" children");
        for(const auto child:completeState)
        {
            const auto id=child.getProperty("id").toString();
            if(!sameProperties(child,current.getChildWithProperty("id",id)))
                throw std::runtime_error("Plugin changed saved state for parameter "+id.toStdString()
                    +" from "+child.getProperty("value").toString().toStdString()
                    +" to "+current.getChildWithProperty("id",id).getProperty("value").toString().toStdString());
        }
    };
    moved.prepareToPlay(48000,128);
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(moved.createEditor());
        if(editor==nullptr) throw std::runtime_error("Restored plugin editor could not open");
    }
    check(moved,expected);
    checkCompleteState(moved);
    Processor movedAfterPrepare;
    movedAfterPrepare.prepareToPlay(48000,128);
    movedAfterPrepare.setStateInformation(state.getData(),int(state.getSize()));
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(movedAfterPrepare.createEditor());
        if(editor==nullptr) throw std::runtime_error("Plugin editor could not reopen after live restore");
    }
    check(movedAfterPrepare,expected);
    checkCompleteState(movedAfterPrepare);

    // Duplicating a track makes two processors from the same saved state.
    // Both copies must retain every value and remain independent afterward.
    Processor copied;
    copied.setStateInformation(state.getData(),int(state.getSize()));
    copied.prepareToPlay(48000,128);
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(copied.createEditor());
        if(editor==nullptr) throw std::runtime_error("Copied plugin editor could not open");
    }
    check(copied,expected);
    checkCompleteState(copied);

    const auto changeOne=[&](Processor& processor,bool frequency)
    {
        const auto& current=processor.getParameters();
        for(size_t index=0;index<size_t(current.size());++index)
        {
            auto* ranged=dynamic_cast<juce::RangedAudioParameter*>(current[index]);
            if(ranged==nullptr) continue;
            const auto name=ranged->getName(64);
            const auto isFrequency=ranged->getLabel().equalsIgnoreCase("Hz")
                || name.containsIgnoreCase("frequency") || name.containsIgnoreCase("cutoff");
            if(isFrequency!=frequency) continue;
            const auto original=ranged->getValue();
            for(const auto position:{.11f,.91f,.35f,.7f})
            {
                const auto snapped=ranged->convertTo0to1(ranged->convertFrom0to1(position));
                if(std::abs(snapped-original)<=1.e-4f) continue;
                ranged->setValueNotifyingHost(snapped);
                return index;
            }
        }
        return size_t(current.size());
    };
    auto sourceAfterChange=expected;
    const auto frequencyIndex=changeOne(source,true);
    if(frequencyIndex<sourceAfterChange.size())
        sourceAfterChange[frequencyIndex]=source.getParameters()[frequencyIndex]->getValue();
    const auto otherIndex=changeOne(source,false);
    if(otherIndex<sourceAfterChange.size())
        sourceAfterChange[otherIndex]=source.getParameters()[otherIndex]->getValue();
    check(source,sourceAfterChange);
    check(moved,expected);
    check(movedAfterPrepare,expected);
    check(copied,expected);

    auto copiedAfterChange=expected;
    const auto copiedFrequencyIndex=changeOne(copied,true);
    if(copiedFrequencyIndex<copiedAfterChange.size())
        copiedAfterChange[copiedFrequencyIndex]=copied.getParameters()[copiedFrequencyIndex]->getValue();
    const auto copiedOtherIndex=changeOne(copied,false);
    if(copiedOtherIndex<copiedAfterChange.size())
        copiedAfterChange[copiedOtherIndex]=copied.getParameters()[copiedOtherIndex]->getValue();
    check(copied,copiedAfterChange);
    check(source,sourceAfterChange);
    check(moved,expected);
    check(movedAfterPrepare,expected);

    suitePresets::Library first(source.parameters), second(copied.parameters);
    if(!first.select(true)) throw std::runtime_error("First B must inherit A");
    first.load({"", "Init", {}});
    source.getStateInformation(state);
    copied.setStateInformation(state.getData(),int(state.getSize()));
    if(!second.isB() || !second.select(false)) throw std::runtime_error("A/B selection lost on session restore");
    check(copied,sourceAfterChange);
    second.copyAcross();
    second.load({"", "Init", {}});
    if(!second.select(true)) throw std::runtime_error("Cannot recall duplicated slot");
    check(copied,sourceAfterChange);
    if(!first.apply(second.snapshot()) || first.apply("<WrongPlugin/>"))
        throw std::runtime_error("Cross-instance settings validation failed");
    check(source,sourceAfterChange);
    if(!first.sounds.empty())
    {
        first.load({"", "Init", {}});
        if(!first.step(-1,{}) || first.name()!=first.sounds.back().name
            || !first.step(1,{}) || first.name()!="Init"
            || !first.step(1,{}) || first.name()!=first.sounds.front().name
            || !first.step(-1,{}) || first.name()!="Init")
            throw std::runtime_error("Preset arrows must wrap and return to Init");
        source.setNonRealtime(true);
        source.prepareToPlay(48000,256);
        for(const auto& sound:first.sounds)
        {
            first.load(sound);
            for(const auto& setting:sound.values)
            {
                auto* value=source.parameters.getRawParameterValue(setting.first);
                if(!value || std::abs(value->load()-setting.second)>.02f)
                    throw std::runtime_error((sound.name+" invalid setting "+setting.first).toStdString());
            }
            if(auto* bypass=source.getBypassParameter()) bypass->setValueNotifyingHost(0.f);
            juce::AudioBuffer<float> audio(std::max(source.getTotalNumInputChannels(),source.getTotalNumOutputChannels()),256);
            juce::MidiBuffer midi;
            float peak=0;
            for(int block=0;block<32;++block)
            {
                for(int ch=0;ch<audio.getNumChannels();++ch)
                    for(int i=0;i<256;++i) audio.setSample(ch,i,.15f*std::sin(.064f*(i+256*block)+.2f*ch));
                source.processBlock(audio,midi);
                for(int ch=0;ch<source.getTotalNumOutputChannels();++ch)
                    for(int i=0;i<256;++i)
                    {
                        const float x=audio.getSample(ch,i);
                        if(!std::isfinite(x)) throw std::runtime_error("Nonfinite preset output");
                        peak=std::max(peak,std::abs(x));
                    }
            }
            if(peak<1.e-6f) throw std::runtime_error(("Silent preset "+sound.name).toStdString());
        }
        source.releaseResources();
    }
}
