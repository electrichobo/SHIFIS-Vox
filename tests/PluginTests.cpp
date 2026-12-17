#include "Plugin.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace {

void check(bool valid, const char* description)
{
    if (!valid) throw std::runtime_error(description);
}

void renderSpeech(shifis::Plugin& plugin, int argc, char** argv)
{
    check(argc >= 5, "Usage: --render input.f32 output.f32 profile [parameter=value ...]");
    const auto input = juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]);
    const auto output = juce::File::getCurrentWorkingDirectory().getChildFile(argv[3]);
    check(input != output, "Input and output must be different files");
    const std::string profileText(argv[4]);
    size_t profileCharacters = 0;
    const int profile = std::stoi(profileText, &profileCharacters);
    check(profileCharacters == profileText.size() && profile >= 0 && profile <= 7,
          "Profile must be 0 (dry) or 1 to 7");
    if (profile == 0)
        plugin.writeValue("bypass", 1);
    else
        plugin.applyFactory(profile);
    for (int arg = 5; arg < argc; ++arg) {
        const juce::String overrideValue(argv[arg]);
        check(overrideValue.containsChar('='), "Parameter override must be parameter=value");
        const auto id = overrideValue.upToFirstOccurrenceOf("=", false, false);
        const auto number = overrideValue.fromFirstOccurrenceOf("=", false, false).toStdString();
        size_t consumed = 0;
        const auto value = std::stof(number, &consumed);
        auto* parameter = plugin.parameters.getParameter(id);
        check(parameter && consumed == number.size() && std::isfinite(value), "Invalid override");
        const auto range = parameter->getNormalisableRange();
        check(value >= range.start && value <= range.end && plugin.writeValue(id, value), "Override out of range");
    }

    auto source = input.createInputStream();
    auto sink = output.createOutputStream();
    check(source && source->getTotalLength() > 0 && source->getTotalLength() % sizeof(float) == 0,
          "Expected mono 48 kHz little-endian float input");
    check(sink && sink->setPosition(0) && sink->truncate().wasOk(), "Open render output");
    juce::AudioProcessor::BusesLayout mono;
    mono.inputBuses.add(juce::AudioChannelSet::mono());
    mono.outputBuses.add(juce::AudioChannelSet::mono());
    check(plugin.setBusesLayout(mono), "Configure mono rendering");

    constexpr int blockSize = 128;
    plugin.prepareToPlay(48000.0, blockSize);
    juce::AudioBuffer<float> buffer(1, blockSize);
    juce::MidiBuffer midi;
    std::array<float, 4> maxReduction{};
    while (!source->isExhausted()) {
        const auto bytes = source->read(buffer.getWritePointer(0), blockSize * sizeof(float));
        check(bytes > 0 && bytes % sizeof(float) == 0, "Read aligned float block");
        juce::AudioBuffer<float> block(buffer.getArrayOfWritePointers(), 1, static_cast<int>(bytes / sizeof(float)));
        plugin.processBlock(block, midi);
        const std::array levels{plugin.expansion.load(), plugin.deessing.load(), plugin.compression.load(), plugin.limiting.load()};
        for (size_t stage = 0; stage < levels.size(); ++stage)
            maxReduction[stage] = std::max(maxReduction[stage], levels[stage]);
        check(sink->write(buffer.getReadPointer(0), static_cast<size_t>(bytes)), "Write rendered audio");
    }
    std::cout << "Max reduction dB (expand, de-ess, compress, limit):";
    for (const auto level : maxReduction)
        std::cout << ' ' << level;
    std::cout << '\n';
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
    check(plugin.value("highHz") == 65 && plugin.value("correctOn") == 0, "Studio preserves low body");
    check(plugin.value("essRange") == 2.5f, "Studio limits de-essing");
    plugin.applyFactory(3);
    check(plugin.value("expandRange") == 6 && plugin.value("expandThreshold") == -48, "Live uses gentle expansion");
    plugin.applyFactory(4);
    check(plugin.value("noise") == 32 && plugin.value("noiseOn") == 1, "Room profile enables steady-noise cleanup");
    check(plugin.value("roomOn") == 0 && plugin.value("compOn") == 0, "Room profile leaves de-reverb and compression bypassed");
    plugin.applyFactory(2);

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

    auto full = plugin.preset(-1);
    check(!plugin.restorePreset(full.getData(), full.getSize() - 8, -1), "Reject missing complete preset record");
    check(plugin.value("inputDb") == -5, "Incomplete preset is atomic");
    juce::MemoryOutputStream legacy;
    legacy.writeInt(0x58564653);
    legacy.writeInt(1);
    legacy.writeInt(static_cast<int>(shifis::Stage::expander));
    for (size_t index = 0; index < shifis::controls().size(); ++index) {
        const auto& descriptor = shifis::controls()[index];
        if (descriptor.id == "humHarmonics") break;
        if (descriptor.stage != shifis::Stage::expander) continue;
        legacy.writeInt(static_cast<int>(index));
        legacy.writeFloat(plugin.value(descriptor.id));
    }
    plugin.writeValue("expandAttack", 42.0f);
    check(plugin.restorePreset(legacy.getData(), legacy.getDataSize(), static_cast<int>(shifis::Stage::expander)),
          "Restore version-one stage preset");
    check(plugin.value("expandAttack") == 2.0f, "Legacy preset initializes new controls");

    juce::MemoryOutputStream invalid;
    invalid.writeInt(0x58564653);
    invalid.writeInt(2);
    invalid.writeInt(stage);
    for (size_t index = 0; index < shifis::controls().size(); ++index) {
        if (shifis::controls()[index].stage != shifis::Stage::input) continue;
        invalid.writeInt(static_cast<int>(index));
        invalid.writeFloat(shifis::controls()[index].id == "inputDb" ? 999.0f : 0.0f);
    }
    check(!plugin.restorePreset(invalid.getData(), invalid.getDataSize(), stage), "Reject out-of-range preset value");
    check(plugin.value("inputDb") == -5 && plugin.value("inputOn") == 1,
          "Rejected preset does not partially change input controls");

    const auto stable = plugin.preset(-1);
    auto unchanged = [&] {
        const auto current = plugin.preset(-1);
        return current.getSize() == stable.getSize()
            && std::memcmp(current.getData(), stable.getData(), stable.getSize()) == 0;
    };
    auto reject = [&](juce::MemoryBlock damaged, const char* description) {
        check(!plugin.restorePreset(damaged.getData(), damaged.getSize(), -1), description);
        check(unchanged(), "Malformed preset changed chain state");
    };
    for (size_t length = 0; length < stable.getSize(); ++length) {
        juce::MemoryBlock truncated(stable.getData(), length);
        reject(std::move(truncated), "Reject every truncated chain length");
    }
    auto damaged = stable;
    auto* raw = static_cast<uint8_t*>(damaged.getData());
    raw[0] ^= 0xff;
    reject(damaged, "Reject wrong preset magic");
    damaged = stable;
    static_cast<uint8_t*>(damaged.getData())[4] = 3;
    reject(damaged, "Reject unsupported preset version");
    damaged = stable;
    static_cast<uint8_t*>(damaged.getData())[8] = 0;
    reject(damaged, "Reject wrong preset scope");
    damaged = stable;
    static_cast<uint8_t*>(damaged.getData())[12] = 99;
    reject(damaged, "Reject wrong first control index");
    damaged = stable;
    raw = static_cast<uint8_t*>(damaged.getData());
    raw[stable.getSize() - 8] = 99;
    reject(damaged, "Reject wrong last control index without partial restore");
    damaged = stable;
    raw = static_cast<uint8_t*>(damaged.getData());
    raw[stable.getSize() - 4] = 0;
    raw[stable.getSize() - 3] = 0;
    raw[stable.getSize() - 2] = 0xc0;
    raw[stable.getSize() - 1] = 0x7f;
    reject(damaged, "Reject non-finite last control without partial restore");
    damaged = stable;
    damaged.append("extra", 5);
    reject(damaged, "Reject trailing preset data");

    auto hostState = plugin.preset(-2);
    static_cast<uint8_t*>(hostState.getData())[hostState.getSize() - 8] = 99;
    plugin.setStateInformation(hostState.getData(), static_cast<int>(hostState.getSize()));
    check(unchanged(), "Malformed host state changed chain state");
}

