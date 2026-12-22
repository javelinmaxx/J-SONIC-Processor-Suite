#include "../Source/PluginEditor.h"
#include "../../Shared/ParameterRetentionTests.h"
#include "../../Shared/StreamStabilityTests.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <ctime>
#include <thread>
#include <numeric>

namespace ang
{
// Supply exact spectral peaks to isolate tracking from pitch estimator errors.
struct RidgeTest
{
    static bool run()
    {
        Engine engine;
        engine.prepare (48000);
        auto frame = [&] (float spacing, size_t peak)
        {
            std::fill (engine.magnitudes.begin(),engine.magnitudes.end(),0.f);
            engine.magnitudes[peak] = engine.magnitudes[55] = 1;
            engine.separate (256,spacing,.55f);
        };
        for (int i = 0; i < 9; ++i) frame (10,160);
        if (engine.mask[160] < .99f || engine.mask[55] > .3f) return false;
        // The 16th harmonic travels four bins each way in one hop.
        frame (10.25f,164);
        if (engine.mask[164] < .99f) return false;
        frame (10,160);
        if (engine.mask[160] < .99f) return false;
        frame (0,160);
        frame (10,160);
        return engine.mask[160] < 1.e-6f;
    }
};
}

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
                                       + .025*std::sin (7875*angle) + .025*std::sin (9000*angle)) + .024f*(noise.nextFloat()-.5f);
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
                  << " Hz, level " << level (signal,target) << ", 35th " << level (signal,7875) << " shifted " << level (signal,35*target) << ", 9 kHz " << level (signal,9000) << ", shifted 40th " << level (signal,target*40) << std::endl;
        require (bank || protect > .5f,"Kuo protection missed onset");
        require (std::abs (p.engine.detected-225)<1 && p.engine.target==(bank ? 58 : 57),"Key tracking");
        require (level (signal,target)>.18 && level (signal,225)<.05,"Retuned fundamental");
        require (std::abs (level (signal,9000)-.025)<.001 && level (signal,40*target)<.001,
                 "9 kHz must remain untuned");
        if (bank)
            require (level (signal,7875)>.023 && level (signal,35*target)<.001,
                     "Upward tuning must not cross 8 kHz");
        else
            require (level (signal,35*target) > level (signal,7875),"Below-ceiling harmonics must still move");
        // Compare the complex noise residual below 4 kHz, well away from
        // the four input tones. A Hann window prevents leakage from the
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

