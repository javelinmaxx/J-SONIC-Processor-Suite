#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// The host, A/B snapshots and file presets store denormalised parameter values.
inline juce::ValueTree migrateControls (juce::ValueTree state)
{
    const auto find = [&] (const juce::String& id) { return state.getChildWithProperty ("id",id); };
    const auto add = [&] (const juce::String& id,float value)
    {
        if (find(id).isValid()) return;
        juce::ValueTree child ("PARAM");
        child.setProperty ("id",id,nullptr);
        child.setProperty ("value",value,nullptr);
        state.appendChild (child,nullptr);
    };
    if (state.hasType ("KuoStereoState"))
    {
        // A single balance retains the ratio but cannot recall common gain.
        for (const auto* band : {"Low","Mid","High"})
        {
            auto mid=find ("mid"+juce::String(band)), side=find ("side"+juce::String(band));
            const float m=mid.getProperty ("value",100.f), s=side.getProperty ("value",100.f);
            if (mid.isValid() && side.isValid())
                add ("balance"+juce::String(band), m==s ? 50.f : m>s ? 50.f*s/m : 100.f-50.f*m/s);
            state.removeChild (mid,nullptr);
            state.removeChild (side,nullptr);
        }
    }
    if (state.hasType ("NianSaturatorState"))
    {
        auto cuts=find ("peakCut");
        // The former polarity menu never affected T mode.
        const int mask=float(find("mode")["value"])>=.5f ? 0 : juce::roundToInt (float(cuts["value"]));
        for (int i=0;i<2;++i)
        {
            auto level=find (i==0 ? "lowDrive" : "highDrive");
            if (level.isValid() && (mask & (1<<i)))
                level.setProperty ("value",-std::abs (float(level["value"])),nullptr);
        }
        state.removeChild (cuts,nullptr);
    }
    if (state.hasType ("ZaoDriveState") && find ("tilt").isValid())
    {
        add ("driveTilt",float(find ("tilt")["value"])*100.f);
        state.removeChild (find ("tilt"),nullptr);
    }
    if (state.hasType ("RenTapeState") && find ("Hiss").isValid())
    {
        add ("hissLevel",float(find ("Hiss")["value"])*100.f);
        state.removeChild (find ("Hiss"),nullptr);
    }
    if (state.hasType ("YinyangCompressorState"))
        if (auto monitor=find ("scMonitor"); float(monitor["value"])>1.f)
            monitor.setProperty ("value",0.f,nullptr);
    return state;
}
