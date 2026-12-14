#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>

namespace panelSurface
{
inline void drawHeaderHardware (juce::Graphics& g, int width)
{
    if (! g.clipRegionIntersects ({ 0, 4, width, 13 })) return;
    juce::Graphics::ScopedSaveState saved (g);
    g.setColour (juce::Colours::black.withAlpha (0.48f));
    g.drawHorizontalLine (9, 21.f, float (width - 21));
    g.setColour (juce::Colours::white.withAlpha (0.09f));
    g.drawHorizontalLine (10, 21.f, float (width - 21));

    for (float x : { 11.f, float (width - 11) })
    {
        const auto head = juce::Rectangle<float> (x - 4.f, 6.f, 8.f, 8.f);
        g.setColour (juce::Colour (0xff08090c));
        g.fillEllipse (head.expanded (1.3f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffa6abb1), head.getTopLeft(),
                                                juce::Colour (0xff30343b), head.getBottomRight(), false));
        g.fillEllipse (head);
        const auto slope = x < 12.f ? 1.6f : -1.1f;
        g.setColour (juce::Colours::white.withAlpha (0.32f));
        g.drawLine (x - 2.5f, 10.7f - slope, x + 2.5f, 10.7f + slope, 1.f);
        g.setColour (juce::Colour (0xff17191d));
        g.drawLine (x - 2.5f, 10.f - slope, x + 2.5f, 10.f + slope, 1.35f);
    }
}

inline void drawBeveledPanel (juce::Graphics& g, juce::Rectangle<float> bounds,
                             float radius, juce::Colour material, juce::Colour edge)
{
    radius = std::min (radius, 8.0f);
    g.setColour (juce::Colours::black.withAlpha (0.32f));
    g.fillRoundedRectangle (bounds.translated (0, 2), radius);
    const auto base = material.interpolatedWith (juce::Colour (0xff0f121b), 0.24f);
    g.setGradientFill (juce::ColourGradient (base.brighter (0.055f), bounds.getTopLeft(),
                                            base.darker (0.09f), bounds.getBottomRight(), false));
    g.fillRoundedRectangle (bounds, radius);
    const auto light = edge.interpolatedWith (juce::Colours::white, 0.4f);
    g.setGradientFill (juce::ColourGradient (light.withAlpha (0.52f), bounds.getTopLeft(),
                                            edge.withAlpha (0.22f), bounds.getBottomLeft(), false));
    g.drawRoundedRectangle (bounds.reduced (0.5f), radius, 1.f);
}

// Concentric strokes keep the glow local to the path and the dirty region.
inline void glow (juce::Graphics& g, const juce::Path& path, juce::Colour colour, float width)
{
    const auto stroke = [&] (float size, juce::Colour tint)
    {
        g.setColour (tint);
        g.strokePath (path, juce::PathStrokeType (size, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    };
    stroke (width + 7.f, colour.withMultipliedAlpha (0.085f));
    stroke (width + 3.f, colour.withMultipliedAlpha (0.19f));
    stroke (width, colour.brighter (0.12f));
}

// A single grain image is rotated with the dial, as a physical face would be.
inline const juce::Image& knobNoise()
{
    static const auto noise = []
    {
        juce::Image image (juce::Image::ARGB, 128, 128, true);
        auto state = 0x873b5e29u;
        for (int y = 0; y < 128; ++y)
            for (int x = 0; x < 128; ++x)
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            // Black with variable coverage multiplies the face by (1 - alpha).
            // Two uniform samples concentrate the grain around 1.2%, peaking at 2.4%.
            const auto depth = (state & 3u) + ((state >> 8) & 3u);
            image.setPixelAt (x, y, juce::Colours::black.withAlpha (static_cast<juce::uint8> (depth)));
        }
        return image;
    }();
    return noise;
}

inline void drawMetalKnobFace (juce::Graphics& g, juce::Rectangle<float> dial,
                              juce::Colour top, juce::Colour bottom, juce::Colour rim, float angle)
{
    const auto material = top.withAlpha (1.f).interpolatedWith (bottom.withAlpha (1.f), 0.5f);
    g.setGradientFill (juce::ColourGradient (material.interpolatedWith (top, 0.12f), dial.getTopLeft(),
                                            material.interpolatedWith (bottom, 0.12f), dial.getBottomLeft(), false));
    g.fillEllipse (dial);
    const auto sheen = dial.reduced (1.2f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.19f), sheen.getTopLeft(),
                                            juce::Colours::black.withAlpha (0.13f), sheen.getBottomRight(), false));
    g.fillEllipse (sheen);
    juce::Path clip;
    clip.addEllipse (dial);
    g.saveState();
    g.addTransform (juce::AffineTransform::rotation (angle, dial.getCentreX(), dial.getCentreY()));
    g.reduceClipRegion (clip);
    g.drawImageWithin (knobNoise(), juce::roundToInt (dial.getX()), juce::roundToInt (dial.getY()),
                       juce::roundToInt (dial.getWidth()), juce::roundToInt (dial.getHeight()),
                       juce::RectanglePlacement::stretchToFit);
    g.restoreState();
    g.setColour (rim.withAlpha (0.82f));
    g.drawEllipse (dial, 1.25f);
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.drawEllipse (dial.reduced (1.8f), 0.8f);
}
}
