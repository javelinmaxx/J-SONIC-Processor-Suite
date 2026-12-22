#include "PluginEditor.h"
#include "../../Shared/EditorScaling.h"

namespace
{
const juce::Colour ink (0xff16263b), blue (0xff136ac3), mint (0xff66efda), slate (0xff52677e);
constexpr float keyWidth = 616.f/42;
juce::Rectangle<float> pianoKey (int note)
{
    constexpr int natural[] {0,1,1,2,2,3,4,4,5,5,6,6};
    const bool black = juce::MidiMessage::isMidiNoteBlack (note);
    const int white = (note/12-2)*7+natural[note%12];
    const float centre = 28+(float (white)+(black ? 0.f : .5f))*keyWidth;
    const float w = black ? 8.8f : keyWidth;
    return {centre-w*.5f,285,w,black ? 32.f : 56.f};
}

// Separate tracks keep both handles accessible even when the edges coincide.
constexpr float trackTop = 342, trackHeight = 16;
int edgeTrack (juce::Point<float> point)
{
    if (!juce::Rectangle<float> (24,trackTop,628,2*trackHeight).contains (point)) return -1;
    return int ((point.y-trackTop)/trackHeight);
}

float edgeX (int note)
{
    return note == 96 ? 644.f : pianoKey (note).getCentreX();
}

int nearestNote (float x)
{
    for (int note = 24; note < 96; ++note)
        if (x < .5f*(edgeX (note)+edgeX (note+1))) return note;
    return 96;
}

juce::Rectangle<int> knobCell (int index, int y)
{
    if (index < 4 || index == 22) return {25+60*(index == 22 ? 4 : index), y, 60, 78};
    if (index >= 16) return {24+104*(index-16),y+260,104,78};
    constexpr int cols = 4;
    const int col = index%4;
    return {24+322*((index/4)%2)+302*col/cols,y+(index < 8 ? 0 : 130),302/cols,78};
}

struct Control { const char* id; const char* label; const char* suffix; const char* hint; };
constexpr Control controls[] {
    {"amount","TUNE"," %","Sets how far voiced notes move toward the active scale."},
    {"speed","RETUNE"," ms","Sets correction speed with no adaptive slowdown at 20 ms or below."},
    {"curve","CURVE"," %","Turn left for immediate correction or right for a gentle onset at each new target."},
    {"inertia","INERTIA"," %","Lower damping allows pitch overshoot while higher damping eases into the note."},
    {"separation","HARMONICS"," %","Raise selectivity to tune only narrower, more persistent spectrogram trails and leave noise untouched."},
    {"transient","TRANSIENT"," %","Reduces tuning and morphing at detected attacks."},
    {"phase","PHASE"," %","Aligns phase across transient bands using Xuan's timing analysis."},
    {"preserve","FORMANTS"," %","Keeps the vocal envelope at its original frequencies when pitch changes."},
    {"lowFade","LOW FADE"," st","Sets how many semitones below the teal boundary it takes to reach full Low Morph."},
    {"lowMorph","LOW MORPH"," st","Shifts the low-register formants below the edge."},
    {"highFade","HIGH FADE"," st","Sets how many semitones above the violet boundary it takes to reach full High Morph."},
    {"highMorph","HIGH MORPH"," st","Shifts the high-register formants above the edge."},
    {"pitchShift","PITCH"," st","Transposes the corrected harmonics across all registers."},
    {"formantShift","FORMANT"," st","Shifts formants across all registers in addition to both morphs without changing pitch."},
    {"gender","BENDER","","Turn toward M for lower resonances or F for higher ones, with all Bender processing off at zero."},
    {"mix","MIX"," %","Blends the tuned vocal with the latency-aligned input."},
    {"warp","WARP"," %","Blends uniform shift into different shifts for low, middle and upper resonances."},
    {"bandwidth","WIDTH"," %","Turn left to sharpen resonance peaks or right to broaden them."},
    {"glottal","SOURCE"," %","Changes glottal spectral roll-off and the strength of the first harmonic."},
    {"registerFollow","REGISTER"," %","Reduces low resonance movement as sung pitch rises."},
    {"breath","BREATH"," %","Cuts or lifts existing breath noise below 8 kHz during voiced passages."},
    {"levelMatch","MATCH"," %","Compensates for Bender changes in weighted harmonic energy."},
    {"vibrato","VIBRATO"," %","Preserves repeating pitch movement while correcting the centre of sustained notes."},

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
        knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, i < 4 || i == 22 ? 60 : 72, 19);
        knob.setColour (juce::Slider::textBoxTextColourId, ink);
        knob.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        editorTooltips::setHint (knob,spec.hint);
        knob.setTextValueSuffix (spec.suffix);
        addAndMakeVisible (knob);
        knobLinks[i] = std::make_unique<State::SliderAttachment> (p.parameters,spec.id,knob);
        if (knob.getName() == "BENDER")
        {
            knob.textFromValueFunction = [] (double value)
            {
                const int percent = juce::roundToInt (value);
                if (percent == 0) return juce::String ("Off");
                return juce::String (std::abs (percent)) + (percent < 0 ? "%M" : "%F");
            };
            knob.valueFromTextFunction = [] (const juce::String& text)
            {
                const auto input = text.trim();
                const auto value = input.getDoubleValue();
                if (input.endsWithIgnoreCase ("M")) return -std::abs (value);
                if (input.endsWithIgnoreCase ("F")) return std::abs (value);
                return value;
            };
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
    reset.setTooltip ("Restore the selected bank's original scale without changing the other banks.");
    reset.setColour (juce::TextButton::buttonColourId,ink);
    reset.setColour (juce::TextButton::textColourOffId,juce::Colours::white);
    reset.onClick = [this] { updateBank(); owner.resetNotes (selected); updateBank(); };
    addAndMakeVisible (reset);
    detailTitle.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    detailTitle.setTooltip ("Click to expand or collapse Bender Detail.");
    detailTitle.onClick = [this]
    {
        owner.benderDetailsOpen = !detailsOpen;
        syncDetailLayout();
        owner.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true));
    };
    addAndMakeVisible (detailTitle);
    knobs[14].onValueChange = [this] { updateDetails(); };
    syncDetailLayout();
    updateBank();
    editorScaling::enable (*this,width,height);
    gpu.attach (*this);
    dimmer.attach (*this,p.parameters,&bypass);
    startTimerHz (30);
}

