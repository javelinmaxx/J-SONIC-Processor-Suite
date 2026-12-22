#pragma once
#include "../../Shared/MagneticControls.h"
#include <juce_dsp/juce_dsp.h>

namespace tanfx
{
struct Engine
{
    static constexpr auto state="TanState", option="Audition", hint="Hear only the transients selected by the detector.";
    static constexpr auto first="TRANSIENT SHAPE", second="SPECTRAL WEIGHT  /  OUTPUT";
    static constexpr unsigned colour=0xff325052;
    static constexpr bool external=true, selectableType=false;
    static constexpr ren::Control controls[] {
        {"attack","Attack","dB",-18,18,4,"Boosts or softens detected attacks."},
        {"sustain","Sustain","dB",-18,18,0,"Adjusts the level between attacks."},
        {"length","Length","ms",10,300,70,"Sets the decay time of the onset envelope."},
        {"sense","Sensitivity","%",0,100,55,"Increases sensitivity to small spectral changes."},
        {"focus","Focus","%",-100,100,0,"Turn left to shape tonal bins or right to shape noise."},
        {"low","Low","%",0,200,100,"Scales the shaping below 250 Hz."},
        {"middle","Mid","%",0,200,100,"Scales the shaping between 250 Hz and 3 kHz."},
        {"high","High","%",0,200,100,"Scales the shaping above 3 kHz."},
        ren::mix,ren::output
    };
    using Frame = std::array<float,2>;
    using Settings = std::array<float,10>;
    static constexpr int latency=512, hop=128, bins=257;
    juce::dsp::FFT fft {9};
    std::array<Frame,latency> audio {}, key {}, sum {};
    std::array<float,latency> window {};
    std::array<float,bins> past {}, magnitudes {}, mainSpectrum {}, gains {};
    std::array<float,3> envelope {};
    std::array<std::array<float,latency*2>,2> spectra {};
    std::array<float,latency*2> detector {};
    int cursor=0;
    float rate=48000;

    void prepare (double hz)
    {
        rate=float(hz);
        cursor=0;
        audio={}; key={}; sum={}; past={}; envelope={};
        for (int i=0;i<latency;++i)
            window[size_t(i)]=std::sin (juce::MathConstants<float>::pi*i/latency);
    }

    void analyse (const Settings& p,float audition)
    {
        // Link using summed channel powers so opposite polarity attacks survive.
        magnitudes.fill (0);
        mainSpectrum.fill (0);
        for (size_t c=0;c<2;++c)
        {
            auto& s=spectra[c];
            for (size_t i=0;i<latency;++i)
            {
                const auto at=(size_t(cursor)+i)%latency;
                s[i]=window[i]*audio[at][c];
                detector[i]=window[i]*key[at][c];
            }
            fft.performRealOnlyForwardTransform (s.data(),true);
            fft.performFrequencyOnlyForwardTransform (detector.data(),true);
            for (size_t k=0;k<bins;++k)
            {
                magnitudes[k]+=detector[k]*detector[k];
                mainSpectrum[k]+=s[k*2]*s[k*2]+s[k*2+1]*s[k*2+1];
            }
        }
        std::array<float,3> flux {}, level {};
        const auto band=[&] (size_t k) -> size_t
        {
            const auto hz=float(k)*rate/latency;
            return hz<250 ? 0 : hz<3000 ? 1 : 2;
        };
        for (size_t k=0;k<bins;++k)
        {
            const auto magnitude=std::sqrt (magnitudes[k]);
            flux[band(k)]+=std::max (0.f,magnitude-past[k]);
            level[band(k)]+=magnitude;
            past[k]=magnitude;
        }
        const float decay=std::exp (-hop*1000.f/(rate*p[2]));
        for (size_t b=0;b<3;++b)
        {
            const float onset=flux[b]/(level[b]+.02f);
            envelope[b]=std::max (envelope[b]*decay,std::clamp (3.f*(onset-.62f+.0055f*p[3]),0.f,1.f));
        }
        const auto attack=juce::Decibels::decibelsToGain (p[0]);
        const auto sustain=juce::Decibels::decibelsToGain (p[1]);
        for (size_t k=0;k<bins;++k)
        {
            // A sinusoid concentrates its energy in a small neighbourhood.
            // Use a soft mask to avoid binary gates at the edge of a partial.
            float near=0, total=1.e-12f;
            for (int j=-6;j<=6;++j)
            {
                const auto bin=int(k)+j;
                if (bin<0 || bin>=bins) continue;
                total+=mainSpectrum[size_t(bin)];
                if (std::abs(j)<=1) near+=mainSpectrum[size_t(bin)];
            }
            const float tone=std::clamp ((near/total-.22f)*1.6f,0.f,1.f);
            const float focus=p[4]*.01f;
            const float weight=(1-std::abs(focus)*(focus>0 ? tone : 1-tone));
            const auto b=band(k);
            const float transient=envelope[b];
            const float shaped=sustain+transient*(attack-sustain);
            const auto strength=p[5+b]*.01f*weight;
            const float scale=std::pow (std::max (.001f,shaped),strength);
            gains[k]=scale+audition*(transient*weight*std::min (1.f,strength)-scale);
        }
        for (size_t c=0;c<2;++c)
        {
            auto& s=spectra[c];
            for (size_t k=0;k<bins;++k)
            {
                s[2*k]*=gains[k];
                s[2*k+1]*=gains[k];
            }
            fft.performRealOnlyInverseTransform (s.data());
            // Four overlapping sine windows sum to two after squaring.
            for (size_t i=0;i<latency;++i)
                sum[(size_t(cursor)+i)%latency][c]+=.5f*window[i]*s[i];
        }
    }

    void tick (Frame& input,const Frame& side,const Settings& p,float audition,float bypass)
    {
        const auto at=size_t(cursor);
        const auto dry=audio[at];
        audio[at]=input;
        key[at]=side;
        const float gain=juce::Decibels::decibelsToGain (p[9]);
        const float mix=p[8]*.01f+audition*(1-p[8]*.01f);
        for (size_t c=0;c<2;++c)
        {
            const float wet=gain*(dry[c]+mix*(sum[at][c]-dry[c]));
            input[c]=dry[c]+(1-bypass)*(wet-dry[c]);
        }
        sum[at]={};
        cursor=(cursor+1)%latency;
        if (cursor%hop==0) analyse (p,audition);
    }
};
}
