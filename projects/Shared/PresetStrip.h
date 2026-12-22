#pragma once
#include "ControlMigration.h"
#include "EffectPresets.h"
#include <cmath>

namespace suitePresets
{
using State = juce::AudioProcessorValueTreeState;
inline void stripComparison (juce::ValueTree& state)
{
    state.removeProperty ("compareB", nullptr);
    state.removeProperty ("compareOther", nullptr);
}

inline void preserveComparison (juce::ValueTree& sound, const juce::ValueTree& session)
{
    stripComparison (sound);
    for (auto key : {"compareB", "compareOther"})
        if (session.hasProperty (key)) sound.setProperty (key, session[key], nullptr);
}

// The live host parameters are the selected side. Only the inactive side needs
// an extra snapshot, so automation and edits are captured even after reopening.
class Library
{
public:
    explicit Library (State& parameters)
        : state (parameters), type (state.state.getType().toString()), sounds (factory (type)) {}

    bool isB() const { return (bool) state.state["compareB"]; }
    juce::String name() const { return state.state.getProperty ("effectName", "Init").toString(); }
    juce::String snapshot() const
    {
        auto sound = state.copyState();
        stripComparison (sound);
        return sound.toXmlString();
    }

    bool apply (const juce::String& data, bool swap = false)
    {
        if (data.length() > 262144 || ! data.contains (type) || data.contains ("<!")) return false;
        const auto incoming = migrateControls (juce::ValueTree::fromXml (data));
        if (! incoming.isValid() || incoming.getType().toString() != type) return false;
        auto next = state.copyState();
        for (auto child : next)
        {
            auto id = child["id"].toString();
            auto* parameter = state.getParameter (id);
            if (parameter == nullptr || id == "bypass") continue;
            const auto item = incoming.getChildWithProperty ("id", id);
            // Supply the original defaults for controls added after older presets were saved.
            if (! item.isValid() && ((type == "LanReverbState" && (id == "plate" || id == "grain"))
                || (type == "RenTransformerState" && id == "material")
                || (type == "RenTapeState" && id == "tapeType")
                || (type == "YinyangCompressorState" && id == "scMonitor")
                || (type == "ZaoDriveState" && id == "driveTilt")
                || (type == "KuoStereoState" && id.startsWith ("balance"))
                || (type == "ShunDeEsserState" && (id=="frequencyB" || id=="qB" || id=="levelB" || id=="breath" || id=="breathThreshold"))
                || (type == "ANGState"
                && (id.startsWith ("noteRule") || id=="vibrato" || id == "curve" || id == "formantShift"
                    || id == "lowFade" || id == "highFade" || id == "inertia" || id == "pitchShift" || id == "gender"
                    || id == "warp" || id == "bandwidth" || id == "glottal" || id == "registerFollow"
                    || id == "breath" || id == "levelMatch"))))
            {
                child.setProperty ("value", parameter->convertFrom0to1 (parameter->getDefaultValue()), nullptr);
                continue;
            }
            if (! item.hasProperty ("value")) return false;
            const auto value = item["value"].toString();
            const auto number = value.getFloatValue();
            const auto& range = parameter->getNormalisableRange();
            if (! value.containsOnly ("0123456789.eE+-") || ! value.containsAnyOf ("0123456789")
                || ! std::isfinite (number) || number < range.start || number > range.end) return false;
            child.setProperty ("value", number, nullptr);
        }
        for (auto key : {"effectName", "effectPath", "qinPresetName", "qinPresetKind", "qinPresetPath"})
        {
            next.removeProperty (key, nullptr);
            if (incoming.hasProperty (key)) next.setProperty (key, incoming[key], nullptr);
        }
        if (swap)
        {
            next.setProperty ("compareOther", snapshot(), nullptr);
            next.setProperty ("compareB", ! isB(), nullptr);
        }
        state.replaceState (next);
        return true;
    }

    void copyAcross() { state.state.setProperty ("compareOther", snapshot(), nullptr); }
    bool select (bool b)
    {
        if (b == isB()) return true;
        const auto other = state.state["compareOther"].toString();
        return apply (other.isEmpty() ? snapshot() : other, true);
    }

