#include "../../Shared/PresetStrip.h"
#include "PresetManager.h"
#include "ModulationTargets.h"
#include "PluginProcessor.h"
#include <algorithm>
#include <array>

namespace
{
struct Factory { const char* name; const char* category; const char* bank; };
constexpr std::array<Factory,QinPresetManager::factoryPresetCount> factory {{
    {"Init","Utility","Origins"}, {"Glass Keys","Keys","Origins"}, {"Warm Pad","Pad","Origins"},
    {"Wide Pulse","Lead","Origins"}, {"Soft Bass","Bass","Origins"},
    {"Copper String","Pluck","Origins"}, {"Wood Block","Perc","Origins"}, {"Updraft","SFX","Origins"},
    {"Neon Wire","Lead","Current"}, {"Relay","Pluck","Current"}, {"Phase Piano","Keys","Current"},
    {"Afterimage","Pad","Current"}, {"Chrome Hat","Perc","Current"}, {"Radio Sweep","SFX","Current"},
    {"Reed","Lead","Mist"}, {"Dewdrop","Pluck","Mist"}, {"Felt","Keys","Mist"},
    {"Cloud Choir","Pad","Mist"}, {"Rain Stick","Perc","Mist"}, {"Deep Space","SFX","Mist"},
    {"Cross Current","Lead","Prism"}, {"Wire Harp","Pluck","Prism"},
    {"Chime Stack","Keys","Prism"}, {"Tidal Choir","Pad","Prism"},
    {"Paper Drum","Perc","Prism"}, {"Orbital Echo","SFX","Prism"},
    {"Dry Saw","Utility","Origins"}, {"Pure Sine","Utility","Origins"}
}};
const juce::Identifier pathProperty {"qinPresetPath"};
const juce::Identifier nameProperty {"qinPresetName"};
const juce::Identifier kindProperty {"qinPresetKind"};
const juce::Identifier idProperty {"id"};
const juce::Identifier valueProperty {"value"};

void setParameter(juce::ValueTree& state,const char* id,float value)
{
    if(auto child=state.getChildWithProperty(idProperty,id);child.isValid())
        child.setProperty(valueProperty,value,nullptr);
}

void setFactoryValues(juce::ValueTree& state,int index)
{
    const auto set=[&state](const char* id,float value) { setParameter(state,id,value); };
    switch(index)
    {
        case 0: // A bright attack opens into a softer saw/triangle sustain.
            set("osc1WaveY",38); set("filterType",3); set("filterCutoff",2400);
            set("filterEnvAmount",8); set("fltDecay",470);
            set("filterResonance",16); set("keyPan",32);
            set("time",145); set("scatter",87); set("verbMix",17); set("decay",2.3f);
            break;
        case 1: // Glass Keys
            set("osc1WaveX",100); set("osc1WaveY",100);
            set("osc2Level",35); set("osc2WaveY",100); set("osc2Fine",7);
            set("attack",.003f); set("ampDecay",.5f); set("ampSustain",30);
            set("release",1.f); set("filterType",4); set("filterCutoff",9000);
            set("driveMix",0); set("verbMix",20);
            break;
        case 2: // Warm Pad
            set("osc1WaveY",100); set("osc1Unison",3); set("osc1Detune",8);
            set("osc1Spread",65); set("osc2Level",45); set("osc2WaveX",100);
            set("osc2WaveY",100); set("osc2Fine",-8);
            set("attack",1.5f); set("release",2.5f);
            set("filterType",4); set("filterCutoff",2800); set("verbMix",35);
            set("polyLegato",1); set("legatoMode",0); set("slideTime",210);
            set("slideShape",84); set("ampMerge",22); set("filterMerge",25);
            set("driveMode",0); set("drive",12); set("driveMix",24);
            set("driveLowCut",110); set("drivePostHighCut",8200);
            break;
        case 3: // Wide Pulse
            set("osc1WaveX",100); set("osc1Duty",35); set("osc1Unison",5);
            set("osc1Detune",12); set("osc1Spread",90);
            set("osc2Level",35); set("osc2WaveX",100); set("osc2Duty",65);
            set("osc2Fine",-7); set("verbMix",20);
            set("voiceCount",6); set("polyLegato",1); set("legatoMode",2);
            set("slideTime",88); set("slideShape",35); set("driveMode",1);
            set("drive",25); set("driveMix",43); set("driveLowCut",145);
            set("drivePostHighCut",10400);
            break;
        case 4: // Soft Bass
            set("osc1Octave",-1); set("osc1Duty",55);
            set("filterType",1); set("filterCutoff",500); set("filterResonance",35);
            set("ampDecay",.35f); set("ampSustain",65); set("release",.2f);
            set("verbMix",0);
            set("driveMode",0); set("drive",31); set("driveMix",36);
            set("driveHighCut",4800); set("transformer",1); set("output",-2);
            break;
        case 5:
            set("filterType",3); set("filterCutoff",700); set("filterEnvAmount",12);
            set("fltDecay",135); set("ampDecay",.46f); set("ampSustain",0); set("release",.32f);
            set("driveMode",2); set("drive",17); set("driveMix",32);
            set("driveLowCut",185); set("drivePostHighCut",7800); set("osc1Retrig",1);
            break;
        case 6:
            set("osc1WaveY",100); set("osc1Octave",1); set("osc1Retrig",1);
            set("attack",.001f); set("ampDecay",.09f); set("ampSustain",0); set("verbMix",8);
            set("driveMode",3); set("drive",22); set("driveMix",26);
            set("driveHighCut",6200); set("osc1PhaseStart",10);
            break;
        case 7:
            set("noise",1); set("noiseLevel",48); set("osc1Level",12); set("filterType",4);
            set("filterCutoff",130); set("filterEnvAmount",22); set("fltAttack",1800);
            set("filterResonance",62); set("attack",.6f); set("release",1.8f); set("verbMix",42);
            break;
        case 8:
            set("osc1Unison",4); set("osc1Spread",75); set("osc1Detune",16); set("voiceCount",1);
            set("drive",32); set("driveMix",40); set("time",320); set("scatter",15);
            set("driveMode",1); set("driveLowCut",120); set("drivePostLowCut",65);
            set("drivePostHighCut",9700); set("slideTime",95); set("slideShape",72);
            break;
        case 9:
            set("osc1WaveX",100); set("osc1Duty",24); set("ampSustain",0); set("ampDecay",.23f);
            set("verbSync",1); set("scatter",0); set("verbMix",32); set("decay",1.8f);
            set("driveMode",2); set("drive",35); set("driveMix",44);
            set("driveLowCut",190); set("drivePostHighCut",7100); set("verbNote",12);
            break;
        case 10:
            set("osc1WaveX",100); set("osc1WaveY",100); set("osc2Octave",1); set("osc2WaveY",100);
            set("osc1FmSource",2); set("osc1FmAmount",14); set("ampDecay",1.1f); set("ampSustain",24);
            set("driveMode",0); set("drive",19); set("driveMix",30);
            set("driveLowCut",95); set("transformer",1); set("keyPan",78);
            break;
        case 11:
            set("osc1Unison",6); set("osc1Spread",100); set("osc1Detune",18); set("attack",.55f);
            set("filterType",3); set("filterCutoff",1800); set("release",1.8f); set("verbMix",39);
            set("polyLegato",1); set("legatoMode",1); set("slideTime",385);
            set("slideShape",95); set("voiceCount",8); set("driveMode",3);
            set("drive",26); set("driveMix",22); set("drivePostHighCut",6300);
            break;
        case 12:
            set("noise",1); set("noiseHpf",5700); set("noiseLevel",65); set("osc1Level",0);
            set("attack",.001f); set("ampDecay",.105f); set("ampSustain",0); set("verbMix",4);
            break;
        case 13:
            set("osc1FmSource",4); set("osc1FmAmount",50); set("noise",1); set("noiseLevel",20);
            set("filterType",2); set("filterCutoff",8500); set("filterEnvAmount",-21);
            set("fltAttack",1200); set("filterResonance",70); set("time",84); set("verbMix",45);
            set("driveMode",3); set("drive",44); set("driveMix",37);
            set("driveLowCut",450); set("drivePostHighCut",5200);
            break;
        case 14:
            set("osc1WaveX",100); set("osc1Duty",42); set("filterType",3); set("filterCutoff",2400);
            set("noise",1); set("noiseLevel",5); set("attack",.075f); set("voiceCount",1);
            set("driveMode",1); set("drive",21); set("driveMix",33);
            set("driveHighCut",5500); set("slideShape",18); set("slideTime",125);
            break;
        case 15:
            set("osc1WaveY",100); set("osc1Octave",1); set("osc2Level",20); set("osc2Octave",2);
            set("ampDecay",.32f); set("ampSustain",0); set("verbMix",38); set("decay",4);
            break;
        case 16:
            set("osc1WaveY",100); set("osc1WaveX",40); set("filterType",4); set("filterCutoff",1350);
            set("filterKeyFollow",65); set("ampDecay",1.6f); set("ampSustain",14); set("release",.52f);
            set("driveMode",0); set("drive",14); set("driveMix",22);
            set("transformer",1); set("keyPan",85);
            break;
        case 17:
            set("osc1WaveY",100); set("osc1Unison",5); set("osc1Spread",92); set("osc2Level",26);
            set("osc2Octave",1); set("osc2Fine",3); set("attack",2.3f); set("release",3.8f);
            set("verbMix",51); set("decay",7); set("scatter",100);
            set("polyLegato",1); set("legatoMode",3); set("slideTime",520);
            set("slideShape",66); set("fltMerge",30); set("phaseMotion",82);
            set("tapMotion",68);
            break;
        case 18:
            set("noise",1); set("noiseStyle",2); set("noiseLevel",68); set("noiseHpf",1700);
            set("osc1Level",0); set("ampDecay",.62f); set("ampSustain",0); set("verbMix",26);
            break;
        case 19:
            set("osc1Octave",-2); set("osc1Unison",3); set("osc1Detune",27); set("osc1Spread",95);
            set("filterType",4); set("filterCutoff",110); set("filterEnvAmount",13); set("fltAttack",3000);
            set("attack",.8f); set("release",3); set("verbMix",64); set("decay",10);
            set("polyLegato",1); set("legatoMode",0); set("slideTime",870);
            set("slideShape",12); set("voiceCount",5); set("driveMode",2);
            set("drive",32); set("driveMix",35); set("drivePostHighCut",2600);
            break;
        case 20: // Cross Current: crossing glides and a moving pulse shape.
            set("voiceCount",3); set("polyLegato",1); set("legatoMode",1);
            set("slideTime",155); set("slideShape",94); set("osc1WaveX",95); set("osc1Duty",28);
            set("modTarget",qin::modTargetIndex("osc1WaveX")); set("modDepth",-65);
            set("modDecay",.38f); set("filterType",1); set("filterCutoff",3500);
            set("filterResonance",33); set("driveMode",3); set("drive",22); set("driveMix",24);
            set("driveLowCut",330); set("drivePostHighCut",6900); set("output",-3);
            break;
        case 21: // Wire Harp: a brief noise FM strike above a pitched string.
            set("noise",1); set("noiseStyle",1); set("noiseHpf",2100); set("noiseLevel",9);
            set("osc1WaveY",100); set("osc1FmSource",4); set("osc1FmAmount",1);
            set("modTarget",qin::modTargetIndex("osc1FmAmount")); set("modDepth",18);
            set("modAttack",.001f); set("modDecay",.046f); set("attack",.002f);
            set("ampDecay",.86f); set("ampSustain",0); set("release",.42f);
            set("keyPan",-70); set("verbMix",23); set("scatter",88);
            break;
        case 22: // Chime Stack: 3 -> 2 -> 1 FM with a fading upper partial.
            set("osc1WaveX",100); set("osc1WaveY",100); set("osc1FmSource",2);
            set("osc2WaveX",100); set("osc2WaveY",100); set("osc2Octave",1); set("osc2Level",19);
            set("osc3WaveX",100); set("osc3WaveY",100); set("osc3Octave",2); set("osc3Level",9);
            set("osc3Fine",9); set("osc2FmSource",3); set("osc2FmAmount",13); set("osc1FmAmount",4);
            set("modTarget",qin::modTargetIndex("osc1FmAmount")); set("modDepth",27);
            set("modDecay",.68f); set("ampDecay",2); set("ampSustain",16); set("release",.8f);
            set("keyPan",72); set("transformer",1); set("output",-4);
            break;
        case 23: // Tidal Choir: shared filter breathing over wide, edge-weighted unison.
            set("osc1Unison",5); set("osc1Detune",13); set("osc1DetuneShape",82);
            set("osc1Spread",97); set("osc2WaveY",100); set("osc2Level",24); set("osc2Octave",-1);
            set("attack",.74f); set("release",2.4f); set("filterType",2); set("filterCutoff",860);
            set("filterMerge",85); set("fltMerge",100); set("fltAttack",1550); set("fltDecay",2900);
            set("filterEnvAmount",8); set("polyLegato",1); set("legatoMode",0); set("slideTime",310);
            set("phaseMotion",90); set("verbMix",39); set("decay",6); set("output",-4);
            break;
        case 24: // Paper Drum: velvet noise over a short retriggered sine.
            set("osc1WaveX",100); set("osc1WaveY",100); set("osc1Octave",-2); set("osc1Retrig",1);
            set("noise",1); set("noiseStyle",2); set("noiseLevel",55); set("noiseHpf",720);
            set("attack",.001f); set("ampDecay",.21f); set("ampSustain",0); set("release",.12f);
            set("modTarget",qin::modTargetIndex("osc1Fine")); set("modDepth",44);
            set("modAttack",.001f); set("modDecay",.055f); set("driveMode",2); set("drive",28);
            set("driveMix",35); set("verbMix",9); set("output",-4);
            break;
        case 25: // Orbital Echo: sparse repeats scatter on each new note.
            set("osc1WaveY",86); set("osc1FmSource",1); set("osc1FmAmount",12);
            set("ampDecay",.45f); set("ampSustain",0); set("release",.6f);
            set("verbSync",1); set("verbNote",12); set("verbMix",58); set("decay",5);
            set("scatter",9); set("modTarget",qin::modTargetIndex("scatter")); set("modDepth",74);
            set("modAttack",.11f); set("modDecay",1.4f); set("tapMotion",96); set("phaseMotion",92);
            set("output",-4);
            break;
        case 27: // Pure Sine
            set("osc1WaveX",100); set("osc1WaveY",100);
            [[fallthrough]];
        case 26: // Dry Saw
            set("driveMix",0); set("verbMix",0); set("keyPan",0); set("osc1Retrig",1);
            break;
        default: break;
    }
}
}

