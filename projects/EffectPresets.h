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
        {"Bus","Velvet Mid Side",{{"model",2},{"midSide",1},{"stereoLink",75},{"threshold",-19},{"ratio",1.7f},{"knee",14},{"attack",42},{"release",420},{"transformer",1},{"drive",3},{"evenHarmonics",12}}},
        {"Showcase","Inside Out Snare",{{"model",0},{"upward",0},{"ratio",30.5f},{"threshold",-19},{"attack",7},{"release",95},{"knee",2},{"mix",36},{"variTransient",150},{"transformer",1},{"drive",6}}},
        {"Showcase","Side Bloom",{{"model",2},{"upward",1},{"midSide",1},{"stereoLink",15},{"threshold",-32},{"ratio",2},{"attack",35},{"release",370},{"sidechain",180},{"mix",27},{"output",-2}}},
        {"Showcase","Brass Brake",{{"model",3},{"threshold",-21},{"ratio",6},{"attack",3},{"release",260},{"scHighTilt",4},{"sidechain",220},{"transformer",1},{"drive",8},{"evenHarmonics",70},{"mix",54}}},
        {"Showcase","Ghost Notes",{{"model",1},{"upward",1},{"threshold",-36},{"ratio",3},{"attack",2},{"release",80},{"sidechain",125},{"mix",18},{"transformer",1},{"drive",3},{"output",-2}}},
        {"Utility","Level Starter",{{"model",2},{"ratio",2},{"threshold",-16},{"knee",10},{"attack",22},{"release",190},{"autoGain",1}}},
        {"Utility","Peak Catcher",{{"model",0},{"threshold",-6},{"ratio",12},{"attack",0.2f},{"release",68},{"knee",2},{"sidechain",0}}}};
    if (type == "ShunDeEsserState") return {
        {"Vocals","Soft S",{{"mode",1},{"frequency",7100},{"q",2},{"attenuationFrequency",7600},{"attenuationQ",1.7f},{"threshold",-32},{"depth",5},{"attack",.6f},{"release",68}}},
        {"Vocals","Air Retained",{{"smart",1},{"relative",1},{"frequency",8100},{"q",1.8f},{"attenuationFrequency",9000},{"attenuationQ",1.4f},{"threshold",-15},{"depth",6},{"attack",.4f},{"release",95}}},
        {"Speech","Close Mic",{{"frequency",5200},{"q",1.1f},{"threshold",-29},{"depth",4},{"attack",.3f},{"release",110}}},
        {"Speech","Hard Consonants",{{"mode",1},{"smart",1},{"relative",1},{"frequency",4600},{"q",2.3f},{"attenuationFrequency",5100},{"attenuationQ",2},{"threshold",-13},{"depth",7},{"attack",.25f},{"release",72}}},
        {"Instruments","Cymbal Silk",{{"smart",1},{"mode",1},{"frequency",9800},{"q",1},{"attenuationFrequency",11100},{"attenuationQ",.8f},{"stereoLink",65},{"attack",4},{"release",170},{"depth",4}}},
        {"Instruments","String Squeak",{{"mode",1},{"frequency",3600},{"q",3},{"attenuationFrequency",3900},{"attenuationQ",3.4f},{"threshold",-34},{"depth",5},{"attack",2},{"release",130},{"stereoLink",80}}},
        {"Showcase","Breath Without Bite",{{"smart",1},{"relative",1},{"frequency",4900},{"q",3},{"attenuationFrequency",7400},{"attenuationQ",1.2f},{"depth",4},{"threshold",-16},{"attack",0.4f},{"release",145}}},
        {"Showcase","Pick Tamer",{{"mode",1},{"smart",1},{"frequency",2600},{"q",3.4f},{"attenuationFrequency",4200},{"attenuationQ",2.6f},{"threshold",-31},{"depth",6},{"attack",0.2f},{"release",43},{"stereoLink",30}}},
        {"Showcase","Ribbon Hats",{{"mode",1},{"smart",1},{"relative",1},{"frequency",10500},{"q",1.5f},{"attenuationFrequency",8900},{"attenuationQ",0.8f},{"threshold",-14},{"depth",5},{"attack",6},{"release",230},{"stereoLink",40}}},
        {"Showcase","Snare Spill",{{"mode",1},{"relative",1},{"frequency",3200},{"q",4},{"attenuationFrequency",5900},{"attenuationQ",2},{"threshold",-18},{"depth",5},{"attack",1},{"release",60}}},
        {"Utility","Vocal Starter",{{"mode",1},{"frequency",6500},{"attenuationFrequency",6500},{"threshold",-27},{"depth",3},{"attack",1},{"release",90}}},
        {"Utility","Gentle Wideband",{{"mode",0},{"relative",1},{"frequency",7600},{"threshold",-12},{"depth",2},{"attack",2},{"release",115}}}};
    if (type == "KuoStereoState") return {
        {"Vocals","Short Double",{{"haasCenter",9},{"haasRange",2},{"haasRate",.6f},{"haasKeepTransient",80},{"width",22},{"velvetLow",12},{"velvetMid",75},{"velvetHigh",120}}},
        {"Vocals","Left Echo",{{"haasCenter",-18},{"haasRange",3},{"haasRate",.4f},{"haasKeepTransient",60},{"width",30},{"transientProtect",70},{"guardAttack",2},{"velvetLow",20}}},
        {"Drums","Tight Overheads",{{"haasCenter",4},{"haasRange",1},{"haasRate",2},{"haasKeepTransient",100},{"width",42},{"transientProtect",100},{"guardAttack",1},{"velvetLow",0},{"velvetMid",45},{"velvetHigh",140}}},
        {"Drums","Room Spread",{{"haasCenter",0},{"haasRange",0},{"width",58},{"transientProtect",85},{"guardAttack",3},{"velvetLow",10},{"velvetMid",92},{"velvetHigh",125},{"output",-1}}},
        {"Textures","Moving Clouds",{{"haasCenter",17},{"haasRange",10},{"haasRate",3},{"width",68},{"transientProtect",20},{"velvetLow",48},{"velvetHigh",130},{"output",-2}}},
        {"Textures","Fixed Offset",{{"haasCenter",-11},{"haasRange",0},{"width",18},{"velvetLow",0},{"velvetMid",120},{"velvetHigh",80}}},
        {"Showcase","Floating Center",{{"haasCenter",0},{"haasRange",9},{"haasRate",1.8f},{"haasKeepTransient",100},{"width",47},{"transientProtect",100},{"velvetLow",0},{"velvetMid",35},{"velvetHigh",180},{"output",-2}}},
        {"Showcase","Reverse Halo",{{"haasCenter",-24},{"haasRange",4},{"haasRate",0.3f},{"haasKeepTransient",82},{"width",56},{"velvetLow",0},{"velvetMid",155},{"velvetHigh",30},{"guardAttack",6},{"output",-3}}},
        {"Showcase","Moving Pick",{{"haasCenter",7},{"haasRange",5},{"haasRate",4},{"haasKeepTransient",100},{"width",31},{"transientProtect",45},{"guardAttack",8},{"velvetLow",0},{"velvetMid",15},{"velvetHigh",200}}},
        {"Showcase","Hollow Choir",{{"haasCenter",-6},{"haasRange",2},{"haasRate",0.2f},{"width",67},{"velvetLow",25},{"velvetMid",0},{"velvetHigh",155},{"transientProtect",20},{"output",-2}}},
        {"Utility","Haas Only",{{"haasCenter",9},{"haasRange",0},{"width",0}}},
        {"Utility","Velvet Only",{{"haasCenter",0},{"haasRange",0},{"width",35},{"velvetLow",0},{"transientProtect",90}}}};
    if (type == "KuoVelvetState") return {
        {"Drums","Cymbal Halo",{{"width",48},{"transientProtect",95},{"guardAttack",2},{"velvetLow",0},{"velvetMid",22},{"velvetHigh",150},{"side",94}}},
        {"Drums","Focused Kit",{{"width",24},{"transientProtect",100},{"guardAttack",1},{"velvetLow",0},{"velvetMid",62},{"velvetHigh",105},{"side",72}}},
        {"Vocals","Air Layer",{{"width",32},{"velvetLow",0},{"velvetMid",40},{"velvetHigh",138},{"transientProtect",90},{"guardAttack",3}}},
        {"Vocals","Choir Width",{{"width",56},{"velvetLow",20},{"velvetMid",115},{"velvetHigh",88},{"transientProtect",54},{"side",90},{"output",-1}}},
        {"Keys","Soft Panorama",{{"width",72},{"transientProtect",22},{"guardAttack",6},{"velvetLow",45},{"velvetMid",115},{"velvetHigh",140},{"output",-2}}},
        {"Keys","Narrow Piano",{{"width",18},{"velvetLow",0},{"velvetMid",85},{"velvetHigh",125},{"side",58},{"transientProtect",96}}},
        {"Showcase","Velvet Telephone",{{"width",88},{"velvetLow",0},{"velvetMid",195},{"velvetHigh",0},{"side",66},{"transientProtect",36},{"output",-2}}},
        {"Showcase","Split Horizon",{{"width",72},{"velvetLow",55},{"velvetMid",0},{"velvetHigh",180},{"side",78},{"transientProtect",100},{"guardAttack",4},{"output",-2}}},
        {"Showcase","Late Sparkle",{{"width",76},{"velvetLow",0},{"velvetMid",18},{"velvetHigh",190},{"side",93},{"transientProtect",100},{"guardAttack",0},{"output",-2}}},
        {"Showcase","Narrow Bloom",{{"width",98},{"velvetLow",0},{"velvetMid",105},{"velvetHigh",155},{"side",43},{"transientProtect",95},{"guardAttack",9}}},
        {"Utility","Mono Check",{{"width",0},{"side",0}}},
        {"Utility","Half Side",{{"width",0},{"side",50}}}};
    if (type == "TanState") return {
        {"Drums","Snare Snap",{{"attack",6},{"sustain",-4},{"length",55},{"low",30}}},
        {"Drums","Kick Weight",{{"attack",5},{"low",140},{"middle",40},{"high",10}}},
        {"Drums","Short Room",{{"sustain",-9},{"length",80},{"sense",42}}},
        {"Drums","Soft Cymbals",{{"attack",-5},{"low",0},{"middle",15},{"high",115}}},
        {"Music","Piano Hammer",{{"attack",4},{"focus",45},{"length",38},{"high",130}}},
        {"Music","Slow Strings",{{"attack",-6},{"sustain",2},{"length",160},{"focus",-45}}},
        {"Showcase","Air Only",{{"attack",9},{"focus",100},{"low",0},{"middle",0},{"mix",65}}},
        {"Showcase","Tonal Swell",{{"attack",-12},{"sustain",4},{"length",190},{"focus",-100}}},
        {"Showcase","Tape Chops",{{"attack",6},{"sustain",-18},{"length",30},{"output",-4}}},
        {"Showcase","Room Bloom",{{"attack",-6},{"sustain",6},{"low",35},{"mix",55}}},
        {"Utility","Flat",{{"attack",0}}},
        {"Utility","Find Attacks",{{"Audition",1},{"length",45}}}};
    if (type == "RenTapeState") return {
        {"Bus","Master Reel",{{"tapeType",2},{"drive",2},{"speed",30},{"wow",0},{"flutter",0},{"wear",0}}},
        {"Bus","Warm Print",{{"drive",5},{"speed",15},{"bump",3},{"mix",80}}},
        {"Drums","Punch",{{"drive",9},{"speed",20},{"bump",4},{"mix",50}}},
        {"Drums","Dark Kit",{{"drive",7},{"speed",7.5f},{"wear",45}}},
        {"Music","Worn Keys",{{"drive",4},{"wow",60},{"flutter",35},{"wear",40}}},
        {"Music","Vocal Reel",{{"tapeType",1},{"drive",6},{"evenHarmonics",32},{"response",65},{"speed",24}}},
        {"Showcase","Cassette",{{"speed",3.8f},{"wear",80},{"hissLevel",100},{"wow",50},{"flutter",65}}},
        {"Showcase","Bent Capstan",{{"wow",100},{"flutter",95},{"speed",8},{"mix",70}}},
        {"Showcase","Parallel Rust",{{"drive",18},{"evenHarmonics",75},{"wear",90},{"mix",35}}},
        {"Showcase","Dub Bass",{{"drive",8},{"speed",12},{"bump",6},{"wear",60}}},
        {"Utility","Clean Transport",{{"drive",0},{"wow",0},{"flutter",0},{"response",0}}},
        {"Utility","Drive Only",{{"response",0},{"wow",0},{"flutter",0},{"drive",10}}}};
    if (type == "RenTransformerState") return {
        {"Bus","Subtle Iron",{{"drive",2},{"evenHarmonics",8},{"response",45},{"mix",60}}},
        {"Bus","Warm Glue",{{"drive",5},{"evenHarmonics",26},{"response",90},{"mix",78},{"output",-1}}},
        {"Bass","Round Bottom",{{"drive",8},{"evenHarmonics",42},{"response",100},{"mix",72},{"output",-2}}},
        {"Bass","Clean Edge",{{"drive",10},{"evenHarmonics",12},{"response",0},{"mix",44},{"output",-1}}},
        {"Color","Copper Crunch",{{"drive",15},{"evenHarmonics",65},{"response",75},{"mix",56},{"output",-3}}},
        {"Color","Parallel Heat",{{"drive",18},{"evenHarmonics",88},{"response",35},{"mix",24},{"output",-2}}},
        {"Showcase","Bare Copper",{{"drive",16},{"response",0},{"evenHarmonics",95},{"mix",29},{"output",-2}}},
        {"Showcase","Dark Ribbon",{{"drive",5},{"response",100},{"evenHarmonics",0},{"mix",90},{"output",-1}}},
        {"Showcase","Brass Dust",{{"drive",17},{"response",85},{"evenHarmonics",20},{"mix",19},{"output",-1}}},
        {"Showcase","Soft Symmetry",{{"drive",11},{"response",12},{"evenHarmonics",0},{"mix",66},{"output",-3}}},
        {"Utility","Iron Starter",{{"drive",3},{"response",60},{"evenHarmonics",25},{"mix",45}}},
        {"Utility","Trim Down 6 dB",{{"drive",0},{"mix",0},{"output",-6}}}};
    if (type == "NianSaturatorState") return {
        {"Drums","Snare Crack",{{"crossover",2100},{"lowDrive",15},{"highDrive",72},{"transient",5},{"mix",68},{"output",-1}}},
        {"Drums","Kick Weight",{{"crossover",230},{"lowDrive",64},{"highDrive",18},{"transient",23},{"mix",72},{"output",-2}}},
        {"Keys","Piano Sparkle",{{"crossover",3200},{"lowDrive",12},{"highDrive",48},{"transient",48},{"mix",60}}},
        {"Keys","Sustained Bloom",{{"crossover",720},{"lowDrive",30},{"highDrive",42},{"transient",92},{"mix",68},{"output",-1}}},
        {"Tube","Bass Grain",{{"mode",1},{"crossover",340},{"lowDrive",30},{"highDrive",68},{"transient",38},{"mix",74},{"output",-3}}},
        {"Tube","Soft Bus",{{"mode",1},{"crossover",1500},{"lowDrive",28},{"highDrive",20},{"transient",78},{"mix",42},{"output",-1}}},
        {"Showcase","Pick and Air",{{"mode",0},{"crossover",3600},{"lowDrive",4},{"highDrive",86},{"transient",0},{"mix",48},{"output",-2}}},
        {"Showcase","Cello Bloom",{{"mode",0},{"crossover",480},{"lowDrive",71},{"highDrive",12},{"transient",96},{"mix",52},{"output",-2}}},
        {"Showcase","Split Tape",{{"mode",1},{"crossover",270},{"lowDrive",8},{"highDrive",82},{"transient",12},{"mix",37},{"output",-2}}},
        {"Showcase","Long Ember",{{"mode",1},{"crossover",1700},{"lowDrive",75},{"highDrive",6},{"transient",100},{"mix",32},{"output",-2}}},
        {"Utility","Low Band Starter",{{"mode",0},{"crossover",250},{"lowDrive",36},{"highDrive",0},{"transient",40},{"mix",55}}},
        {"Utility","High Band Starter",{{"mode",1},{"crossover",2500},{"lowDrive",0},{"highDrive",35},{"transient",50},{"mix",50}}}};
    if (type == "XuanPhaseState") return {
        {"Drums","Kick Focus",{{"automatic",1},{"split",180},{"low",12},{"depth",86},{"transient",125},{"link",100}}},
        {"Drums","Snare Impact",{{"automatic",1},{"split",1750},{"high",-10},{"depth",72},{"transient",85},{"link",76}}},
        {"Stereo","Independent Attacks",{{"automatic",1},{"depth",52},{"transient",240},{"link",0}}},
        {"Stereo","Dispersed Room",{{"automatic",1},{"depth",-42},{"transient",340},{"link",-70},{"split",620},{"high",18}}},
        {"Manual","Low Turn",{{"split",240},{"low",75},{"high",-8}}},
        {"Manual","Upper Sweep",{{"split",2150},{"low",-15},{"high",-85}}},
        {"Showcase","Opposite Shores",{{"automatic",1},{"depth",65},{"link",-100},{"transient",430},{"low",-38},{"high",42},{"split",560}}},
        {"Showcase","Soft Focus",{{"automatic",1},{"depth",-68},{"link",100},{"transient",620},{"split",270},{"high",23}}},
        {"Showcase","Staggered Mallets",{{"automatic",1},{"depth",82},{"link",-55},{"transient",54},{"split",1600},{"low",20},{"high",-40}}},
        {"Showcase","Twisted Bass",{{"automatic",0},{"split",140},{"low",120},{"high",-30}}},
        {"Utility","Linked Starter",{{"automatic",1},{"depth",28},{"link",100},{"transient",180}}},
        {"Utility","Quarter Turn",{{"automatic",0},{"low",90},{"high",90},{"split",1000}}}};
    if (type == "ZaoDriveState") return {
        {"Warmth","Biased Console",{{"drive",9},{"bjtBias",24},{"tone",12400},{"mix",48},{"smart",1},{"transformer",1},{"coreDrive",4},{"dcBias",18},{"autoCompensate",1},{"output",-1}}},
        {"Warmth","Velvet Amp",{{"model",1},{"input",2},{"drive",15},{"tone",6400},{"mix",65},{"autoCompensate",1},{"output",-2}}},
        {"Diodes","Soft Shunt",{{"diodeCircuit",1},{"diodeKnee",75},{"drive",16},{"tone",8400},{"smart",1},{"mix",64},{"autoCompensate",1},{"output",-2}}},
        {"Diodes","Split Edge",{{"diodeCircuit",1},{"model",1},{"diodeKnee",32},{"drive",23},{"tone",5300},{"clear",0},{"transformer",1},{"coreDrive",8},{"dcBias",35},{"mix",46},{"output",-5}}},
        {"Folding","Gentle Bend",{{"wavefolder",1},{"foldStages",2},{"drive",8},{"tone",11000},{"mix",30},{"autoCompensate",1},{"output",-2}}},
        {"Folding","Broken Glass",{{"wavefolder",1},{"foldStages",4},{"drive",24},{"tone",7300},{"clear",0},{"smart",1},{"mix",54},{"output",-7}}},
        {"Showcase","Folded Brass",{{"wavefolder",1},{"foldStages",3},{"drive",14},{"clear",1},{"smart",1},{"mix",28},{"tone",8700},{"transformer",1},{"coreDrive",5},{"dcBias",35},{"output",-4}}},
        {"Showcase","Thin Filament",{{"diodeCircuit",1},{"model",1},{"diodeKnee",32},{"drive",13},{"tone",5400},{"mix",36},{"smart",1},{"clear",1},{"autoCompensate",1},{"output",-2}}},
        {"Showcase","Hot Bias",{{"bjtBias",78},{"drive",18},{"smart",1},{"tone",6900},{"transformer",1},{"coreDrive",8},{"dcBias",65},{"mix",30},{"output",-4}}},
        {"Showcase","Parallel Prism",{{"wavefolder",1},{"foldStages",4},{"drive",26},{"mix",12},{"clear",1},{"tone",4200},{"output",-2}}},
        {"Utility","Drive Starter",{{"model",1},{"input",0},{"drive",5},{"mix",30},{"tone",14000},{"autoCompensate",1}}},
        {"Utility","Single Fold",{{"wavefolder",1},{"foldStages",1},{"drive",6},{"mix",40},{"tone",12000},{"output",-2}}}};
    if (type == "LanReverbState") return {
        {"Rooms","Studio Walls",{{"time",32},{"decay",.8f},{"predelay",7},{"scatter",76},{"diffusion",68},{"width",92},{"phase",32},{"tame",55},{"mix",18},{"lowShelfDb",-3},{"wetTame",25}}},
        {"Rooms","Vocal Chamber",{{"time",68},{"decay",2.1f},{"predelay",46},{"scatter",95},{"diffusion",82},{"width",115},{"tap",12},{"mix",26},{"lowShelfHz",310},{"lowShelfDb",-5},{"wetHighShelfHz",7800},{"wetHighShelfDb",1},{"wetTame",42}}},
        {"Delays","Tape Slap",{{"time",105},{"decay",.5f},{"predelay",0},{"scatter",0},{"diffusion",0},{"automatic",0},{"width",90},{"highShelfHz",4500},{"highShelfDb",-6},{"mix",19}}},
        {"Delays","Dotted Eighth",{{"sync",1},{"note",12},{"decay",2.8f},{"predelay",0},{"scatter",0},{"diffusion",0},{"tap",0},{"phase",0},{"width",145},{"lowShelfDb",-6},{"highShelfDb",-4},{"mix",30}}},
        {"Spaces","Wide Hall",{{"time",145},{"decay",5.5f},{"predelay",32},{"width",160},{"tap",-21},{"phase",68},{"tame",85},{"mix",38},{"wetLowShelfHz",260},{"wetLowShelfDb",-5},{"wetTame",56}}},
        {"Spaces","Octave Mist",{{"time",235},{"decay",12},{"predelay",65},{"diffusion",95},{"width",176},{"tap",38},{"phase",84},{"tame",94},{"mix",55},{"shimmer",42},{"highShelfHz",6400},{"highShelfDb",-3},{"wetLowShelfDb",-6},{"wetTame",68},{"output",-2}}},
        {"Showcase","Frosted Repeats",{{"sync",1},{"note",12},{"scatter",14},{"diffusion",18},{"tap",-44},{"phase",72},{"shimmer",32},{"decay",4},{"width",165},{"highShelfDb",-5},{"wetHighShelfDb",2},{"mix",26}}},
        {"Showcase","Deep Lantern",{{"time",330},{"decay",14},{"scatter",97},{"diffusion",65},{"tap",-65},{"phase",90},{"tame",90},{"wetTame",80},{"lowShelfDb",-8},{"highShelfDb",-4},{"wetLowShelfDb",2},{"width",185},{"mix",38},{"output",-2}}},
        {"Showcase","Tin Staircase",{{"time",43},{"predelay",8},{"decay",2.1f},{"scatter",42},{"diffusion",15},{"tap",55},{"phase",38},{"tame",93},{"shimmer",17},{"wetLowShelfDb",-7},{"wetHighShelfDb",-4},{"width",72},{"mix",24}}},
        {"Showcase","Mono Mirage",{{"time",160},{"decay",6},{"scatter",88},{"width",0},{"tap",34},{"phase",82},{"diffusion",62},{"highShelfDb",-6},{"shimmer",23},{"wetTame",82},{"mix",30}}},
        {"Utility","Room Send",{{"time",65},{"decay",1.4f},{"predelay",12},{"scatter",100},{"width",110},{"lowShelfDb",-5},{"highShelfDb",-3},{"mix",100}}},
        {"Utility","Dry Slap Starter",{{"time",85},{"decay",0.3f},{"scatter",0},{"diffusion",0},{"phase",0},{"tap",0},{"automatic",0},{"predelay",0},{"width",100},{"mix",14}}}};
    if (type == "ANGState") return {
        {"Vocals","Soft Landing",{{"amount",64},{"speed",105},{"transient",92},{"separation",70},{"phase",12}}},
        {"Vocals","Pop Center",{{"speed",18},{"amount",94},{"separation",55},{"transient",76},{"phase",30}}},
        {"Vocals","Breath Close",{{"speed",55},{"separation",90},{"transient",95},{"phase",8},{"preserve",100}}},
        {"Harmony","Minor Hook",{{"root1",9},{"scale1",2},{"speed",11},{"transient",45},{"separation",40}}},
        {"Harmony","Gospel Lift",{{"scale1",4},{"scale2",4},{"scale3",5},{"scale4",4},{"speed",48},{"highMorph",1}}},
        {"Harmony","Modal Turn",{{"root1",2},{"scale1",6},{"root2",7},{"scale2",7},{"root3",0},{"scale3",1},{"root4",9},{"scale4",3}}},
        {"Showcase","Glass Ceiling",{{"speed",4},{"high",67},{"highMorph",4},{"low",51},{"lowMorph",-2},{"separation",35}}},
        {"Showcase","Round the Edges",{{"low",54},{"lowMorph",2},{"high",68},{"highMorph",-3},{"amount",80},{"speed",60}}},
        {"Showcase","Step Machine",{{"scale1",5},{"speed",1},{"preserve",15},{"transient",8},{"phase",0},{"separation",12}}},
        {"Showcase","Attack Focus",{{"speed",26},{"phase",78},{"transient",100},{"separation",68},{"preserve",85}}},
        {"Utility","Chromatic Start",{{"speed",40},{"phase",0},{"transient",85}}},
        {"Utility","Morph Only",{{"amount",0},{"phase",0},{"lowMorph",1},{"highMorph",-1}}}};
    return {};
}
}
