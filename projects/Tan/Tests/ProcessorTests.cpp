#include "../../Shared/StreamStabilityTests.h"
#include "../Source/PluginProcessor.h"
#include "../../Shared/ParameterRetentionTests.h"
#include "../../Shared/StagePluginTests.h"
using namespace stageTests;
int main (int argc, char** argv)
{
    try
    {
        const bool offlineStability = argc > 1 && juce::String (argv[1]) == "--offline-stream-stability";
        if (offlineStability || (argc > 1 && juce::String (argv[1]) == "--stream-stability"))
        {
            juce::ScopedJuceInitialiser_GUI stabilityGui;
            return streamStability::run<TanProcessor> (offlineStability);
        }
        juce::ScopedJuceInitialiser_GUI gui;
        const auto pulse=[] (float attack,bool external)
        {
            TanProcessor p;
            if (external)
            {
                auto layout=p.getBusesLayout();
                layout.inputBuses.set (1,juce::AudioChannelSet::mono());
                check (p.setBusesLayout (layout),"Mono key bus can drive stereo processing");
            }
            set (p,"attack",attack);
            p.prepareToPlay (48000,256);
            juce::AudioBuffer<float> audio (external ? 3 : 2,2048);
            audio.clear();
            audio.setSample (0,256,.25f);
            audio.setSample (1,256,-.25f);
            juce::MidiBuffer midi;
            p.processBlock (audio,midi);
            const int pos=256+p.getLatencySamples();
            check (std::abs (audio.getSample(0,pos)+audio.getSample(1,pos))<1.e-5f,"Stereo imaging retained");
            return audio.getSample (0,pos);
        };
        check (std::abs (pulse (0,false)-.25f)<1.e-5f,"Neutral spectral reconstruction at declared latency");
        check (pulse (6,false)>.4f && pulse (-6,false)<.18f,"Positive and negative transient shaping");
        check (std::abs (pulse (6,true)-.25f)<1.e-5f,"Silent external key prevents attack boosts");
        verifyParameterRetention<TanProcessor>();
        stateTests<TanProcessor> (12);
        blockSizeTests<TanProcessor>();
        if (argc > 2 && juce::String (argv[1]) == "--editor")
        {
            const juce::File clean (argc > 3 ? argv[3] : "");
            editorTests<TanProcessor> (juce::File (argv[2]), 396, 10, 484,
                                                   argc > 3 ? &clean : nullptr);
        }
        std::cout << checks << " Tan checks passed\n"; return 0;
    }
    catch (const std::exception& error) { std::cerr << "FAIL: " << error.what() << '\n'; return 1; }
}
