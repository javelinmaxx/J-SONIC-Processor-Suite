// Link this smoke test with one plugin's shared code at a time.
#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>

static void check (bool ok, const char* message)
{
    if (!ok) throw std::runtime_error (message);
}

static auto buttons (juce::Component& editor)
{
    std::vector<juce::TextButton*> found;
    for (auto* child : editor.getChildren())
        if (child->getComponentID().startsWith ("fold-"))
            found.push_back (dynamic_cast<juce::TextButton*> (child));
    return found;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> processor (createPluginFilter());
    processor->prepareToPlay (48000, 128);
    auto values = [&]
    {
        std::vector<float> result;
        for (auto* p : processor->getParameters()) result.push_back (p->getValue());
        return result;
    };
    const auto initial = values();
    auto editor = std::unique_ptr<juce::AudioProcessorEditor> (processor->createEditorAndMakeActive());
    const auto full = editor->getBounds();
    auto shot = [&] (int n)
    {
        auto image = editor->createComponentSnapshot (editor->getLocalBounds());
        if (argc > 1)
        {
            juce::FileOutputStream out (juce::File::getCurrentWorkingDirectory()
                .getChildFile (juce::String (argv[1]) + juce::String (n) + ".png"));
            out.setPosition (0);
            out.truncate();
            juce::PNGImageFormat().writeImageToStream (image, out);
        }
    };
    auto click = [&] (juce::TextButton* button)
    {
        editor->setVisible (true);
        check (button && button->isVisible(), "Missing fold control");
        auto point = editor->getLocalPoint (button, button->getLocalBounds().getCentre());
        check (editor->getComponentAt (point) == button, "Fold button obscured");
        button->onClick();
    };
    auto folds = buttons (*editor);
    check (!folds.empty(), "No fold controls");
    int index = 0;
    shot (index);
    for (auto* b : folds)
    {
        click (b);
        check (b->getButtonText().startsWith ("+"), "Panel did not collapse");
        shot (++index);
        juce::AudioBuffer<float> audio (2,128);
        audio.clear();
        audio.setSample (0, 0, .2f);
        juce::MidiBuffer midi;
        processor->processBlock (audio,midi);
        for (int channel = 0; channel < 2; ++channel)
            for (int sample = 0; sample < 128; ++sample)
                check (std::isfinite (audio.getSample (channel, sample)), "Invalid output");
    }
    auto compact = editor->getBounds();
    check (compact.getHeight() < full.getHeight(), "No height reduction");
    check (initial == values(), "Folding changed a parameter");
    juce::MemoryBlock saved;
    processor->getStateInformation (saved);
    processor->editorBeingDeleted (editor.get());
    editor.reset();
    editor.reset (processor->createEditorAndMakeActive());
    check (editor->getBounds() == compact, "Editor reopen lost layout");
    processor->editorBeingDeleted (editor.get());
    editor.reset();
    processor->releaseResources();
    processor.reset (createPluginFilter());
    processor->setStateInformation (saved.getData(), int (saved.getSize()));
    processor->prepareToPlay (48000,128);
    editor.reset (processor->createEditorAndMakeActive());
    check (editor->getBounds() == compact, "State restore lost layout");
    editor->setSize (compact.getWidth()/2, compact.getHeight()/2);
    for (auto* b : buttons (*editor))
    {
        check (b->getButtonText().startsWith ("+"), "Missing restored fold");
        click (b);
    }
    check (std::abs (editor->getHeight()-full.getHeight()/2)<=1, "Incorrect scaled height");
    processor->editorBeingDeleted (editor.get());
    editor.reset();
    processor->releaseResources();
    std::cout << full.getHeight() << " -> " << compact.getHeight() << std::endl;
}