void verifyOnsetsAndWorkers()
{
    require (ang::RidgeTest::run(),"Guided harmonic motion, off-grid rejection and silence reset");
    ang::PitchController quick, gentle;
    const float quickRatio = quick.meanRatio (1,0,256.f/48,-100,50);
    const float gentleRatio = gentle.meanRatio (1,0,256.f/48,100,50);
    require (quickRatio > gentleRatio && gentleRatio > 1 && quickRatio < std::exp2 (1.f/12)
             && std::abs (quick.position-gentle.position)<.01f,
             "Fast curves must advance phase differently even with similar endpoints");
    for (float damping : {0.f,25.f,50.f,75.f,100.f})
    for (float speed : {35.f,1.f})
    {
        ang::PitchController pid;
        float peak = 0;
        constexpr float hopMs = 256.f/48;
        int lastOutside = 0;
        for (int i = 1; i <= 150; ++i)
        {
            peak = std::max (peak,pid.advance (1,hopMs/speed,damping));
            if (std::abs (pid.position-1) > .02f) lastOutside = i;
        }
        std::cout << speed << " ms Retune, " << damping << "% inertia, overshoot " << std::max (0.f,100*(peak-1))
                  << " ct, settled " << float (lastOutside+1)*hopMs << " ms\n";
        require (std::abs (pid.position-1)<.001f,"Inertia must converge");
        if (speed > 1 && damping < 1) require (peak > 1.15f,"Underdamped overshoot");
        if (speed < 2) require (lastOutside <= 2,"Fast correction must settle within three hops");
        if (damping > 99) require (peak < 1.001f,"Overdamped response");
    }
    ang::PitchAdvice steady, vibrato;
    int stableMs = 0, movingMs = 0;
    for (int i=0; i<400; ++i)
    {
        stableMs = steady.update (60,.005f);
        movingMs = vibrato.update (60+.35f*std::sin (.15708f*float (i)),.005f);
    }
    require (stableMs==35 && movingMs>80,"Vibrato should lower the suggested PID frequency");
    {
        ANGProcessor autoTest;
        autoTest.setNonRealtime (true);
        autoTest.prepareToPlay (48000,256);
        set (autoTest,"speed",60);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> audio (1,256);
        double phase = 0;
        for (int b=0; b<376; ++b)
        {
            for (int i=0; i<256; ++i)
            {
                const auto t = double (b*256+i)/48000;
                phase += juce::MathConstants<double>::twoPi*(220+5*std::sin (31.416*t))/48000;
                audio.setSample (0,i,float (.2*std::sin (phase)));
            }
            autoTest.processBlock (audio,midi);
        }
        const float adapted = autoTest.engine.activeMs.load();
        require (adapted>60 && adapted<=72.001f,"Bound adaptive slowdown to 20 percent");
        for (int ms : {35,20,12,5,1})
        {
            set (autoTest,"speed",float (ms));
            for (int i=0; i<256; ++i)
            {
                phase += juce::MathConstants<double>::twoPi*220/48000;
                audio.setSample (0,i,float (.2*std::sin (phase)));
            }
            if (ms==1) set (autoTest,"noteRule1_9",float (ang::Rule::down));
            autoTest.processBlock (audio,midi);
            const float active = autoTest.engine.activeMs.load();
            if (ms==35) require (active>35 && active<37.22f,"Limit default Retune adaptation");
            else require (std::abs (active-float (ms))<.001f,"Fast Retune must override prior adaptation");
        }
        const float midiPitch = 69+12*std::log2 (autoTest.engine.detected.load()/440);
        require (autoTest.engine.target==56
                 && std::abs (autoTest.engine.correction.load()-100*(56-midiPitch))<1.f,
                 "1 ms Retune must reach the new target within one analysis hop");
    }
    const float fast = ang::Engine::onsetStep (0,.1f,-100);
    const float original = ang::Engine::onsetStep (0,.1f,0);
    const float slow = ang::Engine::onsetStep (0,.1f,100);
    require (fast > original && original > slow && slow > 0
             && std::abs (original-(1-std::exp (-.1f))) < 1.e-6f,"Curve changes attack order");
    for (float shape : {-100.f,0.f,100.f})
    {
        float residual = 1;
        for (int i = 0; i < 120; ++i)
            residual *= 1-ang::Engine::onsetStep (float (i)*.1f,.1f,shape);
        require (residual < .0001f,"Curve must settle at the same pitch");
    }

    ang::Tracker live, offline;
    live.prepare (48000,true);
    offline.prepare (48000);
    for (int i = 0; i < 4500; ++i)
    {
        const float x = float (.25*std::sin (juce::MathConstants<double>::twoPi*i*225/48000));
        live.push (x);
        offline.push (x);
        if (i == 3200) juce::Thread::sleep (150);
    }
    require (offline.confidence > .5f && std::abs (live.neuralHz-offline.neuralHz)<.001f
             && std::abs (live.confidence-offline.confidence)<.00001f,"Worker and serial pitch disagree");

    ANGProcessor p;
    const auto render = [&] (bool prepareOffline)
    {
        p.setNonRealtime (prepareOffline);
        p.prepareToPlay (48000,128);
        p.setNonRealtime (true);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> audio (2,128);
        std::vector<float> output;
        for (int b = 0; b < 80; ++b)
        {
            for (int i = 0; i < 128; ++i)
            {
                const float x = .25f*std::sin (.029f*float (128*b+i));
                audio.setSample (0,i,x);
                audio.setSample (1,i,0);
            }
            p.processBlock (audio,midi);
            for (int i = 0; i < 128; ++i)
            {
                require (std::abs (audio.getSample (1,i)) < 1.e-6f,"Packed FFT stereo leakage");
                output.push_back (audio.getSample (0,i));
            }
        }
        p.releaseResources();
        return output;
    };
    const auto reference = render (true);
    require (reference == render (false),"Switching to offline after prepare must reproduce offline output");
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
    s.gender = 100;
    const auto female = vowel (132,s);
    s.gender = -100;
    const auto male = vowel (330,s);
    require (level (female,2112)>1.2*level (low,2112) && level (male,1320)>1.2*level (high,1320),
             "Bender coloration must shift the envelope in both directions");
    s.gender = 0;
    auto details = s;
    details.bandwidth = details.breath = 100;
    details.glottal = details.warp = details.registerFollow = details.levelMatch = 0;
    require (vowel (132,details) == low,"Bender off must skip all detail processing");
    for (auto field : {&ang::Settings::warp,&ang::Settings::bandwidth,&ang::Settings::glottal,
                       &ang::Settings::registerFollow,&ang::Settings::breath,&ang::Settings::levelMatch})
    {
        auto changed = s;
        changed.gender = -100;
        changed.*field = details.*field;
        const auto audio = vowel (330,changed);
        float difference = 0;
        for (size_t i = 0; i < audio.size(); ++i)
        {
            require (std::isfinite (audio[i]),"Nonfinite Bender output");
            difference += std::abs (audio[i]-male[i]);
        }
        require (difference > .001f,"Each Bender detail must affect voiced audio");
    }
    s.pitchShift = 12;
    const auto octave = vowel (132,s);
    require (level (octave,132) < .3*level (low,132) && level (octave,264)>.001,
             "Global pitch shift transposes with Tune disabled");
    s.pitchShift = 0;
    s.lowMorph = 4;
    s.highMorph = -4;
    const auto lowUp = vowel (132,s), highDown = vowel (330,s);
    const auto brighter = level (lowUp,2112)/level (low,2112);
    const auto darker = level (highDown,1320)/level (high,1320);
    std::cout << "Register morph gain at 2112 Hz / 1320 Hz: " << brighter << " / " << darker << std::endl;
    require (brighter > 1.2 && darker > 1.2,"Morph should move the spectral envelope in both registers");
    // Both test notes lie inside the neutral register for these edges.
    s.low = 36;
    s.high = 84;
    s.formantShift = 4;
    const auto globalUp = vowel (132,s);
    s.formantShift = -4;
    const auto globalDown = vowel (330,s);
    require (level (globalUp,2112) > 1.2*level (low,2112)
             && level (globalDown,1320) > 1.2*level (high,1320),"Global shift inside neutral register");
    s.low = s.high = 60;
    const auto cancelled = vowel (132,s);
    require (std::abs (level (cancelled,2112)-level (low,2112)) < 1.e-5,
             "Equal and opposite register and global shifts must cancel");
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
    auto legacy = juce::ValueTree::fromXml (preset);
    for (auto id : {"lowFade","highFade"})
    {
        legacy.removeChild (legacy.getChildWithProperty ("id",id),nullptr);
        set (recalled,id,18);
    }
    require (library.apply (legacy.toXmlString()),"Load preset without fade controls");
    for (auto id : {"lowFade","highFade"})
        require (juce::roundToInt (recalled.parameters.getRawParameterValue (id)->load()) == 4,
                 "Older presets must restore four-semitone fades");
    recalled.resetNotes (0);
    require (recalled.bankScale (1).rule (55)==Rule::down,"Reset must affect only one bank");
    ang::Scale empty;
    empty.edits.fill (Rule::off);
    require (empty.nearest (60)==-1,"An empty scale must suspend tuning");
    empty.edits[11] = Rule::up;
    empty.edits[2] = Rule::on;
    require (empty.nearest (59)==62,"Up must skip disabled notes across octaves");
}

