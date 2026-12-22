#pragma once
#include <array>
#include <vector>
#include <cmath>

namespace lan
{
// Additional scattering sections inside Lan's existing eight feedback paths.
class Plate
{
    struct Allpass
    {
        std::vector<float> buffer;
        size_t pos = 0, filled = 0;
        void prepare(double rate, int samples)
        {
            buffer.resize(size_t(std::max(1, int(std::round(rate*samples/48000.)))));
            reset();
        }
        void reset() { pos = filled = 0; }
        float run(float x, float g)
        {
            // Invalidate old data in constant time when leaving Plate.
            const float delayed = filled == buffer.size() ? buffer[pos] : 0.f;
            if (filled < buffer.size()) ++filled;
            const float y = delayed-g*x;
            buffer[pos] = x+g*y;
            if (++pos == buffer.size()) pos = 0;
            return y;
        }
    };
    struct Branch
    {
        Allpass echo;
        std::array<float,6> state {};
        float bass = 0, treble = 0, pole = 0;
    };
    std::array<Branch,8> branches;
    std::array<std::array<Allpass,5>,2> input;
    float low = 0, high = 0;
    bool running = false;
public:
    void prepare(double rate)
    {
        constexpr int lengths[] {43,71,113,173,269,53,83,131,197,293};
        constexpr int returns[] {157,211,239,307,349,397,443,503};
        for (size_t ch=0; ch<2; ++ch)
            for (size_t i=0; i<5; ++i) input[ch][i].prepare(rate,lengths[ch*5+i]);
        for (size_t i=0; i<branches.size(); ++i)
        {
            auto& b = branches[i];
            b.echo.prepare(rate,returns[i]);
            b.pole = float(std::exp(-6.283185307*(470.+95.*double(i))/rate));
        }
        low = float(1-std::exp(-6.283185307*160/rate));
        high = float(1-std::exp(-6.283185307*6200/rate));
        running = true;
        stop();
    }
    void stop()
    {
        if (!running) return;
        running = false;
        for (auto& channel : input) for (auto& section : channel) section.reset();
        for (auto& b : branches)
        {
            b.echo.reset();
            b.state = {};
            b.bass = b.treble = 0;
        }
    }
    float excite(size_t channel, float x)
    {
        running = true;
        for (auto& section : input[channel]) x = section.run(x,.67f);
        return x;
    }
    float reflect(size_t line, float x)
    {
        auto& b = branches[line];
        x = b.echo.run(x,.57f);
        // Stable first-order allpasses delay bass more than treble.
        for (auto& z : b.state)
        {
            const float y = z-b.pole*x;
            z = x+b.pole*y;
            x = y;
        }
        b.bass += low*(x-b.bass);
        x -= .09f*b.bass;
        b.treble += high*(x-b.treble);
        return x+.12f*(b.treble-x);
    }
    double delay(size_t line) const { return double(branches[line].echo.buffer.size()); }
};
}