void gainCheck(shifis::Plugin& plugin)
{
    juce::AudioProcessor::BusesLayout mono;
    mono.inputBuses.add(juce::AudioChannelSet::mono());
    mono.outputBuses.add(juce::AudioChannelSet::mono());
    check(plugin.setBusesLayout(mono), "Mono gain-check layout");
    plugin.prepareToPlay(48000.0, 128);
    plugin.startGainCheck();
    juce::AudioBuffer<float> buffer(1, 128);
    juce::MidiBuffer midi;
    for (int block = 0; block < 1875; ++block) {
        buffer.clear();
        buffer.setSample(0, 0, 0.25f);
        plugin.processBlock(buffer, midi);
    }
    check(plugin.gainCheckState.load() == 3, "Five-second gain check completes");
    check(std::abs(plugin.suggestedInputDb() - 6.04f) < 0.1f, "Gain check targets minus six dBFS");
    check(plugin.value("inputDb") == -5, "Gain check leaves input trim unchanged");
}

void editorChecks(shifis::Plugin& plugin, const juce::File* snapshots)
{
    std::unique_ptr<juce::AudioProcessorEditor> editor(plugin.createEditor());
    auto& stages = control<juce::ComboBox>(*editor, "Selected signal chain stage");
    auto& profiles = control<juce::ComboBox>(*editor, "Factory profile");
    check(stages.getNumItems() == static_cast<int>(shifis::Stage::count), "Signal chain covers all stages");
    check(profiles.getNumItems() == 7, "Seven factory profiles");
    for (int profile = 1; profile <= 7; ++profile) {
        profiles.setSelectedId(profile, juce::sendNotificationSync);
        check(profiles.getSelectedId() == 0, "Factory selection acknowledges load");
        check(plugin.value("inputDb") == -5, "Factory selection preserves trim");
    }
    for (const auto [profile, cutoff] : {std::pair{5, 60.0f}, {6, 75.0f}, {7, 90.0f}}) {
        profiles.setSelectedId(profile, juce::sendNotificationSync);
        check(plugin.value("highHz") == cutoff && plugin.value("compOn") == 0
              && plugin.value("correctOn") == 0 && plugin.value("noiseOn") == 0,
              "Register start keeps optional processing off");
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

    editor->setSize(900, 700);
    const auto linkFor = [&](int number) -> juce::TextButton* {
        const auto prefix = "Stage " + juce::String(number).paddedLeft('0', 2) + ", ";
        for (auto* child : editor->getChildren())
            if (auto* button = dynamic_cast<juce::TextButton*>(child);
                button && button->getTitle().startsWith(prefix))
                return button;
        return nullptr;
    };
    for (int stage = 1; stage <= stages.getNumItems(); ++stage) {
        auto* link = linkFor(stage);
        check(link && link->isVisible() && editor->getLocalBounds().contains(link->getBounds()),
              "Every signal path link is visible at minimum size");
        check(link->onClick != nullptr, "Signal path link has a selection action");
        link->onClick();
        check(stages.getSelectedId() == stage && link->getToggleState(), "Signal path link selects its settings");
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
                check(slider->getBottom() < 654, "Visible slider clears status line at minimum dimensions");
                const auto previous = slider->getValue();
                const auto key = previous >= slider->getMaximum() ? juce::KeyPress::leftKey : juce::KeyPress::rightKey;
                const auto handled = static_cast<juce::Component&>(*slider).keyPressed(juce::KeyPress(key));
                check(handled && slider->getValue() != previous, "Keyboard adjusts inspector slider");
                slider->setValue(previous, juce::sendNotificationSync);
            }
        }
    }

    plugin.writeValue("highOn", 0.0f);
    plugin.writeValue("humOn", 1.0f);
    stages.setSelectedId(1, juce::sendNotificationSync);
    check(linkFor(4)->getButtonText().contains("Bypassed") && linkFor(5)->getButtonText().contains("On"),
          "Upstream bypass leaves downstream enabled and visible");
    bypass.setToggleState(true, juce::sendNotificationSync);
    stages.setSelectedId(2, juce::sendNotificationSync);
    check(linkFor(4)->getButtonText().contains("Bypassed") && linkFor(5)->getButtonText().contains("Paused"),
          "Whole-chain bypass shows the effective state without losing local settings");
    if (snapshots) saveImage(*editor, *snapshots, "chain-bypassed.png");
    bypass.setToggleState(false, juce::sendNotificationSync);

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
    check(control<juce::TextButton>(*editor, "Check gain").isVisible(), "Gain check on input stage");
    check(control<juce::TextButton>(*editor, "Apply trim").isVisible(), "Gain suggestion action on input stage");
    if (snapshots) saveImage(*editor, *snapshots, "input.png");
}

}

int main(int argc, char** argv)
{
    try {
        const juce::ScopedJuceInitialiser_GUI gui;
        shifis::Plugin plugin;
        if (argc > 1 && juce::String(argv[1]) == "--render") {
            renderSpeech(plugin, argc, argv);
            return 0;
        }
        const auto folder = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]) : juce::File();
        stateChecks(plugin);
        editorChecks(plugin, argc > 1 ? &folder : nullptr);
        gainCheck(plugin);
        std::cout << "Plugin state and editor checks passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