void ANGEditor::syncDetailLayout()
{
    detailsOpen = owner.benderDetailsOpen.load();
    height = expandedHeight - (detailsOpen ? 0 : 96);
    if (getWidth() > 0)
    {
        const int currentWidth = getWidth();
        getConstrainer()->setFixedAspectRatio (double (width)/height);
        setResizeLimits (width/2,height/2,juce::roundToInt (width*1.2),juce::roundToInt (height*1.2));
        setSize (currentWidth,juce::roundToInt (double (height)*currentWidth/width));
    }
    updateDetails();
}

void ANGEditor::updateDetails()
{
    const bool active = std::abs (knobs[14].getValue()) >= .5;
    for (size_t i = 16; i < 22; ++i)
    {
        knobs[i].setVisible (detailsOpen);
        knobs[i].setEnabled (active);
        knobs[i].setAlpha (active ? 1.f : .42f);
    }
    repaint (editorScaling::repaintArea (*this,width,height,{18,528+keyboardHeight,636,120}));
}

void ANGEditor::updateBank()
{
    const auto current = std::clamp (juce::roundToInt (owner.parameters.getRawParameterValue ("bank")->load()),0,3);
    const auto notes = owner.bankScale (current);
    const int target = staleTicks >= 6 ? -1 : owner.engine.target.load();
    const int low = juce::roundToInt (owner.parameters.getRawParameterValue ("low")->load());
    const int high = juce::roundToInt (owner.parameters.getRawParameterValue ("high")->load());
    const int lowWidth = juce::roundToInt (owner.parameters.getRawParameterValue ("lowFade")->load());
    const int highWidth = juce::roundToInt (owner.parameters.getRawParameterValue ("highFade")->load());
    if (low == lowEdge && high == highEdge && lowWidth == lowFade && highWidth == highFade
        && current == selected && notes.key == map.key && notes.scale == map.scale
        && notes.edits == map.edits && target == targetNote) return;
    lowFade = lowWidth;
    highFade = highWidth;
    lowEdge = low;
    highEdge = high;
    selected = current;
    map = notes;
    reset.setVisible (map.edits != ang::Scale{}.edits);
    targetNote = target;
    for (size_t i = 0; i < banks.size(); ++i)
        banks[i].setToggleState (int (i)==selected,juce::dontSendNotification);
    repaint (editorScaling::repaintArea (*this,width,height,{20,251,632,keyboardHeight}));
}

