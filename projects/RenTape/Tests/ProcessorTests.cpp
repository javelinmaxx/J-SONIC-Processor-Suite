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
            return streamStability::run<RenTapeProcessor> (offlineStability);
        }
        juce::ScopedJuceInitialiser_GUI gui;
        const auto render=[] (float drive,float mix,float speed,float type=0,float hiss=0,float input=.6f)
        {
            RenTapeProcessor p;
            set (p,"tapeType",type); set (p,"hissLevel",hiss);
            set (p,"drive",drive); set (p,"mix",mix); set (p,"speed",speed);
            set (p,"wow",0); set (p,"flutter",0);
            p.prepareToPlay (48000,128);
            juce::AudioBuffer<float> audio (2,4096);
            juce::MidiBuffer midi;
            for (int i=0;i<4096;++i)
                for (int c=0;c<2;++c) audio.setSample (c,i,input*std::sin (1.6f*i));
            p.processBlock (audio,midi);
            if (mix==0)
                for (int i=0;i<4096;++i)
                    check (std::abs (audio.getSample(0,i)-(i<p.getLatencySamples() ? 0.f :
                        .6f*std::sin (1.6f*(i-p.getLatencySamples()))))<1.e-5f,"Dry path has correct latency");
            return audio.getRMSLevel (0,1024,3072);
        };
        const auto clean=render (0,0,30);
        const auto fast=render (0,100,30);
        check (fast<clean && fast>render (0,100,4),"Slow tape loses more high frequencies");
        check (fast>render (18,100,30),"High magnetic drive rounds peaks");
        check (render(6,100,15,2)>render(6,100,15,1) && render(6,100,15,1)>render(6,100,15,0),
               "Tape formulations increase high-frequency headroom");
        const auto noise=render(0,100,15,0,100,0);
        check (noise>0 && render(0,100,15,0,0,0)==0 && std::abs(render(0,100,15,0,50,0)-noise*.5f)<1.e-8f,
               "Hiss starts silent and scales linearly");
        verifyParameterRetention<RenTapeProcessor>();
        stateTests<RenTapeProcessor> (13);
        blockSizeTests<RenTapeProcessor>();
        if (argc > 2 && juce::String (argv[1]) == "--editor")
        {
            const juce::File clean (argc > 3 ? argv[3] : "");
            editorTests<RenTapeProcessor> (juce::File (argv[2]), 396, 12, 572,
                                                   argc > 3 ? &clean : nullptr);
        }
        std::cout << checks << " RenTape checks passed\n"; return 0;
    }
    catch (const std::exception& error) { std::cerr << "FAIL: " << error.what() << '\n'; return 1; }
}
