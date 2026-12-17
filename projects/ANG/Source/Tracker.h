#pragma once
#include <array>
#include <memory>

namespace ang
{
// CREPE Tiny proposes a pitch contour. A shorter periodicity window refines
// the frequency and follows fast note changes without waiting for inference.
class Tracker
{
public:
    void prepare (double sampleRate, bool threaded = false);
    void release() { workers.reset(); }
    void setOffline (bool value) { if (offline != value) pending = false; offline = value; }
    void push (float x) noexcept;
    float estimate() noexcept;
    float neuralHz = 0, confidence = 0, periodicity = 0;
private:
    void tick (float x) noexcept;
    struct Network;
    struct Workers;
    std::shared_ptr<Network> sync;
    std::shared_ptr<Workers> workers;
    bool pending = false, offline = false;
    double step = 0, clock = 0;
    float filter = 0, previous = 0;
    std::array<float, 4> low {};
    std::array<float, 2048> history {};
    int cursor = 0, samples = 0;
};
}
