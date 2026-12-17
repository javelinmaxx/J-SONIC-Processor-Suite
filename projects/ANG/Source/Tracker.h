#pragma once
#include <array>
#include <vector>

namespace ang
{
// CREPE Tiny proposes a pitch contour. A shorter periodicity window refines
// the frequency and follows fast note changes without waiting for inference.
class Tracker
{
public:
    void prepare (double sampleRate);
    void push (float x) noexcept;
    float estimate() noexcept;
    float neuralHz = 0, confidence = 0, periodicity = 0;
private:
    void tick (float x) noexcept;
    void infer() noexcept;
    void decode() noexcept;
    double step = 0, clock = 0;
    float filter = 0, previous = 0;
    std::array<float, 4> low {};
    std::array<float, 2048> history {};
    int cursor = 0, samples = 0, stage = -1, row = 0, tap = 0;
    std::vector<float> a, b;
    const float* weights = nullptr;
    const float* layer = nullptr;
    std::array<float, 128> sums {};
    std::array<float, 360> salience {};
};
}