QinPresetManager::QinPresetManager(QinSynthProcessor& owner,juce::File location)
    : processor(owner),directory(std::move(location)) {}

juce::File QinPresetManager::defaultDirectory()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("J-Sonic").getChildFile("Qin Synth").getChildFile("Presets");
}

juce::StringArray QinPresetManager::categories() const
{
    juce::StringArray result;
    if(directory.findChildFiles(juce::File::findDirectories,false).isEmpty())
        for(auto name:{"Lead","Pluck","Keys","Pad","Perc","SFX"})
            directory.getChildFile(name).createDirectory();
    for(auto file:directory.findChildFiles(juce::File::findDirectories,false))
        if(!file.isSymbolicLink()) result.add(file.getFileName());
    result.sort(true);
    return result;
}

std::vector<QinPresetManager::Entry> QinPresetManager::entries() const
{
    std::vector<Entry> result;
    for(const auto& sound:factory)
        result.push_back({sound.name,int(result.size()),{},sound.category,"Factory",sound.bank});
    for(const auto& file:directory.findChildFiles(juce::File::findFiles,true,"*.qinpreset",juce::File::FollowSymlinks::no))
    {
        if(file.isSymbolicLink()) continue;
        auto parts=juce::StringArray::fromTokens(file.getRelativePathFrom(directory).replaceCharacter('\\','/'),"/","");
        parts.remove(parts.size()-1);
        result.push_back({file.getFileNameWithoutExtension(),-1,file,
                          parts.size()>0 ? parts[0] : "Unsorted",parts.size()>1 ? parts[1] : "User",
                          parts.size()>2 ? parts.joinIntoString("/",2) : "Personal"});
    }
    std::sort(result.begin()+factory.size(),result.end(),[](const Entry& a,const Entry& b)
    { return a.file.getFullPathName().compareIgnoreCase(b.file.getFullPathName())<0; });
    return result;
}

