#include "../Source/PluginEditor.h"
#include "../../ParameterRetentionTests.h"
#include "../../StreamStabilityTests.h"
#include <iostream>

namespace
{
void require (bool condition, const char* message)
{
    if (!condition) throw std::runtime_error (message);
}

void set (ANGProcessor& p, const char* id, float value)
{
    auto* param = p.parameters.getParameter (id);
    param->setValueNotifyingHost (param->convertTo0to1 (value));
}

double level (const std::vector<float>& x, double hz)
{
    std::complex<double> sum {};
    for (size_t i = x.size()/2; i < x.size(); ++i)
        sum += double (x[i])*std::polar (1.,-juce::MathConstants<double>::twoPi*hz*double (i)/48000);
    return 4*std::abs (sum)/double (x.size());
}

void tuning (ANGProcessor& p)
{
    p.prepareToPlay (48000,128);
    std::cout << "Latency " << p.getLatencySamples() << " samples" << std::endl;
    require (p.getLatencySamples()>2048 && p.getLatencySamples()<2304,"Reported latency");
    set (p,"preserve",0);
    set (p,"speed",5);
    set (p,"root2",8);
    set (p,"scale2",1);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> block (2,128);
    juce::Random noise (4501);
    for (int bank = 0; bank < 2; ++bank)
    {
        set (p,"bank",float (bank));
        std::vector<float> signal;
        float protect = 0;
        std::vector<float> reference;
        for (int b = 0; b < 375; ++b)
        {
            for (int i = 0; i < 128; ++i)
            {
                const double angle = juce::MathConstants<double>::twoPi*(b*128+i)/48000;
                const float x = float (.25*std::sin (225*angle) + .06*std::sin (450*angle)
                                       + .025*std::sin (9000*angle)) + .024f*(noise.nextFloat()-.5f);
                reference.push_back (x);
                for (int c = 0; c < 2; ++c) block.setSample (c,i,x);
            }
            p.processBlock (block,midi);
            protect = std::max (protect,p.engine.guard.load());
            for (int i = 0; i < 128; ++i)
            {
                require (std::abs (block.getSample (0,i)-block.getSample (1,i))<1.e-6f,"Stereo mismatch");
                signal.push_back (block.getSample (0,i));
            }
        }
        const double target = bank ? 233.08188 : 220;
        std::cout << "Bank " << bank+1 << " input " << p.engine.detected << " Hz, target " << target
                  << " Hz, level " << level (signal,target) << ", 40th harmonic " << level (signal,target*40) << std::endl;
        require (bank || protect > .5f,"Kuo protection missed onset");
        require (std::abs (p.engine.detected-225)<1 && p.engine.target==(bank ? 58 : 57),"Key tracking");
        require (level (signal,target)>.18 && level (signal,225)<.05,"Retuned fundamental");
        require (level (signal,9000)<.007 && level (signal,40*target)>.015,
                 "Persistent upper harmonic must move with the fundamental");
        // Compare the complex noise residual below 4 kHz, well away from
        // the three input tones. A Hann window prevents leakage from the
        // fractional cycles of the test tones into the noise measurement.
        double error = 0, power = 0;
        for (int f = 1100; f < 4000; f += 40)
        {
            std::complex<double> dry {}, diff {};
            for (size_t i = 24000; i < 48000; ++i)
            {
                const auto weight = .5-.5*std::cos (juce::MathConstants<double>::twoPi*double (i-24000)/24000);
                const auto phasor = std::polar (weight,-juce::MathConstants<double>::twoPi*f*double (i)/48000);
                const double original = reference[i-size_t (p.getLatencySamples())];
                dry += phasor*original;
                diff += phasor*(signal[i]-original);
            }
            error += std::norm (diff);
            power += std::norm (dry);
        }
        std::cout << "Noise residual " << std::sqrt (error/power) << std::endl;
        require (error < .12*power,"Broadband noise should remain aligned");
    }
}

void verifyTracker()
{
    for (const double f : {82.,110.,220.,440.,880.})
    {
        ang::Tracker tracker;
        tracker.prepare (48000);
        for (int i = 0; i < 16000; ++i)
            tracker.push (float (.25*std::sin (juce::MathConstants<double>::twoPi*i*f/48000)));
        require (std::abs (tracker.neuralHz-f)<f*.01 && tracker.confidence>.5f,"CREPE inference");
        require (std::abs (tracker.estimate()-f)<f*.002,"Period refinement");
    }
}

std::vector<float> vowel (float f0, ang::Settings s, bool strike = false)
{
    ang::Engine engine;
    engine.prepare (48000);
    juce::AudioBuffer<float> audio (1,24000);
    for (int i = 0; i < 24000; ++i)
    {
        float sample = 0;
        for (int h = 1; h <= 24; ++h)
        {
            const float z = (float (h)*f0-1700)/220;
            const float weight = h==1 ? .15f : .006f+.055f*std::exp (-.5f*z*z);
            sample += weight*std::sin (juce::MathConstants<float>::twoPi*float (i)*f0*float (h)/48000);
        }
        if (strike && i>=9600 && i<9740)
            sample += (i%7 < 3 ? .7f : -.4f)*std::sin (.31f*float (i));
        audio.setSample (0,i,sample);
    }
    engine.process (audio,s);
    return {audio.getReadPointer (0),audio.getReadPointer (0)+24000};
}

void checkVowels()
{
    ang::Settings s;
    s.amount = s.phase = 0;
    s.low = s.high = 60;
    const auto low = vowel (132,s), high = vowel (330,s);
    s.lowMorph = 4;
    s.highMorph = -4;
    const auto lowUp = vowel (132,s), highDown = vowel (330,s);
    const auto brighter = level (lowUp,2112)/level (low,2112);
    const auto darker = level (highDown,1320)/level (high,1320);
    std::cout << "Register morph gain at 2112 Hz / 1320 Hz: " << brighter << " / " << darker << std::endl;
    require (brighter > 1.2 && darker > 1.2,"Morph should move the spectral envelope in both registers");
    // Shift 142 Hz down to C3 (130.81 Hz) in a minor pentatonic key.
    // At the new pitch the original 1.7 kHz resonance lies by harmonic 13.
    s = {};
    s.speed = 1;
    s.phase = s.transient = 0;
    s.scale = 5;
    s.preserve = 0;
    const auto shifted = vowel (142,s);
    s.preserve = 100;
    const auto held = vowel (142,s);
    const double c = 130.81278;
    const auto ratio = [&] (const auto& x) { return level (x,13*c)/level (x,12*c); };
    std::cout << "Formant ratio preserved / shifted: " << ratio (held) << " / " << ratio (shifted) << std::endl;
    require (ratio (held) > ratio (shifted)*1.12,"Preserving formants must retain the upper partial");
    s = {};
    s.phase = s.transient = 0;
    s.speed = 1;
    s.scale = 5;
    const auto bare = vowel (225,s,true);
    s.transient = 100;
    const auto guarded = vowel (225,s,true);
    s.phase = 100;
    const auto aligned = vowel (225,s,true);
    s.amount = s.phase = 0;
    const auto original = vowel (225,s,true);
    double before = 0, after = 0, phase = 0;
    ang::Engine timing;
    const size_t start = 9600+size_t (timing.prepare (48000));
    for (size_t i = start; i < start+140; ++i)
    {
        before += std::abs (bare[i]-original[i]);
        after += std::abs (guarded[i]-original[i]);
        phase += std::abs (guarded[i]-aligned[i]);
    }
    std::cout << "Attack error unprotected / protected: " << before << " / " << after
              << ", phase change " << phase << std::endl;
    require (after < before*.5 && phase>.01,"Transient protection and phase rotation");
}

void verifyCustomScales()
{
    using ang::Rule;
    ANGProcessor p;
    for (const auto rule : {Rule::off,Rule::down,Rule::up,Rule::on})
    {
        p.cycleNote (0,60);
        const auto bank = p.bankScale (0);
        for (int note = 24; note < 96; note += 12)
            require (bank.rule (note)==rule,"One click must affect every octave");
        if (rule==Rule::down) require (bank.nearest (60.4f,61)==59,"Down crosses octave");
        if (rule==Rule::up) require (bank.nearest (59.6f,59)==61,"Up overrides closer note");
        if (rule==Rule::off) require (bank.nearest (60.4f)==61,"Off uses nearest enabled note");
    }
    for (int bank = 0; bank < 4; ++bank)
    {
        p.cycleNote (bank,p.bankScale (bank).key+48);
        if (bank%2) p.cycleNote (bank,p.bankScale (bank).key+48);
    }
    set (p,"root1",2);
    require (p.bankScale (0).rule (62)==Rule::off && p.bankScale (0).rule (60)==Rule::on,
             "Edits must transpose with the root");
    juce::MemoryBlock session;
    p.getStateInformation (session);
    ANGProcessor recalled;
    recalled.setStateInformation (session.getData(),int (session.getSize()));
    suitePresets::Library library (recalled.parameters);
    const auto preset = library.snapshot();
    for (int bank = 0; bank < 4; ++bank)
    {
        require (recalled.bankScale (bank).edits==p.bankScale (bank).edits,"Lost session edits");
        recalled.resetNotes (bank);
    }
    require (library.apply (preset),"Recall custom scale preset");
    for (int bank = 0; bank < 4; ++bank)
        require (recalled.bankScale (bank).edits==p.bankScale (bank).edits,"Lost preset edits");
    recalled.resetNotes (0);
    require (recalled.bankScale (1).rule (55)==Rule::down,"Reset must affect only one bank");
    ang::Scale empty;
    empty.edits.fill (Rule::off);
    require (empty.nearest (60)==-1,"An empty scale must suspend tuning");
    empty.edits[11] = Rule::up;
    empty.edits[2] = Rule::on;
    require (empty.nearest (59)==62,"Up must skip disabled notes across octaves");
}

void verifyBypass()
{
    ANGProcessor p;
    p.prepareToPlay (48000,64);
    juce::AudioBuffer<float> signal (1,4096);
    signal.clear();
    signal.setSample (0,0,.75f);
    juce::MidiBuffer events;
    p.processBlockBypassed (signal,events);
    for (int i = 0; i < 4096; ++i)
        require (std::abs (signal.getSample (0,i)-(i==p.getLatencySamples() ? .75f : 0.f))<1.e-6f,"Delayed bypass");
}
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    try
    {
        verifyTracker();
        verifyBypass();
        verifyCustomScales();
        checkVowels();
        ang::Settings s;
        s.lowMorph = 3; s.highMorph = -4;
        require (ang::Engine::morph (40,s)>2.99f && ang::Engine::morph (80,s)<-3.99f
                 && std::abs (ang::Engine::morph (60,s))<.001f,"Register boundaries");
        ANGProcessor p;
        tuning (p);
        if (argc > 1)
        {
            std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
            const auto click = [&] (float x, float y)
            {
                const auto pos = juce::Point<float> (x,y) * (float (editor->getWidth())/672.f);
                const auto now = juce::Time::getCurrentTime();
                editor->mouseDown ({juce::Desktop::getInstance().getMainMouseSource(),pos,
                    juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,editor.get(),editor.get(),now,pos,now,1,false});
            };
            editor->setSize (336,315);
            click (43,300);
            require (p.bankScale (1).rule (61)==ang::Rule::off,"Hit the black key at half size");
            editor->setSize (806,756);
            click (43,300);
            click (50,330);
            click (50,330);
            require (p.bankScale (1).rule (61)==ang::Rule::down && p.bankScale (1).rule (62)==ang::Rule::up,
                     "Hit black and white keys at full zoom");
            editor->setSize (672,630);
            auto image = editor->createComponentSnapshot (editor->getLocalBounds());
            juce::FileOutputStream stream {juce::File (argv[1])};
            stream.setPosition (0);
            stream.truncate();
            require (juce::PNGImageFormat().writeImageToStream (image,stream),"PNG export");
            // The preceding render ends on G# major with A#2 as the target.
            const juce::Colour root (0xff136ac3), allowed (0xff9ecfff), target (0xff46dbbf);
            require (image.getPixelAt (101,300)==root && image.getPixelAt (321,300)==target,
                     "Keyboard must show accidental roots and the current pitch target");
            const auto refresh = [&]
            {
                for (int i = 0; i < 6; ++i)
                {
                    juce::Thread::sleep (20);
                    juce::Timer::callPendingTimersSynchronously();
                }
                return editor->createComponentSnapshot (editor->getLocalBounds());
            };
            set (p,"bank",0);
            image = refresh();
            require (image.getPixelAt (35,300)==root && image.getPixelAt (64,278)==allowed,
                     "Keyboard must follow automated bank changes");
            set (p,"scale1",2);
            image = refresh();
            require (image.getPixelAt (64,278)!=allowed && image.getPixelAt (57,278)==allowed,
                     "Switching C chromatic to C minor must exclude E and include Eb");
            set (p,"root1",2);
            image = refresh();
            require (image.getPixelAt (50,300)==root && image.getPixelAt (35,300)!=root,
                     "Changing the active root must move the tonic highlight");
        }
        verifyParameterRetention<ANGProcessor>();
        require (!streamStability::run<ANGProcessor>() && !streamStability::run<ANGProcessor>(true),"Stream stability");
        std::cout << "ANG checks passed\n";
    }
    catch (const std::exception& error) { std::cerr << error.what() << std::endl; return 1; }
}
