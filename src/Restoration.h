#pragma once

#include <array>

namespace shifis {

class Restoration {
public:
    struct Settings {
        float declick = 0.0f;
        float deplosive = 0.0f;
        float denoise = 0.0f;
        float dereverb = 0.0f;
    };

    Restoration() noexcept;
    void prepare(double sampleRate) noexcept;
    void reset() noexcept;
    void setSettings(Settings settingsToUse) noexcept;
    void process(float* const* samples, int channelCount, int frameCount) noexcept;
    void processDeclick(float* const* samples, int channelCount, int frameCount) noexcept;
    void processDeplosive(float* const* samples, int channelCount, int frameCount) noexcept;
    void processAmbience(float* const* samples, int channelCount, int frameCount) noexcept;
    void processCleanup(float* const* samples, int channelCount, int frameCount) noexcept;

private:
    struct ClickDetector {
        float previousSample = 0.0f;
        float previousDelta = 0.0f;
        float backgroundDelta = 0.0f;
        int cooldown = 0;
    };

    struct LowCutDetector {
        float firstPole = 0.0f;
        float lowBand = 0.0f;
    };

    struct NoiseBand {
        float level = 0.0f;
        float floor = 0.0f;
        float reduction = 0.0f;
    };

    struct TailDetector {
        // The delay holds envelope values only. Audio stays in the current sample.
        std::array<float, 32> history {};
        float envelope = 0.0f;
        float peak = 0.0f;
        float lateEstimate = 0.0f;
        float reduction = 0.0f;
        int bucket = 0;
        int samplesInBucket = 0;
    };

    struct Timing {
        float ramp;
        float clickEnvelope;
        float plosiveSplit;
        float plosiveFast;
        float plosiveSlow;
        float plosiveAttack;
        float plosiveRelease;
        float noiseSplit;
        float noiseEnvelope;
        float floorUp;
        float floorDown;
        float noiseEngage;
        float noiseRecover;
        float tailFast;
        float tailEngage;
        float tailRecover;
        float tailDecay;
        int clickCooldown;
        int samplesPerTailBucket;
    } timing;

    Settings settings;
    Settings amounts;
    std::array<ClickDetector, 2> clicks {};
    std::array<LowCutDetector, 2> plosiveSplits {};
    float plosiveLowLevel = 0.0f;
    float plosiveUpperLevel = 0.0f;
    float plosiveBaseline = 0.0f;
    float plosiveReduction = 0.0f;
    std::array<float, 2> noiseSplits {};
    std::array<NoiseBand, 2> noiseBands {};
    TailDetector tail;
};

}
