#pragma once
#include "../../MagneticControls.h"
#include "../../YinyangCompressor/Source/Oversampling4x.h"
#include "../../YinyangCompressor/Source/MagneticHysteresis.h"
#include "../../YinyangCompressor/Source/TransformerTanh.h"

namespace tape
{
struct Engine
{
    static constexpr auto state="RenTapeState", option="tapeType", hint="Choose Normal, Chrome or Metal for progressively more recording headroom and treble extension.";
    static constexpr auto first="RECORD  /  MAGNETIC RESPONSE", second="TRANSPORT  /  PLAYBACK";
    static constexpr unsigned colour=0xff743e32;
    static constexpr bool external=false, selectableType=true;
    static constexpr ren::Control controls[] {
        ren::drive,ren::bias,ren::response,
        {"speed","Speed","ips",3.8f,30,15,"Sets tape speed in inches per second and shifts the head bump and treble loss."},
        {"bump","Head bump","dB",0,6,2,"Raises the playback head resonance."},
        {"wow","Wow","%",0,100,8,"Adds slow tape speed drift."},
        {"flutter","Flutter","%",0,100,5,"Adds faster capstan modulation."},
        {"wear","Wear","%",0,100,10,"Increases high frequency loss and uneven tape contact."},
        ren::mix,ren::output,
        {"hissLevel","Hiss","%",0,100,0,"Adds adjustable independent tape noise to each playback channel."}
    };
    using Frame=std::array<float,2>;
    using Settings=std::array<float,std::size(controls)>;
    struct Channel
    {
        character::Oversampling4x converter;
        character::MagneticHysteresis magnetic;
        float treble=0, low=0, band=0, dc=0;
    };
    std::array<Channel,2> tracks;
    std::vector<Frame> clean, recorded;
    int latency=0, delay=0, cursor=0;
    float rate=48000, dcStep=0;
    double time=0;
    uint32_t rng=1;
    void prepare (double hz)
    {
        rate=float(hz);
        delay=juce::roundToInt (.002*hz);
        latency=delay+character::Oversampling4x::latencySamples;
        cursor=tapePos=0;
        time=0;
        rng=1;
        clean.assign (size_t(latency+1),{});
        recorded.assign (size_t(delay*2+4),{});
        dcStep=1-std::exp (-juce::MathConstants<float>::twoPi*8.f/rate);
        for (auto& t : tracks)
        {
            t.converter.prepare();
            t.magnetic.reset();
            t.low=t.treble=t.band=t.dc=0;
        }
    }
    int tapePos=0;
    void tick (Frame& audio,const Frame&,const Settings& p,float type,float bypass)
    {
        // Interpolate the formulation while the selector ramps over 10 ms.
        const float hiss=p[10]*.01f;
        const float drive=juce::Decibels::decibelsToGain (p[0])/(1.f+.25f*type);
        const float bias=p[1]*.006f, response=p[2]*.01f, speed=p[3]/15.f;
        const float wear=p[7]*.01f;
        const auto& curve=character::transformerTanh;
        const float offset=curve.evaluate (bias);
        const float normal=1.f/(drive*(1-offset*offset));
        const float bump=response*(juce::Decibels::decibelsToGain (p[4])-1);
        const float gain=juce::Decibels::decibelsToGain (p[9]);
        constexpr auto tau=juce::MathConstants<float>::twoPi;
        const float high=1-std::exp (-tau*17500.f*(1.f+.2f*type)*std::sqrt(speed)*(1-.8f*wear)/rate);
        const float f=2*std::sin (.5f*tau*65.f*speed/rate);
        const auto oscillator=[this] (double freq)
        { return float(std::sin (time*juce::MathConstants<double>::twoPi*freq)); };
        const float motion=.000012f*p[5]*(.74f*oscillator(.57)+.26f*oscillator(.93))
                          +.000001f*p[6]*oscillator(7.6);
        const float back=float(delay)+rate*motion;
        const int whole=int(back);
        const int size=int(recorded.size());
        const auto recent=size_t((tapePos+size-whole)%size), older=(recent+recorded.size()-1)%recorded.size();
        const auto next=(size_t(cursor)+1)%clean.size();
        const float contact=1-response*wear*.055f*(1+oscillator(2.9));
        for (size_t c=0;c<2;++c)
        {
            auto& t=tracks[c];
            auto frame=t.converter.upsample (audio[c]);
            for (auto& x : frame)
            {
                const float field=x*drive;
                const float memory=t.magnetic.process (field,drive);
                const float flux=field+(.42f-.08f*type)*response*(field-memory);
                x=(curve.evaluate (flux+bias)-offset)*normal;
            }
            const float x=t.converter.downsample (frame);
            t.dc+=dcStep*(x-t.dc);
            t.treble+=high*(x-t.dc-t.treble);
            // Damped state-variable bandpass models the playback head bump.
            t.low+=f*t.band;
            t.band+=f*(t.treble-t.low-t.band);
            recorded[size_t(tapePos)][c]=contact*(x-t.dc+response*(t.treble-x+t.dc)+bump*t.band);
            const float wet=recorded[recent][c]+(back-whole)*(recorded[older][c]-recorded[recent][c]);
            rng=1664525u*rng+1013904223u;
            const float noise=hiss*(float(rng>>8)/8388608.f-1)*.00025f;
            clean[size_t(cursor)][c]=audio[c];
            const float dry=clean[next][c];
            const float out=gain*(dry+p[8]*.01f*(wet+noise-dry));
            audio[c]=dry+(1-bypass)*(out-dry);
        }
        time+=1./rate;
        cursor=int(next);
        tapePos=(tapePos+1)%size;
    }
};
}
