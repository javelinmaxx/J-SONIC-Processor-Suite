#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>

namespace streamStability
{
template <typename Processor>
int run (bool offline = false)
{
    auto owner = std::make_unique<Processor>();
    auto& processor = *owner;
    processor.setNonRealtime (offline);
    const bool instrument = processor.acceptsMidi() && processor.getTotalNumInputChannels() == 0;
    if (auto* bypass = processor.getBypassParameter())
    {
        bypass->setValueNotifyingHost (1.f);
        juce::MemoryBlock bypassed;
        processor.getStateInformation (bypassed);
        bypass->setValueNotifyingHost (0.f);
        processor.setStateInformation (bypassed.getData(), int (bypassed.getSize()));
        if (bypass->getValue() < .5f)
            throw std::runtime_error ("Valid saved state did not restore bypass");
        bypass->setValueNotifyingHost (0.f);
    }
    // Exercise optional analysis and transformer paths during fast renders.
    if (offline)
        for (const auto* id : { "automatic", "smart", "transformer" })
            if (auto* parameter = dynamic_cast<juce::AudioParameterBool*> (processor.parameters.getParameter (id)))
                parameter->setValueNotifyingHost (1.0f);

    juce::MemoryBlock original;
    processor.getStateInformation (original);
    const std::array<unsigned char, 7> corrupt { 0xde, 0xad, 0xbe, 0xef, 1, 2, 3 };
    juce::MemoryBlock unrelated;
    juce::AudioProcessor::copyXmlToBinary (juce::XmlElement ("UnrelatedPluginState"), unrelated);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> audio (std::max (processor.getTotalNumInputChannels(),
                                             processor.getTotalNumOutputChannels()), 512);
    constexpr std::array blockSizes { 0, 1, 17, 64, 127, 256, 512 };
    constexpr std::array rates { 44100., 48000., 96000. };
    float maximum = 0;
    int overloadFailures = 0, faultFailures = 0, recoveryFailures = 0;

    for (const auto rate : rates)
    {
        processor.setRateAndBufferSizeDetails (rate, 512);
        processor.prepareToPlay (rate, 512);
        processor.setStateInformation (corrupt.data(), int (corrupt.size()));
        processor.setStateInformation (unrelated.getData(), int (unrelated.getSize()));
        processor.setStateInformation (original.getData(), int (original.getSize() / 2));
        juce::MemoryBlock after;
        processor.getStateInformation (after);
        if (after != original)
            throw std::runtime_error ("Malformed or foreign state changed the active configuration");

        int position = 0;
        for (int phase = 0; phase < 3; ++phase)
        {
            // Warm up, inject IEEE faults, then drive the same instance with clean audio.
            bool finite = true;
            std::array<double, 2> lastEnergy {};
            // Allow the injected samples to traverse all reported lookahead.
            const int blocks = phase == 1 ? 70 : 180;
            for (int block = 0; block < blocks; ++block)
            {
                const auto count = blockSizes[static_cast<size_t> (block) % blockSizes.size()];
                audio.setSize (audio.getNumChannels(), count, false, false, true);
                midi.clear();
                if (instrument && phase == 0 && block == 1)
                    for (int note = 48; note < 64; ++note)
                        midi.addEvent (juce::MidiMessage::noteOn (1, note, 0.7f), 0);

                for (int ch = 0; ch < audio.getNumChannels(); ++ch)
                    for (int i = 0; i < count; ++i)
                    {
                        const auto sample = position + i;
                        const auto tone = std::sin (juce::MathConstants<double>::twoPi * (440 + 137 * ch) * sample / rate);
                        const auto overload = phase == 0 && sample % 997 < 4 ? 8.0 : 0.0;
                        audio.setSample (ch, i, instrument ? 0.f : static_cast<float> (.2 * tone + overload));
                    }
                if (! instrument && phase == 1 && block == 2)
                {
                    audio.setSample (0, 0, std::numeric_limits<float>::quiet_NaN());
                    audio.setSample (1, 1, std::numeric_limits<float>::infinity());
                    audio.setSample (1, 2, -std::numeric_limits<float>::infinity());
                }
                if (! instrument && phase == 0 && block >= 42 && block < 56)
                    processor.processBlockBypassed (audio, midi);
                else
                    processor.processBlock (audio, midi);
                for (int ch = 0; ch < processor.getTotalNumOutputChannels(); ++ch)
                    for (int i = 0; i < count; ++i)
                    {
                        const auto sample = audio.getSample (ch, i);
                        const auto valid = std::isfinite (sample);
                        finite &= valid;
                        if (valid)
                        {
                            maximum = std::max (maximum, std::abs (sample));
                            if (block >= blocks - 20)
                                lastEnergy[static_cast<size_t> (ch)] += double (sample) * sample;
                        }
                    }
                position += count;
            }
            const bool audible = lastEnergy[0] > 1.e-8 && lastEnergy[1] > 1.e-8;
            if (phase == 0 && (! finite || ! audible)) ++overloadFailures;
            if (phase == 1 && ! finite) ++faultFailures;
            if (phase == 2 && (! finite || ! audible)) ++recoveryFailures;
        }
        processor.releaseResources();
    }

    std::cout << processor.getName() << (offline ? " | offline" : " | realtime") << " | invalid state preserved | finite-input failures "
              << overloadFailures << "/3 | non-finite injection failures " << faultFailures
              << (instrument ? " (MIDI only)" : "/3") << " | recovery failures " << recoveryFailures
              << "/3 | max finite peak " << maximum << '\n';
    return overloadFailures + faultFailures + recoveryFailures == 0 ? 0 : 1;
}
}
