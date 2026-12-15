#include "Restoration.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace shifis {
namespace {

float validAmount(float amount) noexcept
{
    return std::isfinite(amount) ? std::clamp(amount, 0.0f, 1.0f) : 0.0f;
}

float advance(float amount, float target, float step) noexcept
{
    return amount + std::clamp(target - amount, -step, step);
}

float follow(float current, float target, float up, float down) noexcept
{
    return current + (target - current) * (target > current ? up : down);
}

float unit(float value) noexcept
{
    return std::clamp(value, 0.0f, 1.0f);
}

}

Restoration::Restoration() noexcept
{
    prepare(48000.0);
}

void Restoration::prepare(double sampleRate) noexcept
{
    const auto rate = std::isfinite(sampleRate) ? std::clamp(sampleRate, 8000.0, 384000.0) : 48000.0;
    const auto time = [rate](double seconds) {
        return static_cast<float>(-std::expm1(-1.0 / (rate * seconds)));
    };
    const auto lowPass = [rate](double frequency) {
        return static_cast<float>(-std::expm1(-2.0 * std::numbers::pi * frequency / rate));
    };

    timing.ramp = static_cast<float>(1.0 / (0.005 * rate));
    timing.clickEnvelope = time(0.009);
    timing.plosiveSplit = lowPass(190.0);
    timing.plosiveFast = time(0.005);
    timing.plosiveSlow = time(0.140);
    timing.plosiveAttack = time(0.002);
    timing.plosiveRelease = time(0.090);
    timing.noiseSplit = lowPass(1600.0);
    timing.noiseEnvelope = time(0.015);
    timing.floorUp = time(1.8);
    timing.floorDown = time(0.130);
    timing.noiseEngage = time(0.065);
    timing.noiseRecover = time(0.005);
    timing.tailFast = time(0.007);
    timing.tailEngage = time(0.020);
    timing.tailRecover = time(0.0035);
    timing.tailDecay = static_cast<float>(-std::expm1(-0.001 / 0.20));
    timing.clickCooldown = static_cast<int>(std::lround(rate * 0.001));
    timing.samplesPerTailBucket = static_cast<int>(std::lround(rate * 0.001));
    reset();
}

void Restoration::reset() noexcept
{
    amounts = {};
    clicks = {};
    plosiveSplits = {};
    plosiveLowLevel = 0.0f;
    plosiveUpperLevel = 0.0f;
    plosiveBaseline = 0.0f;
    plosiveReduction = 0.0f;
    noiseSplits = {};
    noiseBands = {};
    tail = {};
}

void Restoration::setSettings(Settings settingsToUse) noexcept
{
    settings = {validAmount(settingsToUse.declick), validAmount(settingsToUse.deplosive),
                validAmount(settingsToUse.denoise), validAmount(settingsToUse.dereverb)};
}

void Restoration::process(float* const* samples, int channelCount, int frameCount) noexcept
{
    processDeclick(samples, channelCount, frameCount);
    processCleanup(samples, channelCount, frameCount);
}

void Restoration::processCleanup(float* const* samples, int channelCount, int frameCount) noexcept
{
    processDeplosive(samples, channelCount, frameCount);
    processAmbience(samples, channelCount, frameCount);
}

void Restoration::processDeclick(float* const* samples, int channelCount, int frameCount) noexcept
{
    if (amounts.declick == 0.0f && settings.declick == 0.0f)
        return;

    const int channels = std::clamp(channelCount, 0, 2);
    for (int frame = 0; frame < frameCount; ++frame) {
        amounts.declick = advance(amounts.declick, settings.declick, timing.ramp);
        for (int channel = 0; channel < channels; ++channel) {
            auto& detector = clicks[static_cast<std::size_t>(channel)];
            float& sample = samples[channel][frame];
            const float delta = sample - detector.previousSample;
            const float limit = 0.006f + 10.0f * detector.backgroundDelta
                               + 2.0f * std::abs(detector.previousDelta);
            if (detector.cooldown > 0) {
                --detector.cooldown;
            } else if (std::abs(delta) > limit) {
                const float excess = delta - std::clamp(delta, -limit, limit);
                sample -= amounts.declick * excess;
                detector.cooldown = timing.clickCooldown;
            }
            detector.previousDelta = sample - detector.previousSample;
            detector.previousSample = sample;
            detector.backgroundDelta += timing.clickEnvelope
                * (std::abs(detector.previousDelta) - detector.backgroundDelta);
        }
    }

    if (amounts.declick == 0.0f && settings.declick == 0.0f)
        clicks = {};
}

