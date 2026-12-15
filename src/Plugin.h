#pragma once

#include "VoiceChain.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace shifis {

enum class Stage { input, declick, plosive, highPass, hum, noise, room, expander,
                   corrective, deesser, compressor, tonal, output, limiter, meter, count };

struct Control {
    Stage stage;
    juce::String id, name, unit;
    float minimum, maximum, initial, step, centre;
    enum Kind { dial, toggle, shape } kind;
    int band = -1;
};

const std::vector<Control>& controls();
juce::String bandId(int band, const char* field);

class Plugin final : public juce::AudioProcessor {
public:
    Plugin();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorParameter* getBypassParameter() const override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SHIFIS-Vox"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::MemoryBlock preset(int stage) const;
    bool restorePreset(const void*, size_t bytes, int stage);
    void applyFactory(int profile);
    float value(const juce::String& id) const noexcept;
    bool writeValue(const juce::String&, float);
    void startGainCheck() noexcept;
    float suggestedInputDb() const noexcept;
    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float> rawPeak{0}, inputPeak{0}, outputPeak{0}, momentary{-100}, shortTerm{-100}, integrated{-100};
    std::atomic<float> expansion{0}, deessing{0}, compression{0}, limiting{0};
    std::atomic<double> displayRate{48000};
    std::atomic<bool> resetMeter{false};
    std::atomic<int> gainCheckState{0}; // 0 idle, 1 waiting, 2 measuring, 3 complete
    std::atomic<float> gainCheckPeak{0};

private:
    VoiceChain chain;
    std::vector<std::atomic<float>*> values;
    std::atomic<bool> gainCheckRequest{false};
    int gainCheckRemaining = 0;
    float gainCheckMaximum = 0;
    double processingRate = 48000.0;
    void render(juce::AudioBuffer<float>&, bool forceBypass);
};

juce::AudioProcessorEditor* makeConsole(Plugin&);
}
