#include "PluginEditor.h"
#include "../../EditorScaling.h"

namespace
{
const juce::Colour ink (0xff16263b), blue (0xff136ac3), mint (0xff66efda), slate (0xff52677e);
struct Control { const char* id; const char* label; const char* suffix; const char* hint; };
constexpr Control controls[] {
    {"amount","TUNE"," %","Sets how far voiced notes move toward the active scale."},
    {"speed","RETUNE"," ms","Sets how quickly pitch correction follows a new target."},
    {"separation","HARMONICS"," %","Raise selectivity to tune only narrower, more persistent spectrogram trails and leave noise untouched."},
    {"transient","TRANSIENT"," %","Reduces tuning and morphing at detected attacks."},
    {"phase","PHASE"," %","Aligns phase across transient bands using Xuan's timing analysis."},
    {"preserve","FORMANTS"," %","Keeps the vocal envelope at its original frequencies when pitch changes."},
    {"low","LOW EDGE","","Sets the note below which the low morph fades in."},
    {"lowMorph","LOW MORPH"," st","Shifts the low-register formants over seven semitones below the edge."},
    {"high","HIGH EDGE","","Sets the note above which the high morph fades in."},
    {"highMorph","HIGH MORPH"," st","Shifts the high-register formants over seven semitones above the edge."},
    {"mix","MIX"," %","Blends the tuned vocal with the latency-aligned input."},
    {"output","OUTPUT"," dB","Adjusts the final vocal level."}
};
}

ANGEditor::ANGEditor (ANGProcessor& p) : AudioProcessorEditor (&p), owner (p)
{
    setOpaque (true);
    look.accentColour = blue;
    look.trackColour = juce::Colour (0xffc2d0de);
    look.dialTopColour = juce::Colour (0xfff7fbff);
    look.dialBottomColour = juce::Colour (0xffbccbd9);
    look.markColour = slate;
    look.setColour (juce::PopupMenu::backgroundColourId, ink);
    look.setColour (juce::PopupMenu::textColourId, juce::Colours::white);
    setLookAndFeel (&look);
    strip.attach (p.parameters);
    addAndMakeVisible (strip);
    addAndMakeVisible (title);
    bypass.accentColour = blue;
    bypass.panelColour = ink;
    bypass.setTooltip ("Bypasses ANG while keeping the audio aligned.");
    addAndMakeVisible (bypass);
    bypassLink = std::make_unique<State::ButtonAttachment> (p.parameters,"bypass",bypass);
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& knob = knobs[i];
        const auto& spec = controls[i];
        knob.setName (spec.label);
        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 94, 19);
        knob.setColour (juce::Slider::textBoxTextColourId, ink);
        knob.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        editorTooltips::setHint (knob,spec.hint);
        knob.setTextValueSuffix (spec.suffix);
        addAndMakeVisible (knob);
        knobLinks[i] = std::make_unique<State::SliderAttachment> (p.parameters,spec.id,knob);
        if (i == 6 || i == 8)
        {
            knob.textFromValueFunction = [] (double v) { return ANGProcessor::noteName (juce::roundToInt (v)); };
            knob.setTextBoxIsEditable (false);
            knob.updateText();
        }
    }
    for (size_t i = 0; i < banks.size(); ++i)
    {
        auto& bank = banks[i];
        bank.setButtonText (std::array<const char*,4> {"I","II","III","IV"}[i]);
        bank.setTooltip ("Recall this key and automate Key Bank to follow song sections.");
        bank.setColour (juce::TextButton::buttonColourId,juce::Colour (0xffe4ebf2));
        bank.setColour (juce::TextButton::buttonOnColourId,blue);
        bank.setColour (juce::TextButton::textColourOffId,ink);
        bank.setColour (juce::TextButton::textColourOnId,juce::Colours::white);
        bank.onClick = [this,i]
        {
            auto* parameter = owner.parameters.getParameter ("bank");
            parameter->beginChangeGesture();
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (float (i)));
            parameter->endChangeGesture();
            updateBank();
        };
        addAndMakeVisible (bank);
    }
    for (size_t i = 0; i < choices.size(); ++i)
    {
        auto& box = choices[i];
        box.addItemList (i%2 ? ANGProcessor::scales() : ANGProcessor::roots(),1);
        box.setTooltip (i%2 ? "Choose the scale for this song section." : "Choose the tonic for this song section.");
        box.setColour (juce::ComboBox::backgroundColourId,juce::Colours::white);
        box.setColour (juce::ComboBox::outlineColourId,juce::Colour (0xffb6c8da));
        box.setColour (juce::ComboBox::textColourId,ink);
        box.setColour (juce::ComboBox::arrowColourId,slate);
        addAndMakeVisible (box);
        const auto id = juce::String (i%2 ? "scale" : "root") + juce::String (int (i/2)+1);
        choiceLinks[i] = std::make_unique<State::ComboBoxAttachment> (p.parameters,id,box);
    }
    updateBank();
    editorScaling::enable (*this,width,height);
    gpu.attach (*this);
    dimmer.attach (*this,p.parameters,&bypass);
    startTimerHz (30);
}

