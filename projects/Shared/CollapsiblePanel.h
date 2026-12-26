#pragma once
#include "EditorScaling.h"

// All coordinates are in the editor's original design space. Reuse the same
// mapping for JUCE controls, custom graphics and partial display invalidations.
class CollapsiblePanel
{
    using Rect = juce::Rectangle<int>;
    using State = juce::AudioProcessorValueTreeState;
    static constexpr int bar = 34;

public:
    struct Section
    {
        const char* name;
        Rect bounds;
        int buttonX = 0, buttonY = 7; // optional header placement
        bool output = false;
        bool fixedRow = false; // a neighbour must remain visible
    };
    struct MeterColumn
    {
        int left, top, bottom, minimum;
    };

    void enable (juce::AudioProcessorEditor& editor, State& state, int width, int height,
                 std::initializer_list<Section> sections, MeterColumn meter = {})
    {
        owner = &editor;
        designWidth = width;
        fullHeight = height;
        side = meter;
        for (auto* c : editor.getChildren()) controls.push_back (c);
        for (auto spec : sections)
        {
            auto& item = *items.emplace_back (std::make_unique<Item> (spec));
            auto& button = item.button;
            button.setComponentID ("fold-" + juce::String (spec.name));
            button.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff293039));
            button.setColour (juce::TextButton::textColourOffId, juce::Colour (0xfff0f4fa));
            editor.addAndMakeVisible (button);
            const juce::Identifier key ("fold" + juce::String (spec.name).retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"));
            item.closed = bool (state.state.getProperty (key, false));
            button.onClick = [this, &item, &state, key]
            {
                item.closed = !item.closed;
                state.state.setProperty (key, item.closed, nullptr);
                resize (fullHeight);
                owner->getAudioProcessor()->updateHostDisplay (
                    juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true));
            };
            if (spec.output)
            {
                // StageLookAndFeel draws vertical faders only.
                output.setLookAndFeel (&juce::LookAndFeel::getDefaultLookAndFeel());
                output.setName ("Output");
                output.setTooltip ("Adjusts the final output gain.");
                output.setSliderStyle (juce::Slider::LinearHorizontal);
                output.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 20);
                output.setTextValueSuffix (" dB");
                editor.addChildComponent (output);
                link = std::make_unique<State::SliderAttachment> (state, "output", output);
            }
        }
        calculate();
        editorScaling::enable (editor, width, visibleHeight);
    }

    bool open (size_t index) const { return index >= items.size() || !items[index]->closed; }

    void resize (int height)
    {
        if (!owner) return;
        fullHeight = height;
        calculate();
        const int w = owner->getWidth();
        owner->getConstrainer()->setFixedAspectRatio (double (designWidth) / visibleHeight);
        owner->setResizeLimits (designWidth/2, visibleHeight/2, juce::roundToInt (designWidth*1.2),
                                juce::roundToInt (visibleHeight*1.2));
        const int h = juce::roundToInt (double (w)*visibleHeight/designWidth);
        if (owner->getWidth() == w && owner->getHeight() == h) owner->resized();
        else owner->setSize (w, h);
        owner->repaint();
    }

    juce::AffineTransform scale() const
    {
        return editorScaling::transform (*owner, designWidth, visibleHeight);
    }

    void layout()
    {
        const auto zoom = scale();
        for (auto* c : controls)
        {
            const auto centre = c->getBounds().getCentre();
            const bool hide = hidden.containsPoint (centre);
            if (hide && c->isVisible())
            {
                suppressed.addIfNotAlreadyThere (c);
                c->setVisible (false);
            }
            else if (!hide && suppressed.removeFirstMatchingValue (c) >= 0)
                c->setVisible (true);
            c->setTransform (mapping (centre).followedBy (zoom));
        }
        for (auto& item : items)
        {
            auto& b = item->button;
            const auto& s = item->spec;
            const bool besideMeter = side.left && s.bounds.getX() >= side.left;
            const int dy = besideMeter ? visibleHeight-fullHeight+meterExtension : -offset (s.bounds.getY());
            const auto r = s.bounds.translated (0, dy);
            const juce::String name (s.name);
            b.setButtonText (item->closed ? "+   " + name : juce::String::charToString (0x2212));
            b.setTitle ((item->closed ? "Expand " : "Collapse ") + name);
            b.setTooltip (b.getTitle() + ".");
            auto bounds = r.withHeight (bar).reduced (2, 3);
            if (s.output)
            {
                output.setVisible (item->closed);
                output.setBounds (bounds.removeFromRight (174).reduced (4, 2));
                output.setTransform (zoom);
            }
            if (!item->closed)
                bounds = { s.buttonX ? s.buttonX : r.getRight()-31, r.getY()+s.buttonY, 22, 18 };
            b.setBounds (bounds);
            b.setTransform (zoom);
        }
    }

    Rect repaintArea (Rect area) const
    {
        if (!owner || hidden.containsRectangle (area)) return {};
        return area.toFloat().transformedBy (mapping (area.getCentre()).followedBy (scale()))
                   .expanded (2.f).getSmallestIntegerContainer();
    }

    template<class Paint>
    void paint (juce::Graphics& g, Paint draw) const
    {
        juce::Graphics::ScopedSaveState saved (g);
        g.addTransform (scale());
        if (hidden.isEmpty()) { draw(); return; }
        const auto render = [&] (Rect source)
        {
            if (source.isEmpty()) return;
            juce::Graphics::ScopedSaveState state (g);
            g.addTransform (mapping (source.getCentre()));
            if (!g.reduceClipRegion (source)) return;
            for (const auto& r : hidden) g.excludeClipRegion (r);
            if (!g.isClipEmpty()) draw();
        };
        int y = 0;
        const int w = side.left ? side.left : designWidth;
        for (auto cut : cuts)
        {
            render ({0, y, w, cut.getY()-y});
            y = cut.getBottom();
        }
        render ({0, y, w, fullHeight-y});
        if (side.left)
        {
            render ({w, 0, designWidth-w, side.top});
            render ({w, side.top, designWidth-w, side.bottom-side.top});
            const int bottom = side.bottom + meterExtension;
            render ({w, bottom, designWidth-w, fullHeight-bottom});
        }
    }