juce::String QinPresetManager::currentName() const
{
    const auto name=processor.parameters.copyState().getProperty(nameProperty).toString();
    return name.isEmpty() ? "Custom" : name;
}

bool QinPresetManager::currentIsUser() const
{
    return processor.parameters.copyState().getProperty(kindProperty).toString()=="user";
}

int QinPresetManager::currentIndex(const std::vector<Entry>& list) const
{
    const auto state=processor.parameters.copyState();
    const auto name=state.getProperty(nameProperty).toString();
    const auto kind=state.getProperty(kindProperty).toString();
    for(size_t index=0;index<list.size();++index)
        if(list[index].isFactory()==(kind=="factory")
           && list[index].name==name && (list[index].isFactory() ||
              list[index].file.getRelativePathFrom(directory).replaceCharacter('\\','/')==
                  state.getProperty(pathProperty,name+".qinpreset").toString())) return int(index);
    return -1;
}

bool QinPresetManager::load(const Entry& entry)
{
    if(entry.isFactory())
    {
        if(entry.factoryIndex>=int(factory.size())) return false;
        auto state=processor.parameters.copyState();
        for(auto child:state)
            if(auto* parameter=processor.parameters.getParameter(child.getProperty(idProperty).toString()))
                child.setProperty(valueProperty,parameter->convertFrom0to1(parameter->getDefaultValue()),nullptr);
        setFactoryValues(state,entry.factoryIndex);
        state.setProperty(nameProperty,factory[size_t(entry.factoryIndex)].name,nullptr);
        state.setProperty(kindProperty,"factory",nullptr);
        state.removeProperty(pathProperty,nullptr);
        processor.parameters.replaceState(state);
        return true;
    }
    if(!entry.file.existsAsFile() || entry.file.getSize()>1024*1024) return false;
    auto xml=juce::XmlDocument::parse(entry.file);
    if(xml==nullptr || !xml->hasTagName(processor.parameters.state.getType())) return false;
    auto state=juce::ValueTree::fromXml(*xml);
    if(!state.isValid() || !state.getChildWithProperty(idProperty,"osc1Level").isValid()) return false;
    state.setProperty(nameProperty,entry.name,nullptr);
    qin::restoreKeyboardDivision(state);
    suitePresets::preserveComparison(state,processor.parameters.copyState());
    const bool local=entry.file.isAChildOf(directory);
    state.setProperty(kindProperty,local ? "user" : "external",nullptr);
    state.setProperty(pathProperty,local ? entry.file.getRelativePathFrom(directory).replaceCharacter('\\','/') : juce::String(),nullptr);
    processor.parameters.replaceState(state);
    return true;
}