// Pace the callbacks so background analysis has the same deadline as in a host.
// Headerless 48 kHz mono float32 input and output for external vocal fixtures.
void renderVocal (const char* path, bool fast, int inertia = -1)
{
    std::ifstream input (path,std::ios::binary);
    require (input.good(),"Cannot read vocal");
    const std::string suffix = inertia >= 0 ? (fast ? ".fast.i" : ".i")+std::to_string (inertia) : (fast ? ".fast" : ".tuned");
    std::ofstream output (std::string (path)+suffix,std::ios::binary);
    ANGProcessor processor;
    processor.setNonRealtime (true);
    if (inertia >= 0)
    {
        set (processor,"speed",35);
        set (processor,"inertia",float (inertia));
    }
    if (fast) set (processor,"speed",1);
    processor.prepareToPlay (48000,256);
    juce::AudioBuffer<float> block (1,256);
    juce::MidiBuffer midi;
    int voiced = 0, blocks = 0;
    for (;;)
    {
        block.clear();
        input.read (reinterpret_cast<char*> (block.getWritePointer (0)),256*sizeof (float));
        const bool tail = input.gcount()==0;
        for (int b = 0; b < (tail ? 32 : 1); ++b)
        {
            if (tail) block.clear();
            processor.processBlock (block,midi);
            for (int i=0; i<256; ++i)
                require (std::isfinite (block.getSample (0,i)),"Nonfinite vocal output");
            output.write (reinterpret_cast<const char*> (block.getReadPointer (0)),256*sizeof (float));
            if (!tail) { ++blocks; if (processor.engine.detected.load()>0) ++voiced; }
        }
        if (tail) break;
    }
    require (blocks>0 && voiced>0 && output.good(),"Vocal render failed");
    const auto head = processor.engine.traceHead.load();
    for (int b=0; b<64; ++b) { block.clear(); processor.processBlock (block,midi); }
    require (processor.engine.traceHead.load()==head,"Silence erased correction history");
    std::cout << path << " " << voiced << "/" << blocks << std::endl;
}

