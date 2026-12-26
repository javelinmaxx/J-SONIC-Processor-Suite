#pragma once
#include "MagneticControls.h"
#include "ThreeWaySwitch.h"
#include "PresetStrip.h"
#include "EditorDimming.h"
#include "PluginGpuRenderer.h"
#include "EditorTooltips.h"
#include "CollapsiblePanel.h"
#include "StagePluginStyle.h"

// Two rows of linked controls. The effect supplies parameter definitions,
// sample processing, panel captions and the additional mode button.
template<class Effect>
class CompactEffect final : public juce::AudioProcessor
{
    using State = juce::AudioProcessorValueTreeState;
    static constexpr auto count = std::size (Effect::controls);
    static constexpr int designWidth = Effect::selectableType ? 572 : 484;
    static State::ParameterLayout layout()
    {
        State::ParameterLayout result;
        for (const auto& c : Effect::controls) ren::add (result,c);
        if constexpr (Effect::selectableType)
            result.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID {Effect::option,1},
                "Tape Type",juce::StringArray {"Normal","Chrome","Metal"},0));
        else
            result.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID {Effect::option,1},Effect::option,false));
        result.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID {"bypass",1},"bypass",false));
        return result;
    }
    static BusesProperties buses()
    {
        BusesProperties b;
        b = b.withInput ("Input",juce::AudioChannelSet::stereo(),true)
         .withOutput ("Output",juce::AudioChannelSet::stereo(),true);
        if constexpr (Effect::external) b = b.withInput ("Sidechain",juce::AudioChannelSet::stereo(),false);
        return b;
    }
public:
    State parameters {*this,nullptr,Effect::state,layout()};
    CompactEffect() : AudioProcessor (buses())
    {
        for (size_t i=0; i<values.size(); ++i)
            values[i] = parameters.getRawParameterValue (Effect::controls[i].id);
    }
    void prepareToPlay (double rate,int) override
    {
        rate = std::isfinite(rate) && rate>=8000 && rate<=384000 ? rate : 48000;
        engine.prepare (rate);
        setLatencySamples (engine.latency);
        for (size_t i=0;i<values.size();++i)
        {
            smooth[i].reset (rate,.015);
            smooth[i].setCurrentAndTargetValue (values[i]->load());
        }
        bypass.reset (rate,.01);
        option.reset (rate,.01);
        bypass.setCurrentAndTargetValue (parameters.getRawParameterValue ("bypass")->load());
        option.setCurrentAndTargetValue (parameters.getRawParameterValue (Effect::option)->load());
    }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& b) const override
    {
        const auto main = b.getMainOutputChannelSet();
        if (main != b.getMainInputChannelSet() || (main.size()!=1 && main.size()!=2)) return false;
        if constexpr (Effect::external) return b.getChannelSet (true,1).size()<=2;
        return true;
    }
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;
    void processBlock (juce::AudioBuffer<float>& b,juce::MidiBuffer&) override { render (b,false); }
    void processBlockBypassed (juce::AudioBuffer<float>& b,juce::MidiBuffer&) override { render (b,true); }
    juce::AudioProcessorParameter* getBypassParameter() const override { return parameters.getParameter ("bypass"); }
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return .25; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int,const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& data) override
    {
        if (auto xml=parameters.copyState().createXml()) copyXmlToBinary (*xml,data);
    }
    void setStateInformation (const void* data,int size) override
    {
        if (auto xml=getXmlFromBinary (data,size))
            if (xml->hasTagName (parameters.state.getType())) parameters.replaceState (migrateControls (juce::ValueTree::fromXml (*xml)));
    }