    void load (const Sound& sound)
    {
        auto next = state.copyState();
        for (auto child : next)
        {
            const auto id = child["id"].toString();
            if (auto* parameter = state.getParameter (id); parameter && id != "bypass")
                child.setProperty ("value", parameter->convertFrom0to1 (parameter->getDefaultValue()), nullptr);
        }
        for (const auto& setting : sound.values)
            next.getChildWithProperty ("id", setting.first).setProperty ("value", setting.second, nullptr);
        next.removeProperty ("effectPath", nullptr);
        next.setProperty ("effectName", sound.name, nullptr);
        state.replaceState (next);
    }

    juce::File root() const
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("J-Sonic").getChildFile (type.dropLastCharacters (5)).getChildFile ("Presets");
    }

    bool save (const juce::String& folder, const juce::String& title)
    {
        for (auto part : {folder, title})
            if (part.isEmpty() || part == "." || part == ".." || part.containsAnyOf ("/\\:")
                || part != juce::File::createLegalFileName (part)) return false;
        auto dir = root().getChildFile (folder);
        if (dir.isSymbolicLink() || dir.createDirectory().failed()) return false;
        auto file = dir.getChildFile (title + ".jsonic");
        auto next = state.copyState();
        stripComparison (next);
        next.setProperty ("effectPath", file.getRelativePathFrom (root()), nullptr);
        next.setProperty ("effectName", title, nullptr);
        if (file.exists() || file.isSymbolicLink() || ! file.replaceWithText (next.toXmlString())) return false;
        state.state.setProperty ("effectPath", file.getRelativePathFrom (root()), nullptr);
        state.state.setProperty ("effectName", title, nullptr);
        return true;
    }

    juce::Array<juce::File> userFiles (juce::PopupMenu* menu = nullptr) const
    {
        const int base = int (sounds.size()) + 2;
        juce::Array<juce::File> files;
        auto dirs = root().findChildFiles (juce::File::findDirectories, false);
        dirs.sort();
        for (const auto& dir : dirs)
        {
            if (dir.isSymbolicLink()) continue;
            juce::PopupMenu sub;
            auto items = dir.findChildFiles (juce::File::findFiles, false, "*.jsonic");
            items.sort();
            for (const auto& file : items)
            {
                if (file.isSymbolicLink()) continue;
                if (menu) sub.addItem (base + files.size(), file.getFileNameWithoutExtension());
                files.add (file);
            }
            if (menu && sub.getNumItems() > 0) menu->addSubMenu (dir.getFileName(), sub);
        }
        return files;
    }

    // Index zero is Init, followed by factory sounds and sorted user folders.
    bool loadIndex (int index, const juce::Array<juce::File>& files)
    {
        const int offset = index - 1 - int (sounds.size());
        if (index < 0 || offset >= files.size()) return false;
        if (offset < 0)
        {
            load (index == 0 ? Sound {"", "Init", {}} : sounds[size_t (index - 1)]);
            return true;
        }
        const auto& file = files.getReference (offset);
        if (file.isSymbolicLink() || file.getSize() > 262144 || ! apply (file.loadFileAsString())) return false;
        state.state.setProperty ("effectPath", file.getRelativePathFrom (root()), nullptr);
        return true;
    }

    bool step (int direction, const juce::Array<juce::File>& files)
    {
        const auto path = state.state["effectPath"].toString();
        const auto current = name();
        const int base = 1 + int (sounds.size());
        int index = 0;
        if (path.isEmpty())
        {
            for (int i = 1; i < base; ++i)
                if (sounds[size_t (i - 1)].name == current) { index = i; break; }
        }
        if (index == 0 && (path.isNotEmpty() || current != "Init"))
        {
            const auto folder = root();
            for (int i = 0; i < files.size(); ++i)
            {
                const auto& file = files.getReference (i);
                if (path.isEmpty() ? file.getFileNameWithoutExtension() == current
                                   : file.getRelativePathFrom (folder) == path)
                { index = base + i; break; }
            }
        }
        const int count = base + files.size();
        return loadIndex ((index + direction + count) % count, files);
    }