void Restoration::processDeplosive(float* const* samples, int channelCount, int frameCount) noexcept
{
    if (amounts.deplosive == 0.0f && settings.deplosive == 0.0f)
        return;

    const int channels = std::clamp(channelCount, 0, 2);
    for (int frame = 0; frame < frameCount; ++frame) {
        amounts.deplosive = advance(amounts.deplosive, settings.deplosive, timing.ramp);
        float lowPeak = 0.0f;
        float upperPeak = 0.0f;
        for (int channel = 0; channel < channels; ++channel) {
            auto& split = plosiveSplits[static_cast<std::size_t>(channel)];
            const float sample = samples[channel][frame];
            split.firstPole += timing.plosiveSplit * (sample - split.firstPole);
            split.lowBand += timing.plosiveSplit * (split.firstPole - split.lowBand);
            lowPeak = std::max(lowPeak, std::abs(split.lowBand));
            upperPeak = std::max(upperPeak, std::abs(sample - split.lowBand));
        }

        plosiveLowLevel += timing.plosiveFast * (lowPeak - plosiveLowLevel);
        plosiveUpperLevel += timing.plosiveFast * (upperPeak - plosiveUpperLevel);
        plosiveBaseline += timing.plosiveSlow * (plosiveLowLevel - plosiveBaseline);

        const float trigger = std::max(1.15f * plosiveUpperLevel, 1.8f * plosiveBaseline) + 0.004f;
        const float excess = unit((plosiveLowLevel - trigger) / std::max(plosiveLowLevel, 0.004f));
        plosiveReduction = follow(plosiveReduction, 0.88f * unit(2.2f * excess),
                                  timing.plosiveAttack, timing.plosiveRelease);
        for (int channel = 0; channel < channels; ++channel) {
            samples[channel][frame] -= amounts.deplosive * plosiveReduction
                * plosiveSplits[static_cast<std::size_t>(channel)].lowBand;
        }
    }

    if (amounts.deplosive == 0.0f && settings.deplosive == 0.0f) {
        plosiveSplits = {};
        plosiveLowLevel = 0.0f;
        plosiveUpperLevel = 0.0f;
        plosiveBaseline = 0.0f;
        plosiveReduction = 0.0f;
    }
}

void Restoration::processAmbience(float* const* samples, int channelCount, int frameCount) noexcept
{
    const int channels = std::clamp(channelCount, 0, 2);
    if (amounts.denoise > 0.0f || settings.denoise > 0.0f) {
        for (int frame = 0; frame < frameCount; ++frame) {
            amounts.denoise = advance(amounts.denoise, settings.denoise, timing.ramp);
            std::array<float, 2> peaks {};
            for (int channel = 0; channel < channels; ++channel) {
                auto& low = noiseSplits[static_cast<std::size_t>(channel)];
                const float sample = samples[channel][frame];
                low += timing.noiseSplit * (sample - low);
                peaks[0] = std::max(peaks[0], std::abs(low));
                peaks[1] = std::max(peaks[1], std::abs(sample - low));
            }

            for (std::size_t bandIndex = 0; bandIndex < noiseBands.size(); ++bandIndex) {
                auto& band = noiseBands[bandIndex];
                band.level += timing.noiseEnvelope * (peaks[bandIndex] - band.level);
                const float change = std::min(band.level - band.floor, 0.001f + band.floor);
                band.floor += change * (change > 0.0f ? timing.floorUp : timing.floorDown);
                const float noiseFraction = band.floor / (band.level + 1.0e-8f);
                const float wantedReduction = 0.78f * unit((noiseFraction - 0.28f) / 0.55f);
                band.reduction = follow(band.reduction, wantedReduction, timing.noiseEngage, timing.noiseRecover);
            }

            for (int channel = 0; channel < channels; ++channel) {
                float& sample = samples[channel][frame];
                const float low = noiseSplits[static_cast<std::size_t>(channel)];
                const float removed = low * noiseBands[0].reduction
                                    + (sample - low) * noiseBands[1].reduction;
                sample -= amounts.denoise * removed;
            }
        }

        if (amounts.denoise == 0.0f && settings.denoise == 0.0f) {
            noiseBands = {};
            noiseSplits = {};
        }
    }

    if (amounts.dereverb == 0.0f && settings.dereverb == 0.0f)
        return;

    for (int frame = 0; frame < frameCount; ++frame) {
        amounts.dereverb = advance(amounts.dereverb, settings.dereverb, timing.ramp);
        float peak = 0.0f;
        for (int channel = 0; channel < channels; ++channel)
            peak = std::max(peak, std::abs(samples[channel][frame]));

        tail.envelope += timing.tailFast * (peak - tail.envelope);
        tail.peak = std::max(tail.peak, tail.envelope);
        if (++tail.samplesInBucket >= timing.samplesPerTailBucket) {
            const auto bucket = static_cast<std::size_t>(tail.bucket);
            const float delayedEnvelope = tail.history[bucket];
            tail.history[bucket] = tail.peak;
            tail.bucket = (tail.bucket + 1) % static_cast<int>(tail.history.size());
            tail.peak = 0.0f;
            tail.samplesInBucket = 0;
            tail.lateEstimate = std::max(0.32f * delayedEnvelope, (1.0f - timing.tailDecay) * tail.lateEstimate);
        }

        const float tailFraction = tail.envelope / (tail.lateEstimate + 1.0e-8f);
        const float estimatedRoom = unit((1.0f - tailFraction) * 1.4f)
                                  * unit(tail.lateEstimate / 0.001f);
        tail.reduction = follow(tail.reduction, 0.68f * estimatedRoom,
                                timing.tailEngage, timing.tailRecover);
        const float gain = 1.0f - amounts.dereverb * tail.reduction;
        for (int channel = 0; channel < channels; ++channel)
            samples[channel][frame] *= gain;
    }

    if (amounts.dereverb == 0.0f && settings.dereverb == 0.0f)
        tail = {};
}

}
