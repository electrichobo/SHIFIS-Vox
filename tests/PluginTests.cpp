#include "Plugin.h"
#include <array>
#include <iostream>
#include <stdexcept>

namespace {

void check(bool valid, const char* description)
{
    if (!valid) throw std::runtime_error(description);
}

template<class Object>
Object& control(juce::Component& editor, const juce::String& title)
{
    for (auto* child : editor.getChildren())
        if (child->getTitle() == title)
            if (auto* match = dynamic_cast<Object*>(child))
                return *match;
    throw std::runtime_error("Missing control: " + title.toStdString());
}

void saveImage(juce::Component& editor, const juce::File& folder, const char* name)
{
    auto file = folder.getChildFile(name);
    auto stream = file.createOutputStream();
    check(stream && stream->setPosition(0) && stream->truncate().wasOk(), "Open screenshot output");
    juce::PNGImageFormat png;
    check(png.writeImageToStream(editor.createComponentSnapshot(editor.getLocalBounds()), *stream), "Write screenshot");
}

void stateChecks(shifis::Plugin& plugin)
{
    plugin.writeValue("inputDb", -5);
    plugin.applyFactory(2);
    check(plugin.value("inputDb") == -5 && plugin.value("compOn") == 1, "Factory preserves input calibration");

    juce::MemoryBlock state;
    plugin.getStateInformation(state);
    plugin.writeValue("inputDb", 12);
    plugin.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    check(plugin.value("inputDb") == -5, "Host state restores input trim");

    auto chain = plugin.preset(-1);
    plugin.writeValue("inputDb", 0);
    check(plugin.restorePreset(chain.getData(), chain.getSize(), -1), "Whole preset loads");
    check(plugin.value("inputDb") == -5, "Whole preset restores trim");

    const auto stage = static_cast<int>(shifis::Stage::input);
    auto data = plugin.preset(stage);
    plugin.writeValue("inputDb", 0);
    plugin.writeValue("compOn", 0);
    check(!plugin.restorePreset(data.getData(), data.getSize(), -1), "Reject stage preset as full chain");
    check(!plugin.restorePreset(data.getData(), data.getSize() - 1, stage), "Reject truncated stage preset");
    check(plugin.value("inputDb") == 0, "Failed preset leaves trim intact");
    check(plugin.restorePreset(data.getData(), data.getSize(), stage), "Stage preset loads");
    check(plugin.value("inputDb") == -5 && plugin.value("compOn") == 0, "Stage preset affects its own parameters");
}

void editorChecks(shifis::Plugin& plugin, const juce::File* snapshots)
{
    std::unique_ptr<juce::AudioProcessorEditor> editor(plugin.createEditor());
    auto& stages = control<juce::ComboBox>(*editor, "Signal chain stage");
    auto& profiles = control<juce::ComboBox>(*editor, "Factory profile");
    check(stages.getNumItems() == static_cast<int>(shifis::Stage::count), "Signal chain covers all stages");
    check(profiles.getNumItems() == 4, "Four factory profiles");
    for (int profile = 1; profile <= 4; ++profile) {
        profiles.setSelectedId(profile, juce::sendNotificationSync);
        check(profiles.getSelectedId() == 0, "Factory selection acknowledges load");
        check(plugin.value("inputDb") == -5, "Factory selection preserves trim");
    }

    auto& bypass = control<juce::TextButton>(*editor, "Bypass all");
    bypass.setToggleState(true, juce::sendNotificationSync);
    check(plugin.value("bypass") == 1, "Global bypass control");
    bypass.setToggleState(false, juce::sendNotificationSync);

    const int tonal = static_cast<int>(shifis::Stage::tonal) + 1;
    const int loudness = static_cast<int>(shifis::Stage::meter) + 1;
    juce::Rectangle<int> footer;
    for (auto* child : editor->getChildren())
        if (auto* label = dynamic_cast<juce::Label*>(child); label && label->getText().contains("loaded. Input trim kept."))
            footer = label->getBounds();
    check(!footer.isEmpty(), "Visible preset status");

    editor->setSize(745, 540);
    for (int stage = 1; stage <= stages.getNumItems(); ++stage) {
        stages.setSelectedId(stage, juce::sendNotificationSync);
        auto& active = control<juce::TextButton>(*editor, stages.getText() + " enabled");
        const auto wasOn = active.getToggleState();
        active.setToggleState(!wasOn, juce::sendNotificationSync);
        for (const auto& descriptor : shifis::controls()) {
            if (descriptor.kind == shifis::Control::toggle && descriptor.band < 0
                && static_cast<int>(descriptor.stage) == stage - 1)
                check(plugin.value(descriptor.id) == (wasOn ? 0.0f : 1.0f), "Stage bypass control");
        }
        active.setToggleState(wasOn, juce::sendNotificationSync);
        for (auto* child : editor->getChildren()) {
            if (auto* slider = dynamic_cast<juce::Slider*>(child); slider && slider->isVisible()) {
                check(editor->getLocalBounds().contains(slider->getBounds()), "Visible slider fits editor");
                check(slider->getBottom() < 494, "Visible slider clears status line at minimum dimensions");
                const auto previous = slider->getValue();
                const auto key = previous >= slider->getMaximum() ? juce::KeyPress::leftKey : juce::KeyPress::rightKey;
                const auto handled = static_cast<juce::Component&>(*slider).keyPressed(juce::KeyPress(key));
                check(handled && slider->getValue() != previous, "Keyboard adjusts inspector slider");
                slider->setValue(previous, juce::sendNotificationSync);
            }
        }
    }

    stages.setSelectedId(tonal, juce::sendNotificationSync);
    auto& bands = control<juce::ComboBox>(*editor, "Tonal EQ band");
    for (int band = 1; band <= 10; ++band) {
        bands.setSelectedId(band, juce::sendNotificationSync);
        auto& enable = control<juce::TextButton>(*editor, "Selected band enabled");
        enable.setToggleState(true, juce::sendNotificationSync);
        auto& shape = control<juce::ComboBox>(*editor, "Band filter shape");
        shape.setSelectedId(3, juce::sendNotificationSync);
        auto& gain = control<juce::Slider>(*editor, "Band " + juce::String(band) + " gain");
        gain.setValue(2.0, juce::sendNotificationSync);
        check(plugin.value(shifis::bandId(band - 1, "On")) == 1, "Band enable attaches to selected band");
        check(plugin.value(shifis::bandId(band - 1, "Shape")) == 2, "Band shape attaches to selected band");
        check(plugin.value(shifis::bandId(band - 1, "Db")) == 2, "Band gain attaches to selected band");
    }
    control<juce::TextButton>(*editor, "Tonal EQ enabled").setToggleState(true, juce::sendNotificationSync);
    bands.setSelectedId(7, juce::sendNotificationSync);
    if (snapshots) saveImage(*editor, *snapshots, "tonal-eq.png");

    stages.setSelectedId(loudness, juce::sendNotificationSync);
    check(control<juce::TextButton>(*editor, "Reset loudness").isVisible(), "Loudness reset is present");
    for (auto title : {"Save chain", "Load chain", "Save stage", "Load stage"})
        check(control<juce::TextButton>(*editor, title).onClick != nullptr, "Preset action has a handler");

    stages.setSelectedId(1, juce::sendNotificationSync);
    if (snapshots) saveImage(*editor, *snapshots, "input.png");
}

}

int main(int argc, char** argv)
{
    try {
        const juce::ScopedJuceInitialiser_GUI gui;
        shifis::Plugin plugin;
        const auto folder = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]) : juce::File();
        stateChecks(plugin);
        editorChecks(plugin, argc > 1 ? &folder : nullptr);
        std::cout << "Plugin state and editor checks passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