private:
    Effect engine;
    std::array<std::atomic<float>*,count> values {};
    std::array<juce::SmoothedValue<float>,count> smooth;
    juce::SmoothedValue<float> bypass, option;
    void render (juce::AudioBuffer<float>& b,bool host)
    {
        juce::ScopedNoDenormals guard;
        const int channels = std::min (b.getNumChannels(),getMainBusNumOutputChannels());
        if (!channels) return;
        const int side = Effect::external ? std::min (getChannelCountOfBus (true,1),b.getNumChannels()-channels) : 0;
        for (size_t i=0;i<values.size();++i) smooth[i].setTargetValue (values[i]->load());
        bypass.setTargetValue (host ? 1.f : parameters.getRawParameterValue ("bypass")->load());
        option.setTargetValue (parameters.getRawParameterValue (Effect::option)->load());
        for (int n=0;n<b.getNumSamples();++n)
        {
            std::array<float,count> settings;
            for (size_t i=0;i<values.size();++i) settings[i]=smooth[i].getNextValue();
            std::array<float,2> audio {}, key {};
            auto read = [&] (int ch)
            {
                const float x=b.getSample (ch,n);
                return std::isfinite(x) ? std::clamp (x,-32.f,32.f) : 0.f;
            };
            for (int c=0;c<2;++c)
            {
                audio[size_t(c)]=read (c%channels);
                key[size_t(c)]=side ? read (channels+c%side) : audio[size_t(c)];
            }
            engine.tick (audio,key,settings,option.getNextValue(),bypass.getNextValue());
            for (int c=0;c<channels;++c) b.setSample (c,n,audio[size_t(c)]);
        }
    }
    class Editor final : public juce::AudioProcessorEditor
    {
        StageLookAndFeel look;
        juce::TooltipWindow tips {this};
        suitePresets::Strip strip;
        editorTooltips::TitleHint title {JucePlugin_VersionString};
        StageBypassButton bypassButton;
        struct TypeTheme
        {
            juce::Colour control=stageStyle::amber, secondary=stageStyle::foreground, switchSurface=stageStyle::inset;
        };
        ThreeWaySwitch<TypeTheme> type {"TAPE TYPE",{"Normal","Chrome","Metal"}};
        CollapsiblePanel folding;
        std::unique_ptr<State::SliderAttachment> typeLink;
        juce::TextButton mode {Effect::option};
        std::array<juce::Slider,count> knobs;
        std::array<juce::Label,count> labels;
        std::array<std::unique_ptr<State::SliderAttachment>,count> links;
        std::unique_ptr<State::ButtonAttachment> modeLink, bypassLink;
        pluginGpu::Renderer gpu;
        editorDimming::Overlay dimmer;
    public:
        explicit Editor (CompactEffect& p) : AudioProcessorEditor (&p)
        {
            setLookAndFeel (&look);
            strip.attach (p.parameters);
            addAndMakeVisible (strip);
            addAndMakeVisible (title);
            addAndMakeVisible (bypassButton);
            bypassButton.setTooltip ("Bypasses processing with latency compensation.");
            bypassLink=std::make_unique<State::ButtonAttachment> (p.parameters,"bypass",bypassButton);
            if constexpr (!Effect::selectableType)
            {
                mode.setClickingTogglesState (true);
                mode.setTooltip (Effect::hint);
                mode.setColour (juce::TextButton::buttonOnColourId,stageStyle::amber);
                addAndMakeVisible (mode);
                modeLink=std::make_unique<State::ButtonAttachment> (p.parameters,Effect::option,mode);
            }
            for (size_t i=0;i<knobs.size();++i)
            {
                const auto& spec=Effect::controls[i];
                auto& knob=knobs[i];
                knob.setName (spec.name);
                knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                knob.setTextBoxStyle (juce::Slider::TextBoxBelow,false,76,18);
                knob.setColour (juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
                knob.setTextValueSuffix (" "+juce::String(spec.unit));
                labels[i].setText (juce::String(spec.name).toUpperCase(),juce::dontSendNotification);
                labels[i].setJustificationType (juce::Justification::centred);
                labels[i].setFont (juce::FontOptions (10.f));
                addAndMakeVisible (labels[i]);
                addAndMakeVisible (knob);
                links[i]=std::make_unique<State::SliderAttachment> (p.parameters,spec.id,knob);
                knob.setDoubleClickReturnValue (true,spec.initial);
                editorTooltips::setHint (knob,labels[i],spec.hint);
            }
            if constexpr (Effect::selectableType)
            {
                type.setName ("Tape Type");
                type.setTooltip (Effect::hint);
                addAndMakeVisible (type);
                typeLink=std::make_unique<State::SliderAttachment> (p.parameters,Effect::option,type);
            }
            folding.enable (*this, p.parameters, designWidth,396,
            {
                { Effect::first, {16,82,designWidth-32,144}, 315, 10 },
                { Effect::second, {16,236,designWidth-32,144}, 0, 10, true }
            });
            gpu.attach (*this);
            dimmer.attach (*this,p.parameters,&bypassButton);
        }
        ~Editor() override { gpu.detach(); setLookAndFeel (nullptr); }
        void resized() override
        {
            const auto scale=folding.scale();
            title.layoutHeading (JucePlugin_Name,16,designWidth-122);
            title.setTransform (scale);
            auto place=[&] (juce::Component& item,int x,int y,int w,int h)
            { item.setBounds (x,y,w,h); item.setTransform (scale); };
            place (bypassButton,designWidth-98,10,82,28);
            place (strip,16,52,designWidth-32,suitePresets::Strip::barHeight);
            if constexpr (Effect::selectableType) place (type,466,273,80,96);
            else place (mode,358,91,94,22);
            for (int i=0;i<int(count);++i)
            {
                const int x=i==10 ? 466 : 26+88*(i%5), y=i==10 ? 119 : 119+154*(i/5);
                place (labels[size_t(i)],x,y,80,16);
                place (knobs[size_t(i)],x,y+17,80,80);
            }
            folding.layout();
        }
        void paint (juce::Graphics& g) override
        {
            g.fillAll (stageStyle::background);
            folding.paint (g, [&] { paintContent (g); });
        }

        void paintContent (juce::Graphics& g)
        {
            title.drawHeading (g,stageStyle::secondary,stageStyle::foreground);
            for (int row=0;row<2;++row)
            {
                stageStyle::drawPanel (g,{16,82.f+154*row,designWidth-32.f,144},juce::Colour(Effect::colour));
                g.setColour (stageStyle::foreground);
                g.setFont (juce::FontOptions (13.f).withStyle ("bold"));
                g.drawText (row ? Effect::second : Effect::first,30,92+154*row,300,20,juce::Justification::centredLeft);
            }
        }
    };
public:
    juce::AudioProcessorEditor* createEditor() override { return new Editor (*this); }
};
