#pragma once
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
        const auto incoming = juce::ValueTree::fromXml (data);
        if (! incoming.isValid() || incoming.getType().toString() != type) return false;
        auto next = state.copyState();
        for (auto child : next)
        {
            auto id = child["id"].toString();
            auto* parameter = state.getParameter (id);
            if (parameter == nullptr || id == "bypass") continue;
            const auto item = incoming.getChildWithProperty ("id", id);
            if (! item.hasProperty ("value")) return false;
            const auto value = item["value"].toString();
            const auto number = value.getFloatValue();
            const auto& range = parameter->getNormalisableRange();
            if (! value.containsOnly ("0123456789.eE+-") || ! value.containsAnyOf ("0123456789")
                || ! std::isfinite (number) || number < range.start || number > range.end) return false;
            child.setProperty ("value", number, nullptr);
        }
        for (auto key : {"effectName", "qinPresetName", "qinPresetKind", "qinPresetPath"})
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
        next.setProperty ("effectName", title, nullptr);
        if (file.exists() || file.isSymbolicLink() || ! file.replaceWithText (next.toXmlString())) return false;
        state.state.setProperty ("effectName", title, nullptr);
        return true;
    }

    State& state;
    const juce::String type;
    const std::vector<Sound> sounds;
};

// Adjacent cells share one separator, even when a plugin replaces the default JUCE look.
class ToolbarButton final : public juce::TextButton
{
public:
    using juce::TextButton::TextButton;

    void paintButton (juce::Graphics& g, bool hover, bool pressed) override
    {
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
        g.drawFittedText (getButtonText(), getLocalBounds().reduced (4, 0),
                          juce::Justification::centred, 1);
    }
};

class Strip final : public juce::Component, private juce::Timer
{
public:
    static constexpr int barHeight = 20, presetWidth = 192;
    static constexpr int slotWidth = 28, actionWidth = 48;
    static constexpr int comparisonWidth = 2 * slotWidth + 3 * actionWidth;

    void attach (State& parameters, std::function<void()> callback = {})
    {
        library = std::make_unique<Library> (parameters);
        changed = std::move (callback);
        for (auto* button : {&preset, &a, &b, &duplicate, &copy, &paste})
        {
            button->setWantsKeyboardFocus (false);
            addAndMakeVisible (*button);
        }
        preset.setComponentID ("preset");
        preset.setVisible (! library->sounds.empty());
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
        for (auto* button : {&paste, &copy, &duplicate, &b, &a})
        {
            button->setBounds (area.removeFromRight (button == &a || button == &b ? slotWidth : actionWidth));
        }
        preset.setBounds (area.removeFromLeft (presetWidth));
    }

private:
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
        juce::Array<juce::File> files;
        auto dirs = library->root().findChildFiles (juce::File::findDirectories, false);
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
                sub.addItem (base + files.size(), file.getFileNameWithoutExtension());
                files.add (file);
            }
            if (sub.getNumItems() > 0) main.addSubMenu (dir.getFileName(), sub);
        }
        const int saveId = base + files.size();
        main.addItem (saveId, "Save as...");
        main.addItem (saveId + 1, "Show preset folder");
        const juce::Component::SafePointer<Strip> safe (this);
        main.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&preset),
            [safe, files, base, saveId] (int id)
            {
                if (safe == nullptr || id <= 0) return;
                auto& bank = *safe->library;
                if (id == saveId) { safe->prompt(); return; }
                if (id == saveId + 1) { bank.root().createDirectory(); bank.root().revealToUser(); return; }
                if (id >= base)
                {
                    const auto& file = files.getReference (id - base);
                    safe->finish (file.getSize() <= 262144 && bank.apply (file.loadFileAsString()));
                    return;
                }
                bank.load (id == 1 ? Sound {"", "Init", {}} : bank.sounds[size_t (id - 2)]);
                safe->finish (true);
            });
    }

    std::unique_ptr<Library> library;
    std::function<void()> changed;
    ToolbarButton preset, a {"A"}, b {"B"}, duplicate, copy {"Copy"}, paste {"Paste"};
};
}
