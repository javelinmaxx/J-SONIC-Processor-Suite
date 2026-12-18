#pragma once
#include "Engine.h"
#include <juce_audio_processors/juce_audio_processors.h>

class ANGProcessor final : public juce::AudioProcessor
{
public:
    ANGProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override { engine.release(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;
    juce::AudioProcessorParameter* getBypassParameter() const override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorValueTreeState parameters;
    std::atomic<bool> benderDetailsOpen {false};
    ang::Engine engine;
    ang::Scale bankScale (int bank) const;
    void cycleNote (int bank, int note);
    void resetNotes (int bank);
    static juce::StringArray roots();
    static juce::StringArray scales();
    static juce::String noteName (int midi);
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void process (juce::AudioBuffer<float>&, bool hostBypass);
    std::array<std::array<juce::AudioParameterChoice*,12>,4> noteRules {};
    std::array<std::atomic<float>*, 35> controls {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ANGProcessor)
};