juce::Point<float> ANGEditor::localPoint (juce::Point<float> point) const
{
    return point.transformedBy (editorScaling::transform (*this,width,height).inverted());
}

int ANGEditor::keyAt (juce::Point<float> point) const
{
    if (!juce::Rectangle<float> (28,272,616,69).contains (point)) return -1;
    // The marker row targets the nearest key centre. Accidentals take
    // precedence over the wider natural keys where their faces overlap.
    for (bool black : {true,false})
        for (int note = 24; note < 96; ++note)
        {
            if (juce::MidiMessage::isMidiNoteBlack (note) != black) continue;
            const auto key = pianoKey (note);
            if (point.y < 285 ? std::abs (key.getCentreX()-point.x) <= (black ? keyWidth*.25f : keyWidth*.5f)
                              : key.contains (point)) return note;
        }
    return -1;
}

void ANGEditor::mouseMove (const juce::MouseEvent& event)
{
    const auto point = localPoint (event.position);
    const int note = keyAt (point);
    const bool edge = edgeTrack (point) >= 0 || note == lowEdge || note == highEdge;
    setMouseCursor (edge ? juce::MouseCursor::LeftRightResizeCursor
                         : note >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void ANGEditor::beginEdgeDrag (bool low)
{
    draggedEdge = owner.parameters.getParameter (low ? "low" : "high");
    draggedEdge->beginChangeGesture();
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
}

void ANGEditor::endEdgeDrag()
{
    if (draggedEdge) draggedEdge->endChangeGesture();
    draggedEdge = nullptr;
    fadeDirection = 0;
    pendingKey = -1;
}

void ANGEditor::mouseDown (const juce::MouseEvent& event)
{
    if (!event.mods.isLeftButtonDown()) return;
    updateBank();
    const auto point = localPoint (event.position);
    const int track = edgeTrack (point);
    if (track >= 0)
    {
        const int edge = track == 0 ? lowEdge : highEdge;
        const int end = edge+(track == 0 ? -lowFade : highFade);
        if (std::abs (point.x-edgeX (std::clamp (end,24,96))) < 6
            && std::abs (point.x-edgeX (edge)) > 3)
        {
            fadeDirection = track == 0 ? -1 : 1;
            draggedEdge = owner.parameters.getParameter (track == 0 ? "lowFade" : "highFade");
            draggedEdge->beginChangeGesture();
            return;
        }
        beginEdgeDrag (track == 0);
        mouseDrag (event);
        return;
    }
    const int note = keyAt (point);
    if (note < 0) return;
    // A click still edits the scale. Only a drag moves the boundary.
    if (note == lowEdge || note == highEdge)
    {
        pendingKey = note;
        return;
    }
    owner.cycleNote (selected,note);
    updateBank();
}

void ANGEditor::mouseDrag (const juce::MouseEvent& event)
{
    if (pendingKey >= 0 && std::abs (event.getDistanceFromDragStartX()) >= 3)
    {
        const bool low = lowEdge == highEdge ? event.getDistanceFromDragStartX() < 0 : pendingKey == lowEdge;
        pendingKey = -1;
        beginEdgeDrag (low);
    }
    if (!draggedEdge) return;
    const int note = nearestNote (localPoint (event.position).x);
    const int setting = fadeDirection == 0 ? note
        : std::clamp (fadeDirection*(note-(fadeDirection < 0 ? lowEdge : highEdge)),1,24);
    const float value = draggedEdge->convertTo0to1 (float (setting));
    if (std::abs (value-draggedEdge->getValue()) > .0001f)
        draggedEdge->setValueNotifyingHost (value);
    updateBank();
}

void ANGEditor::mouseUp (const juce::MouseEvent& event)
{
    if (pendingKey >= 0) owner.cycleNote (selected,pendingKey);
    endEdgeDrag();
    updateBank();
    mouseMove (event);
}

void ANGEditor::drawKeyboard (juce::Graphics& g)
{
    const auto names = ANGProcessor::roots();
    const auto scales = ANGProcessor::scales();
    g.setColour (ink);
    g.setFont (juce::FontOptions (12.f).withStyle ("bold"));
    g.drawText (names[map.key]+"  "+scales[map.scale]+(reset.isVisible() ? "  *" : ""),28,252,169,18,juce::Justification::centredLeft);
    const juce::Colour scaleBlue (0xff9ecfff), targetGreen (0xff46dbbf), grey (0xffc7cdd4);
    const auto arrow = [&] (float x, float y, float direction, float size)
    {
        // Draw the glyph directly so accidental keys don't depend on font fallback.
        const float dx = direction*size;
        juce::Path path;
        path.startNewSubPath (x-dx,y);
        path.lineTo (x+dx,y);
        path.startNewSubPath (x,y-size);
        path.lineTo (x+dx,y);
        path.lineTo (x,y+size);
        g.strokePath (path,juce::PathStrokeType (1.4f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    };
    g.setColour (ink);
    g.fillRoundedRectangle (28,272,616,70,4);
    // Show the available morph depth even when the amount is set to zero.
    ang::Settings range;
    range.low = float (lowEdge);
    range.high = float (highEdge);
    range.lowFade = float (lowFade);
    range.highFade = float (highFade);
    range.lowMorph = 1;
    auto upper = range;
    upper.lowMorph = 0;
    upper.highMorph = 1;
    const juce::Colour bass (0xff087f93), treble (0xff774bc3);
    for (bool low : {true,false})
    {
        const int edge = low ? lowEdge : highEdge;
        const float x = edgeX (edge);
        const float y = trackTop + trackHeight*(low ? .5f : 1.5f);
        g.setColour (juce::Colour (0xffe3ebf2));
        g.fillRect (28.f,y-1,616.f,2.f);
        const auto colour = low ? bass : treble;
        const int end = edge+(low ? -lowFade : highFade);
        const float tip = edgeX (std::clamp (end,24,96));
        if (std::abs (tip-x) > 1)
        {
            const float full = end < 24 || end > 96 ? x+float (end-edge)*616/72 : tip;
            juce::ColourGradient gradient (colour.withAlpha (.12f),x,y,colour,full,y,false);
            gradient.addColour (.25,colour.withAlpha (.22f));
            gradient.addColour (.75,colour.withAlpha (.88f));
            g.setGradientFill (gradient);
            g.fillRect (low ? 28.f : x,y-3,low ? x-28 : 644-x,6.f);
            g.setColour (colour);
            g.fillEllipse (tip-5,y-5,10,10);
            g.setColour (juce::Colours::white);
            g.fillEllipse (tip-3,y-3,6,6);
        }
        g.setColour (colour);
        g.fillRoundedRectangle (x-6,y-6,12,12,3);
        g.setColour (juce::Colours::white);
        for (float dx : {-2.f,1.f}) g.fillRect (x+dx,y-3,1.f,6.f);
        g.setColour (low ? bass : treble);
        g.setFont (juce::FontOptions (10.f).withStyle ("bold"));
        g.drawText ((low ? "LOW MORPH  <  " : "HIGH MORPH  >  ")+ANGProcessor::noteName (edge),
                    28,373,616,15,low ? juce::Justification::centredLeft : juce::Justification::centredRight);
    }
    // Six octaves cover the detector range. Draw accidentals last so they
    // overlap the natural keys, keeping both rows of note markers aligned.
    for (const bool black : {false,true})
    {
        for (int note = 24; note < 96; ++note)
        {
            if (juce::MidiMessage::isMidiNoteBlack (note) != black) continue;
            auto key = pianoKey (note);
            if (!black) key.reduce (.5f,0);
            const float centre = key.getCentreX();
            const auto mode = map.rule (note);
            const bool allowed = mode == ang::Rule::on;
            const bool tonic = allowed && note%12 == map.key;
            const bool active = note == targetNote && allowed;
            const bool directional = mode == ang::Rule::up || mode == ang::Rule::down;
            const auto face = directional ? (black ? ink : juce::Colours::white)
                            : allowed ? (black ? juce::Colour (0xff205994) : scaleBlue)
                                      : (black ? juce::Colour (0xff636e79) : grey);
            // Keep the live destination and root separate from the editable rule.
            g.setColour (active ? targetGreen : tonic ? blue : allowed ? scaleBlue : slate);
            const float radius = active || tonic ? 3.5f : 2.f;
            g.fillRoundedRectangle (centre-radius,278-radius,2*radius,2*radius,1.5f);
            g.setColour (face);
            g.fillRoundedRectangle (key,1.5f);
            const float lo = ang::Engine::morph (float (note),range);
            const float hi = ang::Engine::morph (float (note),upper);
            const float depth = std::max (lo,hi);
            const auto shade = bass.interpolatedWith (treble,hi/std::max (.001f,lo+hi));
            // A short stripe carries the register shading without recolouring the rule.
            g.setColour (shade.withAlpha (depth));
            g.fillRect (key.getX(),black ? 288.f : 325.f,key.getWidth(),3.f);
            if (directional)
            {
                g.setColour (black ? juce::Colours::white : ink);
                arrow (centre,black ? 307.f : 321.f,mode == ang::Rule::down ? -1.f : 1.f,
                       black ? 3.f : 3.8f);
            }
            if (note%12 == 0)
            {
                g.setColour (ink);
                g.setFont (juce::FontOptions (9.f));
                g.drawText (ANGProcessor::noteName (note),key.removeFromBottom (15),juce::Justification::centred);
            }
        }
    }
    // Newest corrected pitch at the bottom, older positions recede upward.
    for (size_t i = 0; i < trail.size(); ++i)
    {
        const float pitch = trail[i];
        if (pitch < 24 || pitch > 96) continue;
        const int base = int (pitch);
        const float x = edgeX (base)+(pitch-float (base))*(edgeX (std::min (96,base+1))-edgeX (base));
        const float y = 292+float (i)*2;
        const float alpha = float (i+1)/float (trail.size());
        const float r = i+1 == trail.size() ? 4.f : 2.f;
        g.setColour (ink.withAlpha (alpha));
        g.fillEllipse (x-r-1,y-r-1,2*r+2,2*r+2);
        g.setColour (mint.withAlpha (alpha));
        g.fillEllipse (x-r,y-r,2*r,2*r);
    }
}

void ANGEditor::timerCallback()
{
    if (detailsOpen != owner.benderDetailsOpen.load()) syncDetailLayout();
    const auto frame = owner.engine.frames.load();
    staleTicks = frame == lastFrame ? std::min (6,staleTicks+1) : 0;
    lastFrame = frame;
    const float hz = owner.engine.detected.load();
    if (staleTicks >= 6 || hz <= 0) trail.fill (0);
    else
    {
        std::move (trail.begin()+1,trail.end(),trail.begin());
        const float pitch = 69+12*std::log2 (hz/440)+owner.engine.correction.load()*.01f;
        trail.back() = trail.back() > 0 ? pitch+(trail.back()-pitch)*std::exp (-1.f/(30*.020f)) : pitch;
    }
    repaint (editorScaling::repaintArea (*this,width,height,{20,285,632,56}));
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
    place (detailTitle,18,528+keyboardHeight,636,detailsOpen ? 20 : 24);
    place (reset,579,252,65,17);
    title.layoutHeading (JucePlugin_Name, 18, 300);
    title.setTransform (scale);
    place (bypass,572,11,82,28);
    place (strip,18,54,636,20);
    for (int i = 0; i < 4; ++i)
    {
        const int x = 28+156*i;
        place (banks[size_t (i)],x,198,148,22);
        place (choices[size_t (2*i)],x,224,48,24);
        place (choices[size_t (2*i+1)],x+50,224,98,24);
    }
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto cell = knobCell (int (i),305+keyboardHeight);
        place (knobs[i],cell.getX(),cell.getY(),cell.getWidth(),cell.getHeight());
    }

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
    title.drawHeading (g, blue, ink);
    g.setColour (ink);
    g.fillRoundedRectangle (18,86,636,84,9);
    const float hz = staleTicks >= 6 ? 0 : owner.engine.detected.load();
    const int note = hz > 0 ? owner.engine.target.load() : -1;
    text ("INPUT",34,95,108,16,10,mint);
    text ("TARGET",146,95,88,16,10,mint);
    text (hz > 0 ? juce::String (hz,1)+" Hz" : "—",34,111,110,33,19,juce::Colours::white);
    text (note >= 0 ? ANGProcessor::noteName (note) : "—",146,111,70,33,23,juce::Colours::white);
    text (hz > 0 && owner.engine.guard > .25f ? "TRANSIENT" : hz > 0 ? "VOICED" : "LISTENING",34,144,144,16,10,mint);
    const float cents = owner.engine.correction.load();
    text ("CORRECTION",232,95,150,16,10,mint);
    text (hz <= 0 ? "—" : (cents > 0 ? "+" : "") + juce::String (juce::roundToInt (cents))+" ct",528,95,106,16,11,mint,juce::Justification::centredRight);
    g.setColour (juce::Colours::white.withAlpha (.14f));
    for (int i = 0; i < 3; ++i) g.drawHorizontalLine (116+20*i,232,634);
    juce::Path path;
    bool drawing = false;
    const int index = owner.engine.traceHead.load();
    for (int i = 0; i < 120; ++i)
    {
        const float v = owner.engine.trace[size_t ((index+i)%120)];
        if (v < -9000) { drawing = false; continue; }
        const float x = 232+402*float (i)/119, y = 136-20*std::clamp (v/100,-1.f,1.f);
        if (drawing) path.lineTo (x,y); else path.startNewSubPath (x,y);
        drawing = true;
    }
    g.setColour (mint);
    g.strokePath (path,juce::PathStrokeType (1.6f));
    for (const auto& rect : {juce::Rectangle<float> (18,180,636,78+keyboardHeight),{18,268+keyboardHeight,314,120},{340,268+keyboardHeight,314,120},{18,398+keyboardHeight,314,120},{340,398+keyboardHeight,314,120},{18,528+keyboardHeight,636,detailsOpen ? 120.f : 24.f}})
    {
        const bool inactive = rect.getY() >= 528+keyboardHeight && !knobs[16].isEnabled();
        g.setColour (inactive ? juce::Colour (0xffe1e6eb) : juce::Colours::white);
        g.fillRoundedRectangle (rect,9);
        g.setColour (juce::Colour (0xffcedae6));
        g.drawRoundedRectangle (rect,9,1);
    }
    drawKeyboard (g);
    text ("KEY BANKS",30,181,220,16,10,blue);
    text ("SOUND",352,271+keyboardHeight,240,16,10,blue);
    text ("PITCH",30,271+keyboardHeight,300,16,10,blue);
    text ("FORMANT MORPH",30,401+keyboardHeight,240,16,10,blue);
    const auto detailColour = knobs[16].isEnabled() ? blue : slate;
    text ("BENDER DETAIL",30,531+keyboardHeight,300,16,10,detailColour);
    g.setColour (detailColour);
    g.fillRect (632,538+keyboardHeight,10,2);
    if (!detailsOpen) g.fillRect (636,534+keyboardHeight,2,10);
    text ("GLOBAL",352,401+keyboardHeight,100,16,10,blue);
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        if (i >= 16 && i < 22 && !detailsOpen) continue;
        auto cell = knobCell (int (i),288+keyboardHeight);
        text (controls[i].label,cell.getX(),cell.getY(),cell.getWidth(),15,10,i >= 16 && !knobs[i].isEnabled() ? slate.withAlpha (.6f) : slate,juce::Justification::centred);
    }
}