private:
    struct Item
    {
        explicit Item (Section s) : spec (s) {}
        Section spec;
        juce::TextButton button;
        bool closed = false;
    };
    // Sections sharing a row release its height only when both are closed.
    void calculate()
    {
        cuts.clear();
        hidden.clear();
        meterExtension = 0;
        for (const auto& i : items)
        {
            if (!i->closed) continue;
            const auto r = i->spec.bounds;
            hidden.add (r);
            if (side.left && r.getX() >= side.left)
            {
                // Give a closed row below the meter back to the history plot.
                meterExtension += r.getHeight()-bar;
                continue;
            }
            if (i->spec.fixedRow) continue;
            if (std::any_of (items.begin(), items.end(), [&] (const auto& j)
                { return !j->closed && j->spec.bounds.getY() == r.getY(); })) continue;
            if (cuts.empty() || cuts.back().getBottom() != r.getBottom())
                cuts.push_back (r.withTrimmedTop (bar));
        }
        visibleHeight = std::max (side.minimum, fullHeight-offset (fullHeight));
    }

    int offset (int y) const
    {
        int result = 0;
        for (auto cut : cuts) if (y >= cut.getBottom()) result += cut.getHeight();
        return result;
    }

    juce::AffineTransform mapping (juce::Point<int> point) const
    {
        if (side.left && point.x >= side.left)
        {
            const float shrink = float (fullHeight-visibleHeight);
            if (point.y < side.top) return {};
            if (point.y >= side.bottom) return juce::AffineTransform::translation (0, -shrink);
            return juce::AffineTransform::scale (1.f, 1.f-(shrink-meterExtension)/(side.bottom-side.top), 0.f, float (side.top));
        }
        return juce::AffineTransform::translation (0, float (-offset (point.y)));
    }

    juce::AudioProcessorEditor* owner = nullptr;
    int designWidth = 0, fullHeight = 0, visibleHeight = 0;
    MeterColumn side {};
    int meterExtension = 0;
    std::vector<std::unique_ptr<Item>> items;
    std::vector<juce::Component*> controls;
    juce::Array<juce::Component*> suppressed;
    juce::RectangleList<int> hidden;
    std::vector<Rect> cuts;
    juce::Slider output;
    std::unique_ptr<State::SliderAttachment> link;
};
