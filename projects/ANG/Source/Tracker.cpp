#include "Tracker.h"
#include <BinaryData.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <numeric>

namespace ang
{
void Tracker::prepare (double rate)
{
    *this = Tracker {};
    step = 16000.0 / rate;
    filter = float (1 - std::exp (-6.283185307 * 6000 / rate));
    // Copy once for float alignment. All instances share immutable kernels.
    static const auto model = []
    {
        static_assert (angModel::tiny_binSize == 1946208);
        std::vector<float> data (angModel::tiny_binSize / sizeof (float));
        std::memcpy (data.data(), angModel::tiny_bin, angModel::tiny_binSize);
        return data;
    }();
    weights = model.data();
    a.resize (16384);
    b.resize (16384);
}

void Tracker::push (float x) noexcept
{
    for (auto& state : low) { state += filter * (x - state); x = state; }
    clock += step;
    while (clock >= 1)
    {
        clock -= 1;
        tick (x + float (clock / step) * (previous - x));
    }
    previous = x;
}

void Tracker::tick (float x) noexcept
{
    history[size_t (cursor)] = history[size_t (cursor + 1024)] = x;
    cursor = (cursor + 1) % 1024;
    if (++samples >= 1024 && stage < 0)
    {
        samples = 512;
        const auto* frame = history.data() + cursor;
        const float mean = std::accumulate (frame, frame + 1024, 0.f) / 1024;
        float variance = 0;
        for (int i = 0; i < 1024; ++i)
        {
            const float y = frame[i] - mean;
            a[size_t (i)] = y;
            variance += y * y;
        }
        if (variance < 1.e-6f) { confidence = neuralHz = 0; return; }
        const float norm = std::sqrt (1023 / variance);
        for (int i = 0; i < 1024; ++i) a[size_t (i)] *= norm;
        stage = row = tap = 0;
        layer = weights;
    }
    if (stage >= 0) infer();
}

// Bound work per 16 kHz input sample instead of running a whole network
// in a single audio callback. Activations are time-major, channels contiguous.
void Tracker::infer() noexcept
{
    constexpr int channels[] {1,128,16,16,16,32,64};
    int budget = 98304;
    while (stage < 6)
    {
        const int length = stage == 0 ? 1024 : 256 >> stage;
        const int output = 256 >> stage;
        const int in = channels[stage], out = channels[stage + 1];
        const int kernel = (stage == 0 ? 512 : 64) * in;
        const int start = (stage == 0 ? row * 4 - 254 : row - 31) * in;
        const float* bias = layer + kernel * out;
        if (tap == 0) std::copy_n (bias, out, sums.data());
        tap = std::max (tap, -start);
        const int end = std::min (kernel, length * in - start);
        const int limit = std::min (end, tap + budget / out);
        for (; tap < limit; ++tap)
        {
            const float value = a[size_t (start + tap)];
            const float* w = layer + tap * out;
            for (int c = 0; c < out; ++c) sums[size_t (c)] += w[c] * value;
            budget -= out;
        }
        if (tap < end) return;
        tap = 0;
        for (int c = 0; c < out; ++c)
        {
            const auto value = std::max (0.f, sums[size_t (c)]) * bias[out+c] + bias[2*out+c];
            auto& pooled = b[size_t ((row / 2) * out + c)];
            pooled = row % 2 ? std::max (pooled, value) : value;
        }
        if (++row == output)
        {
            row = 0;
            a.swap (b);
            layer = bias + 3 * out;
            ++stage;
        }
        if (budget < 256) return;
    }
    decode();
    stage = -1;
}

void Tracker::decode() noexcept
{
    for (int i = 0; i < 360; ++i)
    {
        float sum = layer[360*256+i];
        for (int j = 0; j < 256; ++j) sum += layer[i*256+j] * a[size_t (j)];
        salience[size_t (i)] = 1 / (1 + std::exp (-sum));
    }
    const int peak = int (std::max_element (salience.begin(), salience.end()) - salience.begin());
    confidence = salience[size_t (peak)];
    float bins = 0, total = 0;
    for (int i = std::max (0, peak-4); i <= std::min (359, peak+4); ++i)
    {
        bins += float (i) * salience[size_t (i)];
        total += salience[size_t (i)];
    }
    neuralHz = 10 * std::exp2 ((1997.3794f + 20 * bins / std::max (total, 1.e-9f)) / 1200);
}

float Tracker::estimate() noexcept
{
    // Normalised square difference with local peak interpolation. Prefer
    // the earliest strong period unless the network supports a longer one.
    std::array<float, 258> score {};
    const auto* frame = history.data() + cursor + 384;
    const float mean = std::accumulate (frame, frame + 640, 0.f) / 640;
    float best = 0;
    for (int lag = 11; lag <= 257; ++lag)
    {
        float dot = 0, energy = 0;
        for (int j = 0; j < 380; ++j)
        {
            const float x = frame[j] - mean, y = frame[j + lag] - mean;
            dot += x * y;
            energy += x*x + y*y;
        }
        score[size_t (lag)] = 2 * dot / (energy + 1.e-6f);
        best = std::max (best, score[size_t (lag)]);
    }
    periodicity = 0;
    if (best < .58f) return 0;
    float winner = 0, hz = 0;
    for (size_t lag = 12; lag <= 256; ++lag)
    {
        const float l = score[lag-1], m = score[lag], r = score[lag+1];
        if (m < l || m <= r || m < best * .86f) continue;
        const float f = 16000 / (float (lag) + .5f*(r-l)/std::max (1.e-8f, 2*m-l-r));
        const bool supported = confidence > .45f && std::abs (neuralHz - f) < f*.045f;
        const float rank = m + (supported ? .09f : 0.f);
        if (rank > winner) { winner = rank + .075f; hz = f; periodicity = m; }
    }
    return hz;
}
}
