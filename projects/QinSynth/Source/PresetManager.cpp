#include "PresetManager.h"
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
    {"Cloud Choir","Pad","Mist"}, {"Rain Stick","Perc","Mist"}, {"Deep Space","SFX","Mist"}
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
            break;
        case 3: // Wide Pulse
            set("osc1WaveX",100); set("osc1Duty",35); set("osc1Unison",5);
            set("osc1Detune",12); set("osc1Spread",90);
            set("osc2Level",35); set("osc2WaveX",100); set("osc2Duty",65);
            set("osc2Fine",-7); set("verbMix",20);
            break;
        case 4: // Soft Bass
            set("osc1Octave",-1); set("osc1Duty",55);
            set("filterType",1); set("filterCutoff",500); set("filterResonance",35);
            set("ampDecay",.35f); set("ampSustain",65); set("release",.2f);
            set("verbMix",0);
            break;
        case 5:
            set("filterType",3); set("filterCutoff",700); set("filterEnvAmount",12);
            set("fltDecay",135); set("ampDecay",.46f); set("ampSustain",0); set("release",.32f);
            break;
        case 6:
            set("osc1WaveY",100); set("osc1Octave",1); set("osc1Retrig",1);
            set("attack",.001f); set("ampDecay",.09f); set("ampSustain",0); set("verbMix",8);
            break;
        case 7:
            set("noise",1); set("noiseLevel",48); set("osc1Level",12); set("filterType",4);
            set("filterCutoff",130); set("filterEnvAmount",22); set("fltAttack",1800);
            set("filterResonance",62); set("attack",.6f); set("release",1.8f); set("verbMix",42);
            break;
        case 8:
            set("osc1Unison",4); set("osc1Spread",75); set("osc1Detune",16); set("voiceCount",1);
            set("drive",32); set("driveMix",40); set("time",320); set("scatter",15);
            break;
        case 9:
            set("osc1WaveX",100); set("osc1Duty",24); set("ampSustain",0); set("ampDecay",.23f);
            set("verbSync",1); set("scatter",0); set("verbMix",32); set("decay",1.8f);
            break;
        case 10:
            set("osc1WaveX",100); set("osc1WaveY",100); set("osc2Octave",1); set("osc2WaveY",100);
            set("osc1FmSource",2); set("osc1FmAmount",14); set("ampDecay",1.1f); set("ampSustain",24);
            break;
        case 11:
            set("osc1Unison",6); set("osc1Spread",100); set("osc1Detune",18); set("attack",.55f);
            set("filterType",3); set("filterCutoff",1800); set("release",1.8f); set("verbMix",39);
            break;
        case 12:
            set("noise",1); set("noiseHpf",5700); set("noiseLevel",65); set("osc1Level",0);
            set("attack",.001f); set("ampDecay",.105f); set("ampSustain",0); set("verbMix",4);
            break;
        case 13:
            set("osc1FmSource",4); set("osc1FmAmount",50); set("noise",1); set("noiseLevel",20);
            set("filterType",2); set("filterCutoff",8500); set("filterEnvAmount",-21);
            set("fltAttack",1200); set("filterResonance",70); set("time",84); set("verbMix",45);
            break;
        case 14:
            set("osc1WaveX",100); set("osc1Duty",42); set("filterType",3); set("filterCutoff",2400);
            set("noise",1); set("noiseLevel",5); set("attack",.075f); set("voiceCount",1);
            break;
        case 15:
            set("osc1WaveY",100); set("osc1Octave",1); set("osc2Level",20); set("osc2Octave",2);
            set("ampDecay",.32f); set("ampSustain",0); set("verbMix",38); set("decay",4);
            break;
        case 16:
            set("osc1WaveY",100); set("osc1WaveX",40); set("filterType",4); set("filterCutoff",1350);
            set("filterKeyFollow",65); set("ampDecay",1.6f); set("ampSustain",14); set("release",.52f);
            break;
        case 17:
            set("osc1WaveY",100); set("osc1Unison",5); set("osc1Spread",92); set("osc2Level",26);
            set("osc2Octave",1); set("osc2Fine",3); set("attack",2.3f); set("release",3.8f);
            set("verbMix",51); set("decay",7); set("scatter",100);
            break;
        case 18:
            set("noise",1); set("noiseStyle",2); set("noiseLevel",68); set("noiseHpf",1700);
            set("osc1Level",0); set("ampDecay",.62f); set("ampSustain",0); set("verbMix",26);
            break;
        case 19:
            set("osc1Octave",-2); set("osc1Unison",3); set("osc1Detune",27); set("osc1Spread",95);
            set("filterType",4); set("filterCutoff",110); set("filterEnvAmount",13); set("fltAttack",3000);
            set("attack",.8f); set("release",3); set("verbMix",64); set("decay",10);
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
    auto xml=state.createXml();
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