bool QinPresetManager::saveAs(juce::String name,bool overwrite,juce::String category,
                              juce::String series,juce::String bank)
{
    auto parent=directory;
    if(!overwrite && (category.isNotEmpty() || series.isNotEmpty() || bank.isNotEmpty())
       && (category.isEmpty() || series.isEmpty() || bank.isEmpty())) return false;
    if(overwrite)
    {
        const auto list=entries();
        const auto index=currentIndex(list);
        if(!currentIsUser() || index<0 || name!=currentName()) return false;
        parent=list[size_t(index)].file.getParentDirectory();
    }
    else
    {
        for(const auto& part:{category,series,bank})
        {
            if(part.isEmpty()) continue;
            if(part=="." || part==".." || part!=juce::File::createLegalFileName(part)
               || part.containsAnyOf("/\\:") || part!=part.trim()) return false;
            parent=parent.getChildFile(part);
            if(parent.isSymbolicLink()) return false;
        }
    }
    name=juce::File::createLegalFileName(name.trim());
    if(name.isEmpty() || name=="." || name==".." || name.containsAnyOf("/\\:")) return false;
    if(parent.createDirectory().failed()) return false;
    const auto file=parent.getChildFile(name+".qinpreset");
    if(file.isSymbolicLink() || (file.existsAsFile() && !overwrite)) return false;
    auto state=processor.parameters.copyState();
    state.setProperty(nameProperty,name,nullptr);
    state.setProperty(kindProperty,"user",nullptr);
    state.setProperty(pathProperty,file.getRelativePathFrom(directory).replaceCharacter('\\','/'),nullptr);
    auto exported=state.createCopy();
    suitePresets::stripComparison(exported);
    auto xml=exported.createXml();
    if(xml==nullptr || !file.replaceWithText(xml->toString())) return false;
    processor.parameters.replaceState(state);
    return true;
}

bool QinPresetManager::deleteCurrentUser()
{
    if(!currentIsUser()) return false;
    const auto list=entries();
    const auto index=currentIndex(list);
    if(index<0 || !list[size_t(index)].file.deleteFile()) return false;
    auto state=processor.parameters.copyState();
    state.setProperty(nameProperty,"Custom",nullptr);
    state.setProperty(kindProperty,"custom",nullptr);
    state.removeProperty(pathProperty,nullptr);
    processor.parameters.replaceState(state);
    return true;
}
