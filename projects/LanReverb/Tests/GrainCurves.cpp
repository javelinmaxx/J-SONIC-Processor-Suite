// Build against each revision's engine. Write stereo energy in 10 ms bins.
#include "../../Shared/DSP/ReverbEngine.h"
#include <iomanip>
#include <iostream>

int main()
{
    juce::ScopedNoDenormals noDenormals;
    constexpr int rate = 48000, block = 128, bin = rate / 100;
    std::cout << std::setprecision(12) << "mode,grain_percent,start_ms,energy\n";
    for (const auto mode : { "Classic", "Bloom", "Plate" })
        for (int grain = 0; grain <= 100; grain += 25)
        {
            lan::Settings s;
            s.plate = std::string(mode) == "Plate";
            s.bloom = std::string(mode) == "Bloom";
            s.automatic = false;
            s.predelayMs = 0;
            s.mix = 1;
            s.grain = grain / 100.f;
            lan::ReverbEngine engine;
            engine.prepare(rate, false);
            juce::AudioBuffer<float> audio(2, block);
            double energy = 0;
            for (int at = 0; at < 40 * rate; at += block)
            {
                audio.clear();
                if (at == 0)
                    for (int ch = 0; ch < 2; ++ch)
                        audio.setSample(ch, 0, .8f);
                engine.process(audio, s);
                for (int i = 0; i < block; ++i)
                {
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        const double sample = audio.getSample(ch, i);
                        energy += sample * sample;
                    }
                    if ((at + i + 1) % bin == 0)
                    {
                        if (!std::isfinite(energy)) return 1;
                        std::cout << mode << ',' << grain << ',' << (at + i) / bin * 10 << ',' << energy << '\n';
                        energy = 0;
                    }
                }
            }
        }
}