void ANGEditor::updateBank()
{
    const auto current = std::clamp (juce::roundToInt (owner.parameters.getRawParameterValue ("bank")->load()),0,3);
    const auto number = juce::String (current+1);
    const auto read = [&] (const char* id)
    {
        return juce::roundToInt (owner.parameters.getRawParameterValue (id+number)->load());
    };
    const int tonic = read ("root"), mode = read ("scale"), target = owner.engine.target.load();
    if (current == selected && tonic == root && mode == scaleIndex && target == targetNote) return;
    selected = current;
    root = tonic;
    scaleIndex = mode;
    targetNote = target;
    for (size_t i = 0; i < banks.size(); ++i)
        banks[i].setToggleState (int (i)==selected,juce::dontSendNotification);
    repaint (editorScaling::repaintArea (*this,width,height,{28,251,616,keyboardHeight}));
}

void ANGEditor::drawKeyboard (juce::Graphics& g)
{
    const auto names = ANGProcessor::roots();
    const auto scales = ANGProcessor::scales();
    g.setColour (ink);
    g.setFont (juce::FontOptions (12.f).withStyle ("bold"));
    g.drawText (names[root]+"  "+scales[scaleIndex],28,252,230,18,juce::Justification::centredLeft);
    const auto guide = [&] (int x, juce::Colour colour, const char* label)
    {
        g.setColour (colour);
        g.fillRoundedRectangle (float (x),257,8,8,2);
        g.setColour (slate);
        g.setFont (juce::FontOptions (10.f).withStyle ("bold"));
        g.drawText (label,x+13,252,67,18,juce::Justification::centredLeft);
    };
    const juce::Colour scaleBlue (0xff9ecfff), targetGreen (0xff46dbbf);
    guide (436,blue,"ROOT");
    guide (500,scaleBlue,"IN SCALE");
    guide (578,targetGreen,"TARGET");

    constexpr float keyWidth = 616.f/42;
    g.setColour (ink);
    g.fillRoundedRectangle (28,272,616,70,4);
    // Six octaves cover the detector range. Draw accidentals last so they
    // overlap the natural keys, keeping both rows of note markers aligned.
    for (const bool black : {false,true})
    {
        int whiteIndex = 0;
        for (int note = 24; note < 96; ++note)
        {
            const bool accidental = juce::MidiMessage::isMidiNoteBlack (note);
            const float centre = 28+(float (whiteIndex)+(accidental ? 0.f : .5f))*keyWidth;
            if (!accidental) ++whiteIndex;
            if (accidental != black) continue;

            const bool tonic = note%12 == root;
            const bool allowed = ang::Engine::nearest (float (note),root,scaleIndex) == note;
            const bool active = note == targetNote && allowed;
            g.setColour (tonic ? blue : allowed ? scaleBlue : slate);
            g.fillRoundedRectangle (centre-2.5f,276,5,5,1.5f);

            const float w = black ? 8.8f : keyWidth-1;
            juce::Rectangle<float> key (centre-w*.5f,285,w,black ? 32.f : 56.f);
            const auto face = black ? ink : juce::Colour (0xfff7faff);
            g.setColour (active ? targetGreen : tonic ? blue : face);
            g.fillRoundedRectangle (key,1.5f);
            if (note%12 == 0)
            {
                g.setColour (tonic && !active ? juce::Colours::white : ink);
                g.setFont (juce::FontOptions (9.f));
                g.drawText (ANGProcessor::noteName (note),key.removeFromBottom (15),juce::Justification::centred);
            }
        }
    }
}

