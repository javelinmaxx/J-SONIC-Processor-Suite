#pragma once
#include "Tracker.h"
#include "../../KuoStereo/Source/VelvetStage.h"
#include "../../XuanPhase/Source/PhaseEngine.h"

namespace ang
{
enum class Rule { inherit, on, off, down, up };
struct Scale
{
    int key = 0, scale = 0;
    std::array<Rule,12> edits {};
    size_t degree (int note) const { return size_t (((note-key)%12+12)%12); }
    Rule rule (int note) const;
    int nearest (float midi, int previous = -1) const;
};

struct Settings : Scale
{
    float amount = 100, speed = 35, curve = 0, separation = 55, transient = 70, phase = 20;
    float preserve = 100, formantShift = 0, low = 48, high = 72, lowMorph = 0, highMorph = 0;
    float lowFade = 4, highFade = 4;
    float inertia = 50, pitchShift = 0, gender = 0;
    float warp = 100, bandwidth = 0, glottal = 60, registerFollow = 75, breath = 0, levelMatch = 100;
    float mix = 100, output = 0;
    bool bypass = false;
};

struct PitchController
{
    float position = 0, velocity = 0, integral = 0;
    float meanRatio (float goal, float age, float duration, float curve, float inertia);
    float advance (float goal, float duration, float inertia);
};

struct PitchAdvice
{
    float centre = 0, variance = 0, observations = 0, gap = 0;
    int update (float midi, float seconds);
};

class Engine
{
public:
    int prepare (double rate, bool threaded = false);
    void release() { tracker.release(); }
    void setOffline (bool value) { tracker.setOffline (value); }
    static float onsetStep (float age, float step, float curve);
    void process (juce::AudioBuffer<float>&, const Settings&);
    static float morph (float midi, const Settings&);
    std::atomic<float> detected {0}, correction {0}, guard {0};
    std::atomic<float> activeMs {35};
    std::atomic<unsigned> frames {0};
    std::atomic<int> target {-1}, traceHead {0};
    std::array<std::atomic<float>,120> trace {};
    Engine() { for (auto& point : trace) point = -9999; }
private:
    friend struct RidgeTest;
    using Complex = std::complex<float>;
    static constexpr int chunk = 512;
    using Oversampling = juce::dsp::Oversampling<float>;
    std::unique_ptr<Oversampling> oversampling;
    size_t referencePos = 0;
    struct Channel
    {
        std::vector<float> dry, ola, reference;
        std::array<float,chunk> original {};
        std::vector<Complex> bins, shifted;
    };
    std::array<Channel, 2> channels;
    std::unique_ptr<juce::dsp::FFT> fft;
    Tracker tracker;
    kuo::VelvetStage detector;
    juce::SmoothedValue<float> wet, gain;
    float retuneMs = 35;
    int recommendedMs = 0;
    PitchAdvice advice;
    PitchController controller;
    float targetAge = 0;
    float rate = 48000, delta = 0, rotation = 0, protection = 0;
    int n = 0, hop = 0, pos = 0, remaining = 0, onsetAge = 0, locked = -1;
    int traceSamples = 0;
    bool tracePaused = true;
    float visualCorrection = 0;
    bool wasOnset = false;
    std::vector<float> window, envelope, energy, magnitudes, phaseCorrection;
    std::vector<Complex> scratch;
    float matchGain = 1;
    std::vector<float> benderGain;
    float previousSpacing = 0;
    std::vector<float> trail, nextTrail, mask;
    void separate (int, float, float);
    void frame (int count, const Settings&);
    void analysePhase (float depth);
};
}