void benchmark()
{
    using Clock = std::chrono::steady_clock;
    ANGProcessor processor;
    processor.prepareToPlay (48000,128);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> audio (2,128);
    std::vector<double> times;
    const auto start = Clock::now();
    const auto cpu = std::clock();
    for (int b = 0; b < 1125; ++b)
    {
        for (int i = 0; i < 128; ++i)
        {
            const double t = (b*128+i)/48000.;
            const double phase = 2*juce::MathConstants<double>::pi*225*t+.6*std::sin (31*t);
            audio.setSample (0,i,float (.25*std::sin (phase)+.1*std::sin (2*phase)));
            audio.setSample (1,i,float (.21*std::sin (phase)+.075*std::sin (3*phase)));
        }
        const auto begin = Clock::now();
        processor.processBlock (audio,midi);
        times.push_back (std::chrono::duration<double,std::micro> (Clock::now()-begin).count());
        std::this_thread::sleep_until (start+std::chrono::nanoseconds ((b+1)*128000000000LL/48000));
    }
    const double busy = double (std::clock()-cpu)/CLOCKS_PER_SEC;
    std::sort (times.begin(),times.end());
    std::cout << "Total CPU " << busy*100/3 << "% of one core, callback mean "
              << std::accumulate (times.begin(),times.end(),0.)/1125 << " us, p99 "
              << times[1113] << " us\n";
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
        {
            ang::Vibrato vibrato, slide, steady;
            ang::PitchController corrected;
            float error=0;
            for (int i=0;i<400;++i)
            {
                const float cents=.26f*std::sin (juce::MathConstants<float>::twoPi*i/40.f);
                const float keep=vibrato.update (60.12f+cents,60,.005f);
                corrected.meanRatio (-.12f-cents+keep,1,5,0,50);
                if (i>200) error=std::max (error,std::abs (corrected.position+.12f));
                require (std::abs (steady.update (60.18f,60,.005f))<1.e-5f,"Static pitch offset is not vibrato");
                require (std::abs (slide.update (59.6f+.002f*i,60,.005f))<1.e-5f,"Portamento is not vibrato");
            }
            require (error<.015f,"At full vibrato the fast PID corrects the centre within 1.5 cents");
            require (vibrato.update (62.2f,62,.005f)==0,"New notes clear vibrato history");
        }
        if (argc > 1 && juce::String (argv[1]) == "--benchmark") { benchmark(); return 0; }
        const bool fastSweep = argc > 2 && juce::String (argv[1]) == "--vocals-inertia-fast";
        if (fastSweep || (argc > 2 && juce::String (argv[1]) == "--vocals-inertia"))
        {
            for (int i=2; i<argc; ++i)
                for (int inertia : {0,25,50,75,100}) renderVocal (argv[i],fastSweep,inertia);
            return 0;
        }
        const bool fastVocals = argc > 2 && juce::String (argv[1]) == "--vocals-fast";
        if (fastVocals || (argc > 2 && juce::String (argv[1]) == "--vocals"))
        {
            for (int i=2; i<argc; ++i) renderVocal (argv[i],fastVocals);
            return 0;
        }
        verifyOnsetsAndWorkers();
        verifyTracker();
        verifyBypass();
        verifyCustomScales();
        checkVowels();
        ang::Settings s;
        s.lowMorph = 3; s.highMorph = -4;
        require (ang::Engine::morph (44,s)>2.99f && ang::Engine::morph (76,s)<-3.99f
                 && std::abs (ang::Engine::morph (46,s)-1.5f)<.001f
                 && std::abs (ang::Engine::morph (74,s)+2.f)<.001f
                 && std::abs (ang::Engine::morph (48,s))<.001f
                 && std::abs (ang::Engine::morph (72,s))<.001f
                 && std::abs (ang::Engine::morph (60,s))<.001f,"Register boundaries");
        s.lowFade = 1;
        s.highFade = 24;
        require (std::abs (ang::Engine::morph (47.5f,s)-1.5f)<.001f
                 && std::abs (ang::Engine::morph (84,s)+2.f)<.001f
                 && ang::Engine::morph (47,s)>2.99f && ang::Engine::morph (96,s)<-3.99f,
                 "Independent low and high fade widths");
        ANGProcessor p;
        tuning (p);
        if (argc > 1)
        {
            std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
            juce::Slider* gender = nullptr;
            for (auto* child : editor->getChildren())
                if (child->getName() == "BENDER") gender = dynamic_cast<juce::Slider*> (child);
            require (gender && gender->getTextFromValue (-42) == "42%M"
                     && gender->getTextFromValue (75) == "75%F" && gender->getTextFromValue (0) == "Off"
                     && gender->getValueFromText ("42%M") < -41.9 && gender->getValueFromText ("75%F") > 74.9,
                     "Bender readout and typed direction");
            const auto mouse = [&] (float x, float y, float endX)
            {
                const auto pos = juce::Point<float> (x,y) * (float (editor->getWidth())/672.f);
                const auto now = juce::Time::getCurrentTime();
                const auto end = juce::Point<float> (endX,y) * (float (editor->getWidth())/672.f);
                const auto event = [&] (juce::Point<float> at)
                {
                    return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(),at,
                        juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,editor.get(),editor.get(),now,pos,now,1,at != pos);
                };
                editor->mouseDown (event (pos));
                if (end != pos) editor->mouseDrag (event (end));
                editor->mouseUp (event (end));
            };
            const auto click = [&] (float x, float y) { mouse (x,y,x); };
            const auto edge = [&] (const char* id)
            {
                return juce::roundToInt (p.parameters.getRawParameterValue (id)->load());
            };
            const int height = editor->getHeight();
            require (height == 708,"Bender Detail starts collapsed");
            editor->setVisible (true);
            auto* initial = dynamic_cast<juce::Button*> (editor->getComponentAt (50,675));
            require (initial != nullptr,"Collapsed heading is clickable");
            initial->onClick();
            editor.reset();
            editor.reset (p.createEditor());
            require (editor->getHeight()==height+96,"Expanded layout survives editor reopen");
            juce::MemoryBlock saved;
            p.getStateInformation (saved);
            ANGProcessor restored;
            restored.setStateInformation (saved.getData(),int (saved.getSize()));
            std::unique_ptr<juce::AudioProcessorEditor> recalled (restored.createEditor());
            require (recalled->getHeight()==height+96,"Expanded layout survives session recall");
            editor->setVisible (true);
            auto* heading = dynamic_cast<juce::Button*> (editor->getComponentAt (50,675));
            auto* warp = editor->getComponentAt (76,726);
            require (heading && heading->getName()=="Bender Detail" && warp && !warp->isEnabled(),
                     "Inactive detail controls retain a clickable title");
            heading->onClick();
            require (editor->getHeight()==height && !warp->isVisible(),"Collapse Bender Detail");
            set (p,"gender",50);
            heading->onClick();
            require (warp->isEnabled() && warp->isVisible(),"Enable Bender Detail from automation");
            set (p,"gender",0);
            editor->setSize (336,(height+96)/2);
            heading->onClick();
            require (editor->getHeight()==height/2 && editor->getWidth()==336,"Preserve detail zoom");
            p.getStateInformation (saved);
            restored.setStateInformation (saved.getData(),int (saved.getSize()));
            recalled.reset();
            recalled.reset (restored.createEditor());
            require (recalled->getHeight()==height,"Collapsed state survives session recall");
            click (43,300);
            require (p.bankScale (1).rule (61)==ang::Rule::off,"Hit the black key at half size");
            editor->setSize (806,height*6/5);
            click (43,300);
            click (50,330);
            click (50,330);
            require (p.bankScale (1).rule (61)==ang::Rule::down && p.bankScale (1).rule (62)==ang::Rule::up,
                     "Hit black and white keys at full zoom");
            editor->setSize (672,height);
            juce::Thread::sleep (40);
            juce::Timer::callPendingTimersSynchronously();
            auto image = editor->createComponentSnapshot (editor->getLocalBounds());
            juce::FileOutputStream stream {juce::File (argv[1])};
            stream.setPosition (0);
            stream.truncate();
            require (juce::PNGImageFormat().writeImageToStream (image,stream),"PNG export");
            // The preceding render ends on G# major with A#2 as the target.
            const juce::Colour root (0xff136ac3), allowed (0xff9ecfff), target (0xff46dbbf);
            require (image.getPixelAt (101,278)==root && image.getPixelAt (321,278)==target,
                     "Keyboard must show accidental roots and the current pitch target");
            require (image.getPixelAt (41,305).getGreen()>180 && image.getPixelAt (44,305).getGreen()<100
                     && image.getPixelAt (52,319).getGreen()<100 && image.getPixelAt (48,319).getGreen()>180,
                     "Down and up arrows must appear on accidental and natural keys");
            const auto refresh = [&]
            {
                for (int i = 0; i < 6; ++i)
                {
                    juce::Thread::sleep (20);
                    juce::Timer::callPendingTimersSynchronously();
                }
                return editor->createComponentSnapshot (editor->getLocalBounds());
            };
            mouse (204,350,138);
            mouse (475,366,549);
            require (edge ("lowFade")==12 && edge ("highFade")==12 && edge ("low")==48 && edge ("high")==72,
                     "Drag fade endpoints without moving boundaries");
            set (p,"lowFade",4);
            set (p,"highFade",4);
            const auto bass = image.getPixelAt (152,327), treble = image.getPixelAt (548,327);
            refresh();
            const auto idle = refresh();
            int tracePixels = 0;
            for (int y = 116; y < 157; ++y)
                for (int x = 233; x < 634; ++x)
                    if (image.getPixelAt (x,y).getGreen() > 140)
                    {
                        ++tracePixels;
                        require (idle.getPixelAt (x,y)==image.getPixelAt (x,y),"Idle correction trace changed");
                    }
            require (tracePixels > 30,"Expected a visible correction trace");
            require (idle.getPixelAt (321,278)!=target,"Stopped input clears target");
            set (p,"lowFade",24);
            image = refresh();
            require (bass != image.getPixelAt (152,327) && treble == image.getPixelAt (548,327),
                     "Low fade must only change low shading");
            set (p,"lowFade",4);
            set (p,"highFade",24);
            image = refresh();
            require (bass == image.getPixelAt (152,327) && treble != image.getPixelAt (548,327),
                     "High fade must only change high shading");
            set (p,"highFade",4);
            set (p,"low",28);
            set (p,"high",96);
            image = refresh();
            require (bass != image.getPixelAt (152,327) && treble != image.getPixelAt (548,327),
                     "Both morph ranges must follow automated edges");
            const auto edits = p.bankScale (1).edits;
            editor->setSize (336,height/2);
            mouse (65,350,446);
            require (edge ("low")==72 && edge ("high")==96,"Low handle above middle C");
            mouse (644,366,446);
            require (edge ("low")==72 && edge ("high")==72,"Shared boundary");
            editor->setSize (806,height*6/5);
            mouse (446,366,145);
            require (edge ("low")==72 && edge ("high")==37,"High handle below middle C on a black key");
            mouse (446,330,660);
            mouse (145,300,10);
            require (edge ("low")==96 && edge ("high")==24 && edits==p.bankScale (1).edits,
                     "Direct piano drags must clamp at either end without editing the scale");
            click (35,330);
            require (edits!=p.bankScale (1).edits,"Boundary key click must still edit the scale");
            editor->setSize (672,height);
            set (p,"bank",0);
            image = refresh();
            require (image.getPixelAt (35,278)==root && image.getPixelAt (64,332)==allowed,
                     "Keyboard must follow automated bank changes");
            set (p,"scale1",2);
            image = refresh();
            require (image.getPixelAt (64,332)==juce::Colour (0xffc7cdd4) && image.getPixelAt (57,278)==allowed,
                     "Switching C chromatic to C minor must exclude E and include Eb");
            set (p,"root1",2);
            image = refresh();
            require (image.getPixelAt (50,278)==root && image.getPixelAt (35,278)!=root,
                     "Changing the active root must move the tonic highlight");
        }
        verifyParameterRetention<ANGProcessor>();
        require (!streamStability::run<ANGProcessor>() && !streamStability::run<ANGProcessor>(true),"Stream stability");
        std::cout << "ANG checks passed\n";
    }
    catch (const std::exception& error) { std::cerr << error.what() << std::endl; return 1; }
}