void ANGEditor::timerCallback()
{
    updateBank();
    repaint (editorScaling::repaintArea (*this,width,height,{18,86,636,84}));
}

void ANGEditor::resized()
{
    const auto scale = editorScaling::transform (*this,width,height);
    const auto place = [&] (juce::Component& item,int x,int y,int w,int h)
    {
        item.setBounds (x,y,w,h);
        item.setTransform (scale);
    };
    place (title,18,12,119,32);
    place (bypass,572,11,82,28);
    place (strip,18,54,636,20);
    for (int i = 0; i < 4; ++i)
    {
        const int x = 28+156*i;
        place (banks[size_t (i)],x,198,148,22);
        place (choices[size_t (2*i)],x,224,48,24);
        place (choices[size_t (2*i+1)],x+50,224,98,24);
    }
    for (int i = 0; i < 12; ++i)
        place (knobs[size_t (i)],24+104*(i%6),305+keyboardHeight+130*(i/6),104,78);
}

void ANGEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xffeaf0f6));
    g.addTransform (editorScaling::transform (*this,width,height));
    const auto text = [&] (const juce::String& label,int x,int y,int w,int h,float size,
                          juce::Colour colour, int alignment = juce::Justification::centredLeft)
    {
        g.setColour (colour);
        g.setFont (juce::FontOptions (size).withStyle ("bold"));
        g.drawText (label,x,y,w,h,alignment);
    };
    text ("J-SONIC",18,3,150,12,10,blue);
    text ("ANG",18,13,110,32,28,ink);
    text ("VOCAL TUNER",147,22,190,18,11,slate);
    g.setColour (ink);
    g.fillRoundedRectangle (18,86,636,84,9);
    const float hz = owner.engine.detected.load();
    const int note = owner.engine.target.load();
    text ("INPUT",34,95,108,16,10,mint);
    text ("TARGET",146,95,88,16,10,mint);
    text (hz > 0 ? juce::String (hz,1)+" Hz" : "—",34,111,110,33,19,juce::Colours::white);
    text (note >= 0 ? ANGProcessor::noteName (note) : "—",146,111,70,33,23,juce::Colours::white);
    text (owner.engine.guard > .25f ? "TRANSIENT" : hz > 0 ? "VOICED" : "LISTENING",34,144,144,16,10,mint);
    const float cents = owner.engine.correction.load();
    text ("CORRECTION",232,95,150,16,10,mint);
    text ((cents > 0 ? "+" : "") + juce::String (juce::roundToInt (cents))+" ct",528,95,106,16,11,mint,juce::Justification::centredRight);
    g.setColour (juce::Colours::white.withAlpha (.14f));
    for (int i = 0; i < 3; ++i) g.drawHorizontalLine (116+20*i,232,634);
    juce::Path path;
    bool drawing = false;
    const int index = owner.engine.traceHead.load();
    for (int i = 0; i < 120; ++i)
    {
        const float v = owner.engine.trace[size_t ((index+i)%120)];
        if (v < -900) { drawing = false; continue; }
        const float x = 232+402*float (i)/119, y = 136-20*std::clamp (v/100,-1.f,1.f);
        if (drawing) path.lineTo (x,y); else path.startNewSubPath (x,y);
        drawing = true;
    }
    g.setColour (mint);
    g.strokePath (path,juce::PathStrokeType (1.6f));
    for (const auto& rect : {juce::Rectangle<float> (18,180,636,78+keyboardHeight),{18,268+keyboardHeight,636,120},{18,398+keyboardHeight,636,120}})
    {
        g.setColour (juce::Colours::white);
        g.fillRoundedRectangle (rect,9);
        g.setColour (juce::Colour (0xffcedae6));
        g.drawRoundedRectangle (rect,9,1);
    }
    drawKeyboard (g);
    text ("KEY BANKS",30,181,220,16,10,blue);
    text ("PITCH & ARTICULATION",30,271+keyboardHeight,300,16,10,blue);
    text ("REGISTER MORPH",30,401+keyboardHeight,240,16,10,blue);
    text ("OUTPUT",445,401+keyboardHeight,150,16,10,blue);
    for (int i = 0; i < 12; ++i)
        text (controls[i].label,24+104*(i%6),288+keyboardHeight+130*(i/6),104,15,10,slate,juce::Justification::centred);
}
