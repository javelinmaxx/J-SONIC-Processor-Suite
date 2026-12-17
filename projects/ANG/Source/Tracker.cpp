#include "Tracker.h"
#include <BinaryData.h>
#include <juce_core/juce_core.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <numeric>

namespace ang
{
// Each job owns its activations. Only the trained weights are shared.
struct Tracker::Network
{
    explicit Network (const float* model) : weights (model) {}
    const float* weights;
    std::vector<float> a = std::vector<float> (16384), b = std::vector<float> (16384);
    float neuralHz = 0, confidence = 0;

    // Process four rows together to reuse each weight across four inputs.
    // Zero padding is explicit so the inner multiply-add stays branch free.
    template<int Out>
    void convolve (int stride, int begin, int end)
    {
        const float* bias = layer + kernel*Out;
        for (int row = begin; row < end; row += 4)
        {
            alignas(64) float sums[4][size_t (Out)];
            for (auto& sum : sums) std::copy_n (bias,Out,sum);
            const auto* input = padded.data()+row*stride;
            for (int j = 0; j < kernel; ++j)
            {
                const float* w = layer+j*Out;
                const float x0 = input[j], x1 = input[j+stride];
                const float x2 = input[j+2*stride], x3 = input[j+3*stride];
                for (int k = 0; k < Out; ++k)
                {
                    sums[0][k] += x0*w[k];
                    sums[1][k] += x1*w[k];
                    sums[2][k] += x2*w[k];
                    sums[3][k] += x3*w[k];
                }
            }
            for (int r : {0,2})
                for (int k = 0; k < Out; ++k)
                {
                    const auto activate = [&] (float x) { return std::max (0.f,x)*bias[Out+k]+bias[2*Out+k]; };
                    b[size_t ((row+r)/2*Out+k)] = std::max (activate (sums[r][k]),activate (sums[r+1][k]));
                }
        }
    }

    std::array<float, 24576> padded {};
    int stage = 0, kernel = 0;
    const float* layer = nullptr;
    void rows (int begin, int end)
    {
        switch (stage)
        {
            case 0: convolve<128> (4,begin,end); break;
            case 1: convolve<16> (128,begin,end); break;
            case 2: case 3: convolve<16> (16,begin,end); break;
            case 4: convolve<32> (16,begin,end); break;
            case 5: convolve<64> (32,begin,end); break;
        }
    }

    struct Helper : juce::Thread
    {
        explicit Helper (Network& net) : Thread ("ANG pitch convolution"), job (net) {}
        Network& job;
        juce::WaitableEvent finished;
        void run() override
        {
            while (wait (-1) && !threadShouldExit())
            {
                const int end = 256 >> job.stage;
                job.rows (end/2,end);
                finished.signal();
            }
        }
    };

    void infer (Helper* helper)
    {
        constexpr int channels[] {1,128,16,16,16,32,64};
        layer = weights;
        for (stage = 0; stage < 6; ++stage)
        {
            const int in = channels[stage], count = 256 >> stage;
            kernel = (stage == 0 ? 512 : 64)*in;
            const int left = (stage == 0 ? 254 : 31)*in;
            const int length = stage == 0 ? 1024 : count*in;
            std::fill_n (padded.data(),left,0.f);
            std::copy_n (a.data(),length,padded.data()+left);
            std::fill_n (padded.data()+left+length,kernel-left,0.f);
            if (helper && stage < 2)
            {
                helper->notify();
                rows (0,count/2);
                helper->finished.wait();
            }
            else rows (0,count);
            a.swap (b);
            layer += (kernel+3)*channels[stage+1];
        }
        decode();
    }
    void decode();
};

void Tracker::Network::decode()
{
    std::array<float,360> salience;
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

// Only workers wait for one another. The audio thread owns the mailbox
// until submission and acquires it again only after completion.
struct Tracker::Workers : juce::Thread
{
    explicit Workers (const float* model) : Thread ("ANG pitch tracker"), job (model), helper (job) {}
    Network job;
    Network::Helper helper;
    std::atomic<bool> busy {false};
    ~Workers() override
    {
        stopThread (-1);
        helper.stopThread (-1);
    }
    void run() override
    {
        while (wait (-1) && !threadShouldExit())
        {
            job.infer (&helper);
            busy.store (false,std::memory_order_release);
        }
    }
};

void Tracker::prepare (double rate, bool threaded)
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
    sync = std::make_shared<Network> (model.data());
    if (threaded)
    {
        workers = std::make_shared<Workers> (model.data());
        if (!workers->helper.startThread() || !workers->startThread()) workers.reset();
    }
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
    ++samples;
    // Publish at a fixed 22 ms offset, independent of callback size and
    // worker speed. Late jobs never overwrite a more recent pitch decision.
    if (samples < 864) return;
    auto* async = offline ? nullptr : workers.get();
    if (samples == 864 && pending)
    {
        pending = false;
        if (async && async->busy.load (std::memory_order_acquire))
        {
            confidence = neuralHz = 0;
            return;
        }
        const auto& job = async ? async->job : *sync;
        confidence = job.confidence;
        neuralHz = job.neuralHz;
    }
    if (samples < 1024) return;
    samples = 512;
    if (async && async->busy.load (std::memory_order_acquire)) return;
    auto& job = async ? async->job : *sync;
    const auto* frame = history.data() + cursor;
    const float mean = std::accumulate (frame, frame + 1024, 0.f) / 1024;
    float variance = 0;
    for (int i = 0; i < 1024; ++i)
    {
        const float y = frame[i] - mean;
        job.a[size_t (i)] = y;
        variance += y * y;
    }
    if (variance < 1.e-6f) { confidence = neuralHz = 0; return; }
    const float norm = std::sqrt (1023 / variance);
    for (int i = 0; i < 1024; ++i) job.a[size_t (i)] *= norm;
    pending = true;
    if (async)
    {
        async->busy.store (true,std::memory_order_release);
        async->notify();
    }
    else job.infer (nullptr);
}

float Tracker::estimate() noexcept
{
    // Normalised square difference with local peak interpolation. Prefer
    // the earliest strong period unless the network supports a longer one.
    std::array<float, 258> score {};
    const auto* frame = history.data() + cursor + 384;
    const float mean = std::accumulate (frame, frame + 640, 0.f) / 640;
    // Centre the window once. Independent accumulators allow SIMD across
    // samples without changing the lag resolution of the pitch estimate.
    alignas(64) float centred[640];
    for (int i = 0; i < 640; ++i) centred[i] = frame[i]-mean;
    float best = 0;
    for (int lag = 11; lag <= 257; ++lag)
    {
        float dot[4] {}, energy[4] {};
        for (int j = 0; j < 380; j += 4)
            for (int k = 0; k < 4; ++k)
            {
                const float x = centred[j+k], y = centred[j+k+lag];
                dot[k] += x*y;
                energy[k] += x*x+y*y;
            }
        score[size_t (lag)] = 2*std::accumulate (dot,dot+4,0.f)
                             / std::accumulate (energy,energy+4,1.e-6f);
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
