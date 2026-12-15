#pragma once

#include "Restoration.h"

#include <array>
#include <cstdint>
#include <limits>

namespace shifis
{
class VoiceChain
{
public:
    enum class BandType { bell, lowShelf, highShelf };

    struct Band
    {
        bool enabled = false;
        float hz = 1000.0f;
        float db = 0.0f;
        float q = 1.0f;
        BandType type = BandType::bell;
    };

    struct Settings
    {
        bool inputEnabled = true;
        float inputDb = 0.0f;
        bool highPassEnabled = true;
        float highPassHz = 75.0f;
        bool dehumEnabled = false;
        float humHz = 60.0f;
        int humHarmonics = 3;
        Restoration::Settings restoration;

        bool expanderEnabled = false;
        float expanderThresholdDb = -45.0f;
        float expanderRatio = 2.0f;
        float expanderRangeDb = 12.0f;
        float expanderAttackMs = 2.0f;
        float expanderReleaseMs = 120.0f;

        bool correctiveEnabled = false;
        float correctiveHz = 250.0f;
        float correctiveDb = -2.0f;
        float correctiveQ = 1.0f;

        bool deesserEnabled = false;
        float deesserHz = 6500.0f;
        float deesserThresholdDb = -25.0f;
        float deesserRangeDb = 5.0f;

        bool compressorEnabled = false;
        float compressorThresholdDb = -18.0f;
        float compressorRatio = 2.0f;
        float compressorAttackMs = 12.0f;
        float compressorReleaseMs = 130.0f;

        bool tonalEnabled = false;
        std::array<Band, 10> tonalBands {};
        bool outputEnabled = true;
        float outputDb = 0.0f;
        bool limiterEnabled = true;
        float ceilingDb = -1.5f;
        float limiterReleaseMs = 75.0f;
        bool meterEnabled = true;
        bool bypass = false;
    };

    struct MeterReading
    {
        float preTrimPeak = 0.0f;
        float inputPeak = 0.0f;
        float outputPeak = 0.0f;
        float outputRms = 0.0f;
        float expanderReductionDb = 0.0f;
        float deesserReductionDb = 0.0f;
        float compressorReductionDb = 0.0f;
        float limiterReductionDb = 0.0f;
        float momentaryLufs = -std::numeric_limits<float>::infinity();
        float shortTermLufs = -std::numeric_limits<float>::infinity();
        float integratedLufs = -std::numeric_limits<float>::infinity();
    };

    void prepare(double sampleRate) noexcept;
    void reset() noexcept;
    void resetLoudness() noexcept;
    void setSettings(const Settings& next) noexcept;
    void process(float* const* samples, int channels, int frames) noexcept;
    const MeterReading& meters() const noexcept { return reading; }
    static float tonalResponseDb(const Settings& settings, double sampleRate, float frequency) noexcept;

private:
    struct Coefficients
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
        float responseDb(double radians) const noexcept;
    };

    struct Biquad
    {
        float tick(float input, int channel) noexcept;
        void removeDenormals() noexcept;
        void setTarget(Coefficients next, int frames) noexcept;
        void advanceCoefficients() noexcept;
        Coefficients coefficients;
        Coefficients target;
        int transitionFrames = 0;
        std::array<double, 2> z1 {}, z2 {};
    };

    struct Filter
    {
        Biquad filter;
        float mix = 0.0f;
        void process(float* const* samples, int channels, int frames,
                     bool enabled, float step) noexcept;
    };

    struct Dynamics
    {
        float envelope = 0.0f;
        float mix = 0.0f;
    };

    struct Loudness
    {
        void prepare(double sampleRate) noexcept;
        void reset() noexcept;
        void add(float* const* samples, int channels, int frames, MeterReading& reading) noexcept;
        void finishBlock(MeterReading& reading) noexcept;
        Biquad shelf, highPass;
        std::array<double, 30> recent {};
        std::array<double, 1101> gatedEnergy {};
        std::array<std::uint64_t, 1101> gatedCount {};
        std::uint64_t absoluteCount = 0;
        double absoluteEnergy = 0.0;
        double energy = 0.0;
        int samples = 0;
        int blockSamples = 4800;
        int write = 0;
        int filled = 0;
    };

    static Coefficients highPassCoefficients(double rate, float hz) noexcept;
    static Coefficients notchCoefficients(double rate, float hz) noexcept;
    static Coefficients bandCoefficients(double rate, Band band) noexcept;
    void resetProcessors() noexcept;
    void refreshFilters(const Settings& previous, bool all) noexcept;
    void renderWet(float* const* samples, int channels, int frames) noexcept;
    void processExpander(float* const* samples, int channels, int frames) noexcept;
    void processDeesser(float* const* samples, int channels, int frames) noexcept;
    void processCompressor(float* const* samples, int channels, int frames) noexcept;
    void processLimiter(float* const* samples, int channels, int frames) noexcept;

    Settings settings;
    Restoration restoration;
    double sampleRate = 48000.0;
    float rampStep = 1.0f / 240.0f;
    float inputGain = 1.0f, outputGain = 1.0f;
    float inputTarget = 1.0f, outputTarget = 1.0f;
    float limiterGain = 1.0f, limiterMix = 1.0f;
    float globalMix = 1.0f;
    float expandAttack = 0.0f, expandRelease = 0.0f;
    float deessAttack = 0.0f, deessRelease = 0.0f;
    float compressAttack = 0.0f, compressRelease = 0.0f;
    float limiterRelease = 0.0f;
    bool prepared = false;
    Filter highPass, corrective;
    std::array<Filter, 3> hum;
    std::array<Filter, 10> tone;
    Biquad deesserHighPass;
    Dynamics expander, deesser, compressor;
    Loudness loudness;
    MeterReading reading;
};
}