    State& state;
    const juce::String type;
    const std::vector<Sound> sounds;
};

enum class BarEdge { middle, left, right };

// Clip only the exposed corners, using half the panel radius for the compact bars.
inline void clipBarEdge (juce::Graphics& g, juce::Rectangle<int> bounds, BarEdge edge)
{
    if (edge == BarEdge::middle) return;
    const bool left = edge == BarEdge::left;
    juce::Path shape;
    shape.addRoundedRectangle (0, 0, float (bounds.getWidth()), float (bounds.getHeight()),
                               5.0f, 5.0f, left, ! left, left, ! left);
    g.reduceClipRegion (shape);
}

// Adjacent cells share one separator, even when a plugin replaces the default JUCE look.
class ToolbarButton final : public juce::TextButton
{
public:
    ToolbarButton (const juce::String& caption = {}, BarEdge position = BarEdge::middle)
        : juce::TextButton (caption), edge (position) {}

    void paintButton (juce::Graphics& g, bool hover, bool pressed) override
    {
        clipBarEdge (g, getLocalBounds(), edge);
        const auto selected = getToggleState();
        const auto face = selected ? juce::Colour (0xffabd9ee)
                                   : juce::Colour (getComponentID() == "preset" ? 0xff15171c : 0xff262930);
        g.fillAll (pressed ? face.darker (0.2f) : hover ? face.brighter (0.12f) : face);
        g.setColour (juce::Colour (0xff484c54));
        g.fillRect (0, 0, getWidth(), 1);
        g.setColour (juce::Colour (0xff0b0d11));
        g.fillRect (0, getHeight()-1, getWidth(), 1);
        g.fillRect (0, 0, 1, getHeight());
        g.setColour (selected ? juce::Colour (0xff101521) : juce::Colour (0xffe3e7ed));
        g.setFont (juce::FontOptions (11.5f));
        g.drawFittedText (getButtonText(), getLocalBounds().reduced (edge == BarEdge::middle ? 4 : 6, 0),
                          juce::Justification::centred, 1);
    }

private:
    const BarEdge edge;
};

class Strip final : public juce::Component, private juce::Timer
{
public:
    static constexpr int barHeight = 20, maxSectionGap = 30;
    static constexpr int slotWidth = 28, actionWidth = 48;
    explicit Strip (int presetSpan = 200, int comparisonSpan = 200)
        : presetWidth (presetSpan), comparisonWidth (comparisonSpan)
    {
        setInterceptsMouseClicks (false, true);
    }

    void attach (State& parameters, std::function<void()> callback = {})
    {
        library = std::make_unique<Library> (parameters);
        changed = std::move (callback);
        for (auto* button : {&preset, &previous, &next, &a, &b, &duplicate, &copy, &paste})
        {
            button->setWantsKeyboardFocus (false);
            addAndMakeVisible (*button);
        }
        preset.setComponentID ("preset");
        for (auto* button : {&preset, &previous, &next})
            button->setVisible (! library->sounds.empty());
        previous.setTooltip ("Load the previous preset.");
        next.setTooltip ("Load the next preset.");
        previous.onClick = [this] { finish (library->step (-1, library->userFiles())); };
        next.onClick = [this] { finish (library->step (1, library->userFiles())); };
        preset.setTooltip ("Browse sounds or save to " + library->root().getFullPathName());
        a.setTooltip ("Recall comparison A.");
        b.setTooltip ("Recall comparison B.");
        duplicate.setTooltip ("Replace the other side with the current settings.");
        copy.setTooltip ("Copy the active settings to the system clipboard.");
        paste.setTooltip ("Paste settings from another instance of this plugin.");
        preset.onClick = [this] { menu(); };
        a.onClick = [this] { finish (library->select (false)); };
        b.onClick = [this] { finish (library->select (true)); };
        duplicate.onClick = [this] { library->copyAcross(); };
        copy.onClick = [this] { juce::SystemClipboard::copyTextToClipboard (library->snapshot()); };
        paste.onClick = [this] { finish (library->apply (juce::SystemClipboard::getTextFromClipboard())); };
        timerCallback();
        startTimerHz (3);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        auto actions = area.removeFromRight (comparisonWidth);
        auto selector = area.removeFromLeft (juce::jmax (presetWidth, area.getWidth() - maxSectionGap));
        next.setBounds (selector.removeFromRight (30));
        previous.setBounds (selector.removeFromRight (30));
        preset.setBounds (selector);

        // Round cumulative edges so adjacent buttons share the same pixel boundary.
        constexpr int total = 2 * slotWidth + 3 * actionWidth;
        int weight = 0;
        const int start = actions.getX();
        for (auto* button : {&a, &b, &duplicate, &copy, &paste})
        {
            weight += button == &a || button == &b ? slotWidth : actionWidth;
            const int edge = start + (comparisonWidth * weight + total / 2) / total;
            button->setBounds (actions.removeFromLeft (edge - actions.getX()));
        }
    }

private:
    const int presetWidth, comparisonWidth;

