#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace suitePresets
{
struct Sound
{
    juce::String folder, name;
    std::vector<std::pair<juce::String, float>> values;
};

// Values use the controls' displayed units. Unspecified parameters start at their defaults.
inline std::vector<Sound> factory (const juce::String& type)
{
    if (type == "YinyangCompressorState") return {
        {"Vocals","Optical Leveler",{{"model",3},{"threshold",-23},{"ratio",3},{"attack",18},{"release",310},{"knee",12},{"sidechain",115},{"scHighTilt",3},{"autoGain",1}}},
        {"Vocals","Quiet Detail",{{"model",2},{"upward",1},{"threshold",-31},{"ratio",2},{"attack",24},{"release",230},{"mix",35},{"transformer",1},{"drive",4},{"evenHarmonics",15}}},
        {"Drums","Room Crush",{{"model",0},{"input",3},{"threshold",-25},{"ratio",10},{"attack",3},{"release",64},{"knee",2},{"variTransient",135},{"stereoLink",64},{"mix",42},{"transformer",1},{"drive",9},{"evenHarmonics",25},{"output",-1}}},
        {"Drums","Kick Snap",{{"model",1},{"threshold",-16},{"ratio",5},{"attack",28},{"release",95},{"sidechain",52},{"variTransient",75},{"autoGain",1}}},
        {"Bus","Stereo Glue",{{"model",1},{"threshold",-15},{"ratio",2},{"attack",32},{"release",220},{"knee",9},{"sidechain",125},{"mix",80}}},
        {"Bus","Velvet Mid Side",{{"model",2},{"midSide",1},{"stereoLink",75},{"threshold",-19},{"ratio",1.7f},{"knee",14},{"attack",42},{"release",420},{"transformer",1},{"drive",3},{"evenHarmonics",12}}}};
    if (type == "ShunDeEsserState") return {
        {"Vocals","Soft S",{{"mode",1},{"frequency",7100},{"q",2},{"attenuationFrequency",7600},{"attenuationQ",1.7f},{"threshold",-32},{"depth",5},{"attack",.6f},{"release",68}}},
        {"Vocals","Air Retained",{{"smart",1},{"relative",1},{"frequency",8100},{"q",1.8f},{"attenuationFrequency",9000},{"attenuationQ",1.4f},{"threshold",-15},{"depth",6},{"attack",.4f},{"release",95}}},
        {"Speech","Close Mic",{{"frequency",5200},{"q",1.1f},{"threshold",-29},{"depth",4},{"attack",.3f},{"release",110}}},
        {"Speech","Hard Consonants",{{"mode",1},{"smart",1},{"relative",1},{"frequency",4600},{"q",2.3f},{"attenuationFrequency",5100},{"attenuationQ",2},{"threshold",-13},{"depth",7},{"attack",.25f},{"release",72}}},
        {"Instruments","Cymbal Silk",{{"smart",1},{"mode",1},{"frequency",9800},{"q",1},{"attenuationFrequency",11100},{"attenuationQ",.8f},{"stereoLink",65},{"attack",4},{"release",170},{"depth",4}}},
        {"Instruments","String Squeak",{{"mode",1},{"frequency",3600},{"q",3},{"attenuationFrequency",3900},{"attenuationQ",3.4f},{"threshold",-34},{"depth",5},{"attack",2},{"release",130},{"stereoLink",80}}}};
    if (type == "KuoStereoState") return {
        {"Vocals","Short Double",{{"haasCenter",9},{"haasRange",2},{"haasRate",.6f},{"haasKeepTransient",80},{"width",22},{"velvetLow",12},{"velvetMid",75},{"velvetHigh",120}}},
        {"Vocals","Left Echo",{{"haasCenter",-18},{"haasRange",3},{"haasRate",.4f},{"haasKeepTransient",60},{"width",30},{"transientProtect",70},{"guardAttack",2},{"velvetLow",20}}},
        {"Drums","Tight Overheads",{{"haasCenter",4},{"haasRange",1},{"haasRate",2},{"haasKeepTransient",100},{"width",42},{"transientProtect",100},{"guardAttack",1},{"velvetLow",0},{"velvetMid",45},{"velvetHigh",140}}},
        {"Drums","Room Spread",{{"haasCenter",0},{"haasRange",0},{"width",58},{"transientProtect",85},{"guardAttack",3},{"velvetLow",10},{"velvetMid",92},{"velvetHigh",125},{"output",-1}}},
        {"Textures","Moving Clouds",{{"haasCenter",17},{"haasRange",10},{"haasRate",3},{"width",68},{"transientProtect",20},{"velvetLow",48},{"velvetHigh",130},{"output",-2}}},
        {"Textures","Fixed Offset",{{"haasCenter",-11},{"haasRange",0},{"width",18},{"velvetLow",0},{"velvetMid",120},{"velvetHigh",80}}}};
    if (type == "KuoVelvetState") return {
        {"Drums","Cymbal Halo",{{"width",48},{"transientProtect",95},{"guardAttack",2},{"velvetLow",0},{"velvetMid",22},{"velvetHigh",150},{"side",94}}},
        {"Drums","Focused Kit",{{"width",24},{"transientProtect",100},{"guardAttack",1},{"velvetLow",0},{"velvetMid",62},{"velvetHigh",105},{"side",72}}},
        {"Vocals","Air Layer",{{"width",32},{"velvetLow",0},{"velvetMid",40},{"velvetHigh",138},{"transientProtect",90},{"guardAttack",3}}},
        {"Vocals","Choir Width",{{"width",56},{"velvetLow",20},{"velvetMid",115},{"velvetHigh",88},{"transientProtect",54},{"side",90},{"output",-1}}},
        {"Keys","Soft Panorama",{{"width",72},{"transientProtect",22},{"guardAttack",6},{"velvetLow",45},{"velvetMid",115},{"velvetHigh",140},{"output",-2}}},
        {"Keys","Narrow Piano",{{"width",18},{"velvetLow",0},{"velvetMid",85},{"velvetHigh",125},{"side",58},{"transientProtect",96}}}};
    if (type == "RenTransformerState") return {
        {"Bus","Subtle Iron",{{"drive",2},{"evenHarmonics",8},{"response",45},{"mix",60}}},
        {"Bus","Warm Glue",{{"drive",5},{"evenHarmonics",26},{"response",90},{"mix",78},{"output",-1}}},
        {"Bass","Round Bottom",{{"drive",8},{"evenHarmonics",42},{"response",100},{"mix",72},{"output",-2}}},
        {"Bass","Clean Edge",{{"drive",10},{"evenHarmonics",12},{"response",0},{"mix",44},{"output",-1}}},
        {"Color","Copper Crunch",{{"drive",15},{"evenHarmonics",65},{"response",75},{"mix",56},{"output",-3}}},
        {"Color","Parallel Heat",{{"drive",18},{"evenHarmonics",88},{"response",35},{"mix",24},{"output",-2}}}};
    if (type == "NianSaturatorState") return {
        {"Drums","Snare Crack",{{"crossover",2100},{"lowDrive",15},{"highDrive",72},{"transient",5},{"mix",68},{"output",-1}}},
        {"Drums","Kick Weight",{{"crossover",230},{"lowDrive",64},{"highDrive",18},{"transient",23},{"mix",72},{"output",-2}}},
        {"Keys","Piano Sparkle",{{"crossover",3200},{"lowDrive",12},{"highDrive",48},{"transient",48},{"mix",60}}},
        {"Keys","Sustained Bloom",{{"crossover",720},{"lowDrive",30},{"highDrive",42},{"transient",92},{"mix",68},{"output",-1}}},
        {"Tube","Bass Grain",{{"mode",1},{"crossover",340},{"lowDrive",30},{"highDrive",68},{"transient",38},{"mix",74},{"output",-3}}},
        {"Tube","Soft Bus",{{"mode",1},{"crossover",1500},{"lowDrive",28},{"highDrive",20},{"transient",78},{"mix",42},{"output",-1}}}};
    if (type == "XuanPhaseState") return {
        {"Drums","Kick Focus",{{"automatic",1},{"split",180},{"low",12},{"depth",86},{"transient",125},{"link",100}}},
        {"Drums","Snare Impact",{{"automatic",1},{"split",1750},{"high",-10},{"depth",72},{"transient",85},{"link",76}}},
        {"Stereo","Independent Attacks",{{"automatic",1},{"depth",52},{"transient",240},{"link",0}}},
        {"Stereo","Dispersed Room",{{"automatic",1},{"depth",-42},{"transient",340},{"link",-70},{"split",620},{"high",18}}},
        {"Manual","Low Turn",{{"split",240},{"low",75},{"high",-8}}},
        {"Manual","Upper Sweep",{{"split",2150},{"low",-15},{"high",-85}}}};
    if (type == "ZaoDriveState") return {
        {"Warmth","Biased Console",{{"drive",9},{"bjtBias",24},{"tone",12400},{"mix",48},{"smart",1},{"transformer",1},{"coreDrive",4},{"dcBias",18},{"autoCompensate",1},{"output",-1}}},
        {"Warmth","Velvet Amp",{{"model",1},{"input",2},{"drive",15},{"tone",6400},{"mix",65},{"autoCompensate",1},{"output",-2}}},
        {"Diodes","Soft Shunt",{{"diodeCircuit",1},{"diodeKnee",75},{"drive",16},{"tone",8400},{"smart",1},{"mix",64},{"autoCompensate",1},{"output",-2}}},
        {"Diodes","Split Edge",{{"diodeCircuit",1},{"model",1},{"diodeKnee",32},{"drive",23},{"tone",5300},{"clear",0},{"transformer",1},{"coreDrive",8},{"dcBias",35},{"mix",46},{"output",-5}}},
        {"Folding","Gentle Bend",{{"wavefolder",1},{"foldStages",2},{"drive",8},{"tone",11000},{"mix",30},{"autoCompensate",1},{"output",-2}}},
        {"Folding","Broken Glass",{{"wavefolder",1},{"foldStages",4},{"drive",24},{"tone",7300},{"clear",0},{"smart",1},{"mix",54},{"output",-7}}}};
    if (type == "LanReverbState") return {
        {"Rooms","Studio Walls",{{"time",32},{"decay",.8f},{"predelay",7},{"scatter",76},{"diffusion",68},{"width",92},{"phase",32},{"tame",55},{"mix",18},{"lowShelfDb",-3},{"wetTame",25}}},
        {"Rooms","Vocal Chamber",{{"time",68},{"decay",2.1f},{"predelay",46},{"scatter",95},{"diffusion",82},{"width",115},{"tap",12},{"mix",26},{"lowShelfHz",310},{"lowShelfDb",-5},{"wetHighShelfHz",7800},{"wetHighShelfDb",1},{"wetTame",42}}},
        {"Delays","Tape Slap",{{"time",105},{"decay",.5f},{"predelay",0},{"scatter",0},{"diffusion",0},{"automatic",0},{"width",90},{"highShelfHz",4500},{"highShelfDb",-6},{"mix",19}}},
        {"Delays","Dotted Eighth",{{"sync",1},{"note",12},{"decay",2.8f},{"predelay",0},{"scatter",0},{"diffusion",0},{"tap",0},{"phase",0},{"width",145},{"lowShelfDb",-6},{"highShelfDb",-4},{"mix",30}}},
        {"Spaces","Wide Hall",{{"time",145},{"decay",5.5f},{"predelay",32},{"width",160},{"tap",-21},{"phase",68},{"tame",85},{"mix",38},{"wetLowShelfHz",260},{"wetLowShelfDb",-5},{"wetTame",56}}},
        {"Spaces","Octave Mist",{{"time",235},{"decay",12},{"predelay",65},{"diffusion",95},{"width",176},{"tap",38},{"phase",84},{"tame",94},{"mix",55},{"shimmer",42},{"highShelfHz",6400},{"highShelfDb",-3},{"wetLowShelfDb",-6},{"wetTame",68},{"output",-2}}}};
    return {};
}
}