    void timerCallback() override
    {
        const auto onB = library->isB();
        a.setToggleState (! onB, juce::dontSendNotification);
        b.setToggleState (onB, juce::dontSendNotification);
        duplicate.setButtonText (onB ? "B > A" : "A > B");
        if (preset.isVisible()) preset.setButtonText (library->name() + "  " + juce::String::charToString (0x25be));
    }

    void finish (bool ok)
    {
        if (! ok)
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                "Settings unavailable", "Choose settings saved by this plugin.", "OK", this);
            return;
        }
        timerCallback();
        if (changed) changed();
    }

    void prompt()
    {
        auto* dialog = new juce::AlertWindow ("Save preset", "Enter a folder and a new preset name.",
                                              juce::MessageBoxIconType::NoIcon);
        dialog->addTextEditor ("folder", "User", "Folder");
        dialog->addTextEditor ("title", library->name(), "Preset");
        dialog->addButton ("Save", 1);
        dialog->addButton ("Cancel", 0);
        const juce::Component::SafePointer<Strip> safe (this);
        dialog->enterModalState (true, juce::ModalCallbackFunction::create ([safe, dialog] (int result)
        {
            if (result != 1 || safe == nullptr) return;
            if (! safe->library->save (dialog->getTextEditorContents ("folder").trim(),
                                       dialog->getTextEditorContents ("title").trim()))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                    "Preset not saved", "Use a new name and a single writable folder.", "OK", safe.getComponent());
            else safe->timerCallback();
        }), true);
    }

    void menu()
    {
        juce::PopupMenu main;
        main.addItem (1, "Init");
        main.addSectionHeader ("Factory");
        juce::StringArray folders;
        for (const auto& sound : library->sounds) folders.addIfNotAlreadyThere (sound.folder);
        for (const auto& folder : folders)
        {
            juce::PopupMenu sub;
            int id = 2;
            for (const auto& sound : library->sounds)
            {
                if (sound.folder == folder) sub.addItem (id, sound.name);
                ++id;
            }
            main.addSubMenu (folder, sub);
        }
        main.addSectionHeader ("User");
        const auto base = int (library->sounds.size()) + 2;
        const auto files = library->userFiles (&main);
        const int saveId = base + files.size();
        main.addItem (saveId, "Save as...");
        main.addItem (saveId + 1, "Show preset folder");
        const juce::Component::SafePointer<Strip> safe (this);
        main.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&preset),
            [safe, files, saveId] (int id)
            {
                if (safe == nullptr || id <= 0) return;
                auto& bank = *safe->library;
                if (id == saveId) { safe->prompt(); return; }
                if (id == saveId + 1) { bank.root().createDirectory(); bank.root().revealToUser(); return; }
                safe->finish (bank.loadIndex (id - 1, files));
            });
    }

    std::unique_ptr<Library> library;
    std::function<void()> changed;
    ToolbarButton preset {"", BarEdge::left}, previous {"<"}, next {">", BarEdge::right};
    ToolbarButton a {"A", BarEdge::left}, b {"B"}, duplicate, copy {"Copy"}, paste {"Paste", BarEdge::right};
};
}
