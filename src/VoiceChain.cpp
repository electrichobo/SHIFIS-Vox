#include "VoiceChain.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace shifis
{
namespace
{
float safeControl(float value, float minimum, float maximum, float fallback) noexcept
{
    return std::isfinite(value) ? std::clamp(value, minimum, maximum) : fallback;
}

float gainFromDb(float db) noexcept
{
    return std::pow(10.0f, db * 0.05f);
}

float reductionDb(float gain) noexcept
{
    return -20.0f * std::log10(std::max(gain, 1.0e-8f));
}

float flushTiny(float value) noexcept
{
    return std::abs(value) >= 1.0e-20f ? value : 0.0f;
}

float nextMix(float value, bool enabled, float step) noexcept
{
    return enabled ? std::min(1.0f, value + step) : std::max(0.0f, value - step);
}

float timeCoefficient(double rate, float ms) noexcept
{
    return static_cast<float>(-std::expm1(-1000.0 / (rate * ms)));
}

float follow(float envelope, float input, float attack, float release) noexcept
{
    return envelope + (input - envelope) * (input > envelope ? attack : release);
}

float smoothGain(float target, float current, float step) noexcept
{
    const auto error = target - current;
    return std::abs(error) < 1.0e-5f ? target : current + step * error;
}

float channelPeak(float* const* samples, int channels, int frame) noexcept
{
    const auto peak = std::abs(samples[0][frame]);
    return channels == 2 ? std::max(peak, std::abs(samples[1][frame])) : peak;
}

float toLufs(double energy) noexcept
{
    return energy > 1.0e-20 ? static_cast<float>(-0.691 + 10.0 * std::log10(energy))
                            : -std::numeric_limits<float>::infinity();
}

double filterAngle(double rate, float hz, float fallback) noexcept
{
    return 2.0 * std::numbers::pi * safeControl(hz, 10.0f, static_cast<float>(rate * 0.45), fallback) / rate;
}

bool sameBand(const VoiceChain::Band& a, const VoiceChain::Band& b) noexcept
{
    return a.hz == b.hz && a.db == b.db && a.q == b.q && a.type == b.type;
}
}

float VoiceChain::Coefficients::responseDb(double radians) const noexcept
{
    const auto c1 = std::cos(radians), c2 = std::cos(2.0 * radians);
    const auto s1 = std::sin(radians), s2 = std::sin(2.0 * radians);
    const auto numerator = std::hypot(b0 + b1 * c1 + b2 * c2, b1 * s1 + b2 * s2);
    const auto denominator = std::hypot(1.0 + a1 * c1 + a2 * c2, a1 * s1 + a2 * s2);
    return static_cast<float>(20.0 * std::log10(std::max(1.0e-8, numerator / denominator)));
}

float VoiceChain::Biquad::tick(float input, int channel) noexcept
{
    const auto& c = coefficients;
    const auto output = c.b0 * input + z1[channel];
    z1[channel] = c.b1 * input - c.a1 * output + z2[channel];
    z2[channel] = c.b2 * input - c.a2 * output;
    return static_cast<float>(output);
}

void VoiceChain::Biquad::removeDenormals() noexcept
{
    for (auto* states : { &z1, &z2 })
        for (auto& state : *states)
            if (std::abs(state) < 1.0e-20)
                state = 0.0;
}

void VoiceChain::Biquad::setTarget(Coefficients next, int frames) noexcept
{
    target = next;
    transitionFrames = frames;
    if (frames == 0)
        coefficients = target;
}

void VoiceChain::Biquad::advanceCoefficients() noexcept
{
    if (transitionFrames == 0)
        return;

    const auto weight = 1.0 / transitionFrames;
    coefficients.b0 = std::lerp(coefficients.b0, target.b0, weight);
    coefficients.b1 = std::lerp(coefficients.b1, target.b1, weight);
    coefficients.b2 = std::lerp(coefficients.b2, target.b2, weight);
    coefficients.a1 = std::lerp(coefficients.a1, target.a1, weight);
    coefficients.a2 = std::lerp(coefficients.a2, target.a2, weight);
    --transitionFrames;
}

void VoiceChain::Filter::process(float* const* samples, int channels, int frames,
                                 bool enabled, float step) noexcept
{
    if (!enabled && mix == 0.0f)
    {
        if (filter.transitionFrames > 0)
            filter.setTarget(filter.target, 0);
        return;
    }

    for (int frame = 0; frame < frames; ++frame)
    {
        mix = nextMix(mix, enabled, step);
        filter.advanceCoefficients();
        for (int channel = 0; channel < channels; ++channel)
        {
            auto& dry = samples[channel][frame];
            const auto wet = filter.tick(dry, channel);
            dry = std::lerp(dry, wet, mix);
        }
        if (!enabled && mix == 0.0f)
        {
            filter.z1 = {};
            filter.z2 = {};
            return;
        }
    }
    filter.removeDenormals();
}

VoiceChain::Coefficients VoiceChain::highPassCoefficients(double rate, float hz) noexcept
{
    const auto angle = filterAngle(rate, hz, 75.0f);
    const auto cosine = std::cos(angle);
    const auto alpha = std::sin(angle) / std::numbers::sqrt2;
    const auto a0 = 1.0 + alpha;
    const auto gain = (1.0 + cosine) / a0;
    return { gain * 0.5, -gain, gain * 0.5, -2.0 * cosine / a0, (1.0 - alpha) / a0 };
}

VoiceChain::Coefficients VoiceChain::notchCoefficients(double rate, float hz) noexcept
{
    const auto angle = filterAngle(rate, hz, 60.0f);
    const auto alpha = std::sin(angle) / 50.0;
    const auto a0 = 1.0 + alpha;
    const auto middle = -2.0 * std::cos(angle) / a0;
    return { 1.0 / a0, middle, 1.0 / a0, middle, (1.0 - alpha) / a0 };
}

VoiceChain::Coefficients VoiceChain::bandCoefficients(double rate, Band band) noexcept
{
    const auto gain = safeControl(band.db, -24.0f, 24.0f, 0.0f);
    if (gain == 0.0f)
        return {};

    const auto angle = filterAngle(rate, band.hz, 1000.0f);
    const auto c = std::cos(angle);
    const auto q = safeControl(band.q, 0.2f, 16.0f, 1.0f);
    const auto a = std::pow(10.0, static_cast<double>(gain) / 40.0);
    const auto alpha = std::sin(angle) / (2.0 * q);
    const auto t = 2.0 * std::sqrt(a) * alpha;
    const auto p = a + 1.0, m = a - 1.0;

    if (band.type == BandType::lowShelf)
    {
        const auto a0 = p + m * c + t;
        return { a * (p - m * c + t) / a0, 2.0 * a * (m - p * c) / a0,
                 a * (p - m * c - t) / a0, -2.0 * (m + p * c) / a0, (p + m * c - t) / a0 };
    }
    if (band.type == BandType::highShelf)
    {
        const auto a0 = p - m * c + t;
        return { a * (p + m * c + t) / a0, -2.0 * a * (m + p * c) / a0,
                 a * (p + m * c - t) / a0, 2.0 * (m - p * c) / a0, (p - m * c - t) / a0 };
    }

    const auto a0 = 1.0 + alpha / a;
    return { (1.0 + alpha * a) / a0, -2.0 * c / a0, (1.0 - alpha * a) / a0,
             -2.0 * c / a0, (1.0 - alpha / a) / a0 };
}

float VoiceChain::tonalResponseDb(const Settings& settings, double rate, float frequency) noexcept
{
    if (!settings.tonalEnabled || !std::isfinite(rate) || rate < 8000.0)
        return 0.0f;

    const auto radians = 2.0 * std::numbers::pi * safeControl(frequency, 0.0f, static_cast<float>(rate * 0.5), 0.0f) / rate;
    float db = 0.0f;
    for (const auto band : settings.tonalBands)
        if (band.enabled)
            db += bandCoefficients(rate, band).responseDb(radians);
    return db;
}

void VoiceChain::prepare(double rate) noexcept
{
    sampleRate = std::isfinite(rate) && rate >= 8000.0 && rate <= 768000.0 ? rate : 48000.0;
    rampStep = static_cast<float>(200.0 / sampleRate);
    expandAttack = timeCoefficient(sampleRate, settings.expanderAttackMs);
    expandRelease = timeCoefficient(sampleRate, settings.expanderReleaseMs);
    deessAttack = timeCoefficient(sampleRate, 0.4f);
    deessRelease = timeCoefficient(sampleRate, 45.0f);
    limiterRelease = timeCoefficient(sampleRate, settings.limiterReleaseMs);
    restoration.prepare(sampleRate);
    loudness.prepare(sampleRate);
    refreshFilters(settings, true);
    prepared = true;
    reset();
}

void VoiceChain::reset() noexcept
{
    resetProcessors();
    globalMix = settings.bypass ? 0.0f : 1.0f;
    reading = {};
    resetLoudness();
}

void VoiceChain::resetProcessors() noexcept
{
    inputGain = inputTarget;
    outputGain = outputTarget;
    for (auto* state : { &expander, &deesser, &compressor })
        state->envelope = 0.0f;
    expander.mix = static_cast<float>(settings.expanderEnabled);
    deesser.mix = static_cast<float>(settings.deesserEnabled);
    compressor.mix = static_cast<float>(settings.compressorEnabled);
    limiterGain = 1.0f;
    limiterMix = static_cast<float>(settings.limiterEnabled);
    const auto clear = [](Biquad& filter) {
        filter.z1 = {};
        filter.z2 = {};
        filter.setTarget(filter.target, 0);
    };
    highPass.mix = static_cast<float>(settings.highPassEnabled);
    corrective.mix = static_cast<float>(settings.correctiveEnabled && settings.correctiveDb != 0.0f);
    clear(highPass.filter);
    clear(corrective.filter);
    clear(deesserHighPass);
    for (std::size_t i = 0; i < hum.size(); ++i)
    {
        clear(hum[i].filter);
        hum[i].mix = static_cast<float>(settings.dehumEnabled && static_cast<int>(i) < settings.humHarmonics);
    }
    for (std::size_t band = 0; band < tone.size(); ++band)
    {
        clear(tone[band].filter);
        tone[band].mix = static_cast<float>(settings.tonalEnabled && settings.tonalBands[band].enabled
                                           && settings.tonalBands[band].db != 0.0f);
    }
    restoration.reset();
}

void VoiceChain::resetLoudness() noexcept
{
    loudness.reset();
    const auto silence = toLufs(0.0);
    reading.momentaryLufs = silence;
    reading.shortTermLufs = silence;
    reading.integratedLufs = silence;
}

void VoiceChain::refreshFilters(const Settings& previous, bool all) noexcept
{
    const auto frames = all ? 0 : static_cast<int>(std::round(sampleRate * 0.005));
    if (all || settings.highPassHz != previous.highPassHz)
        highPass.filter.setTarget(highPassCoefficients(sampleRate, settings.highPassHz), frames);
    if (all || settings.humHz != previous.humHz)
    {
        const auto fundamental = safeControl(settings.humHz, 45.0f, 65.0f, 60.0f);
        for (std::size_t i = 0; i < hum.size(); ++i)
            hum[i].filter.setTarget(notchCoefficients(sampleRate, fundamental * static_cast<float>(i + 1)), frames);
    }
    if (all || settings.correctiveHz != previous.correctiveHz || settings.correctiveDb != previous.correctiveDb
        || settings.correctiveQ != previous.correctiveQ)
        corrective.filter.setTarget(bandCoefficients(sampleRate,
            { true, settings.correctiveHz, settings.correctiveDb, settings.correctiveQ, BandType::bell }), frames);
    if (all || settings.deesserHz != previous.deesserHz)
    {
        const auto warped = std::tan(filterAngle(sampleRate, settings.deesserHz, 6500.0f) * 0.5);
        const auto gain = 1.0 / (1.0 + warped);
        deesserHighPass.setTarget({ gain, -gain, 0.0, (warped - 1.0) * gain, 0.0 }, frames);
    }
    if (all || settings.compressorAttackMs != previous.compressorAttackMs)
        compressAttack = timeCoefficient(sampleRate, safeControl(settings.compressorAttackMs, 0.1f, 100.0f, 12.0f));
    if (all || settings.compressorReleaseMs != previous.compressorReleaseMs)
        compressRelease = timeCoefficient(sampleRate, safeControl(settings.compressorReleaseMs, 10.0f, 2000.0f, 130.0f));
    if (all || settings.expanderAttackMs != previous.expanderAttackMs)
        expandAttack = timeCoefficient(sampleRate, safeControl(settings.expanderAttackMs, 0.1f, 50.0f, 2.0f));
    if (all || settings.expanderReleaseMs != previous.expanderReleaseMs)
        expandRelease = timeCoefficient(sampleRate, safeControl(settings.expanderReleaseMs, 10.0f, 1000.0f, 120.0f));
    if (all || settings.limiterReleaseMs != previous.limiterReleaseMs)
        limiterRelease = timeCoefficient(sampleRate, safeControl(settings.limiterReleaseMs, 10.0f, 1000.0f, 75.0f));
    for (std::size_t band = 0; band < tone.size(); ++band)
        if (all || !sameBand(settings.tonalBands[band], previous.tonalBands[band]))
            tone[band].filter.setTarget(bandCoefficients(sampleRate, settings.tonalBands[band]), frames);
}

void VoiceChain::setSettings(const Settings& next) noexcept
{
    const auto previous = settings;
    settings = next;
    if (prepared)
        refreshFilters(previous, false);
    if (next.inputEnabled != previous.inputEnabled || next.inputDb != previous.inputDb)
        inputTarget = next.inputEnabled ? gainFromDb(safeControl(next.inputDb, -48.0f, 36.0f, 0.0f)) : 1.0f;
    if (next.outputEnabled != previous.outputEnabled || next.outputDb != previous.outputDb)
        outputTarget = next.outputEnabled ? gainFromDb(safeControl(next.outputDb, -48.0f, 36.0f, 0.0f)) : 1.0f;
    if (next.meterEnabled != previous.meterEnabled)
        resetLoudness();
    restoration.setSettings(next.restoration);
}

void VoiceChain::processExpander(float* const* samples, int channels, int frames) noexcept
{
    if (!settings.expanderEnabled && expander.mix == 0.0f)
        return;

    const auto threshold = gainFromDb(safeControl(settings.expanderThresholdDb, -80.0f, 0.0f, -45.0f));
    const auto slope = safeControl(settings.expanderRatio, 1.0f, 20.0f, 2.0f) - 1.0f;
    const auto floor = gainFromDb(-safeControl(settings.expanderRangeDb, 0.0f, 80.0f, 12.0f));
    const auto floorInput = threshold * std::pow(floor, 1.0f / std::max(slope, 0.01f));
    float lowestGain = 1.0f;
    for (int frame = 0; frame < frames; ++frame)
    {
        expander.mix = nextMix(expander.mix, settings.expanderEnabled, rampStep);
        expander.envelope = follow(expander.envelope, channelPeak(samples, channels, frame),
                                   expandAttack, expandRelease);
        float gain = 1.0f;
        if (slope > 0.0f && expander.envelope < threshold)
            gain = expander.envelope <= floorInput ? floor : std::pow(expander.envelope / threshold, slope);
        gain = 1.0f + expander.mix * (gain - 1.0f);
        lowestGain = std::min(lowestGain, gain);
        for (int channel = 0; channel < channels; ++channel)
            samples[channel][frame] *= gain;
    }
    expander.envelope = expander.mix == 0.0f ? 0.0f : flushTiny(expander.envelope);
    reading.expanderReductionDb = std::max(reading.expanderReductionDb, reductionDb(lowestGain));
}

void VoiceChain::processDeesser(float* const* samples, int channels, int frames) noexcept
{
    if (!settings.deesserEnabled && deesser.mix == 0.0f)
    {
        if (deesserHighPass.transitionFrames > 0)
            deesserHighPass.setTarget(deesserHighPass.target, 0);
        return;
    }

    const auto threshold = gainFromDb(safeControl(settings.deesserThresholdDb, -80.0f, 0.0f, -25.0f));
    const auto floor = gainFromDb(-safeControl(settings.deesserRangeDb, 0.0f, 24.0f, 5.0f));
    float lowestGain = 1.0f;
    for (int frame = 0; frame < frames; ++frame)
    {
        deesser.mix = nextMix(deesser.mix, settings.deesserEnabled, rampStep);
        deesserHighPass.advanceCoefficients();
        float peak = 0.0f;
        float treble[2] {};
        for (int channel = 0; channel < channels; ++channel)
        {
            treble[channel] = deesserHighPass.tick(samples[channel][frame], channel);
            peak = std::max(peak, std::abs(treble[channel]));
        }
        deesser.envelope = follow(deesser.envelope, peak, deessAttack, deessRelease);
        const auto gain = deesser.envelope > threshold ? std::max(floor, threshold / deesser.envelope) : 1.0f;
        const auto blend = deesser.mix * (gain - 1.0f);
        lowestGain = std::min(lowestGain, 1.0f + blend);
        for (int channel = 0; channel < channels; ++channel)
            samples[channel][frame] += blend * treble[channel];
    }
    deesser.envelope = deesser.mix == 0.0f ? 0.0f : flushTiny(deesser.envelope);
    if (deesser.mix == 0.0f)
    {
        deesserHighPass.z1 = {};
        deesserHighPass.z2 = {};
    }
    deesserHighPass.removeDenormals();
    reading.deesserReductionDb = std::max(reading.deesserReductionDb, reductionDb(lowestGain));
}

void VoiceChain::processCompressor(float* const* samples, int channels, int frames) noexcept
{
    if (!settings.compressorEnabled && compressor.mix == 0.0f)
        return;

    const auto threshold = gainFromDb(safeControl(settings.compressorThresholdDb, -80.0f, 0.0f, -18.0f));
    const auto slope = 1.0f / safeControl(settings.compressorRatio, 1.0f, 20.0f, 2.0f) - 1.0f;
    float lowestGain = 1.0f;
    for (int frame = 0; frame < frames; ++frame)
    {
        compressor.mix = nextMix(compressor.mix, settings.compressorEnabled, rampStep);
        compressor.envelope = follow(compressor.envelope, channelPeak(samples, channels, frame),
                                     compressAttack, compressRelease);
        const auto gain = compressor.envelope > threshold && slope < 0.0f
            ? std::pow(compressor.envelope / threshold, slope) : 1.0f;
        const auto blend = 1.0f + compressor.mix * (gain - 1.0f);
        lowestGain = std::min(lowestGain, blend);
        for (int channel = 0; channel < channels; ++channel)
            samples[channel][frame] *= blend;
    }
    compressor.envelope = compressor.mix == 0.0f ? 0.0f : flushTiny(compressor.envelope);
    reading.compressorReductionDb = std::max(reading.compressorReductionDb, reductionDb(lowestGain));
}

void VoiceChain::processLimiter(float* const* samples, int channels, int frames) noexcept
{
    if (!settings.limiterEnabled && limiterMix == 0.0f)
        return;

    const auto ceiling = gainFromDb(safeControl(settings.ceilingDb, -36.0f, 0.0f, -1.5f));
    float lowestGain = 1.0f;
    for (int frame = 0; frame < frames; ++frame)
    {
        limiterMix = nextMix(limiterMix, settings.limiterEnabled, rampStep);
        const auto peak = channelPeak(samples, channels, frame);
        const auto limit = peak > ceiling ? ceiling / peak : 1.0f;
        limiterGain = std::min(limit, limiterGain + limiterRelease * (1.0f - limiterGain));
        const auto blend = settings.limiterEnabled
            ? std::min(1.0f + limiterMix * (limiterGain - 1.0f), limit)
            : 1.0f + limiterMix * (limiterGain - 1.0f);
        lowestGain = std::min(lowestGain, blend);
        for (int channel = 0; channel < channels; ++channel)
            samples[channel][frame] *= blend;
    }
    if (limiterMix == 0.0f)
        limiterGain = 1.0f;
    reading.limiterReductionDb = std::max(reading.limiterReductionDb, reductionDb(lowestGain));
}

void VoiceChain::renderWet(float* const* samples, int channels, int frames) noexcept
{
    const bool applyingTrim = inputGain != 1.0f || inputTarget != 1.0f;
    for (int frame = 0; frame < frames; ++frame)
    {
        if (applyingTrim)
            inputGain = smoothGain(inputTarget, inputGain, rampStep);
        for (int channel = 0; channel < channels; ++channel)
        {
            auto& sample = samples[channel][frame];
            sample = std::clamp(sample, -64.0f, 64.0f) * inputGain;
        }
        reading.inputPeak = std::max(reading.inputPeak, channelPeak(samples, channels, frame));
    }

    restoration.processDeclick(samples, channels, frames);
    restoration.processDeplosive(samples, channels, frames);
    highPass.process(samples, channels, frames, settings.highPassEnabled, rampStep);
    for (std::size_t i = 0; i < hum.size(); ++i)
        hum[i].process(samples, channels, frames, settings.dehumEnabled && static_cast<int>(i) < settings.humHarmonics, rampStep);
    restoration.processAmbience(samples, channels, frames);
    processExpander(samples, channels, frames);
    corrective.process(samples, channels, frames, settings.correctiveEnabled && settings.correctiveDb != 0.0f, rampStep);
    processDeesser(samples, channels, frames);
    processCompressor(samples, channels, frames);
    for (std::size_t band = 0; band < tone.size(); ++band)
        tone[band].process(samples, channels, frames,
                           settings.tonalEnabled && settings.tonalBands[band].enabled && settings.tonalBands[band].db != 0.0f,
                           rampStep);
    if (outputGain != 1.0f || outputTarget != 1.0f)
        for (int frame = 0; frame < frames; ++frame)
        {
            outputGain = smoothGain(outputTarget, outputGain, rampStep);
            for (int channel = 0; channel < channels; ++channel)
                samples[channel][frame] *= outputGain;
        }
    processLimiter(samples, channels, frames);
}

void VoiceChain::process(float* const* samples, int channels, int frames) noexcept
{
    if (!prepared || channels < 1 || channels > 2 || frames <= 0)
        return;

    reading.preTrimPeak = 0.0f;
    reading.inputPeak = 0.0f;
    reading.outputPeak = 0.0f;
    reading.outputRms = 0.0f;
    reading.expanderReductionDb = 0.0f;
    reading.deesserReductionDb = 0.0f;
    reading.compressorReductionDb = 0.0f;
    reading.limiterReductionDb = 0.0f;
    for (int channel = 0; channel < channels; ++channel)
        for (int frame = 0; frame < frames; ++frame)
        {
            auto& sample = samples[channel][frame];
            sample = std::isfinite(sample) ? sample : 0.0f;
            reading.preTrimPeak = std::max(reading.preTrimPeak, std::abs(sample));
        }

    const auto destinationMix = settings.bypass ? 0.0f : 1.0f;
    int cursor = 0;
    if (globalMix != destinationMix)
    {
        constexpr int block = 128;
        float wet[2][block];
        float* pointers[] = { wet[0], wet[1] };
        while (cursor < frames && globalMix != destinationMix)
        {
            const auto length = std::min(block, frames - cursor);
            for (int channel = 0; channel < channels; ++channel)
                std::copy_n(samples[channel] + cursor, length, wet[channel]);
            renderWet(pointers, channels, length);
            for (int frame = 0; frame < length; ++frame)
            {
                globalMix = nextMix(globalMix, !settings.bypass, rampStep);
                for (int channel = 0; channel < channels; ++channel)
                {
                    auto& dry = samples[channel][cursor + frame];
                    dry = std::lerp(dry, wet[channel][frame], globalMix);
                }
            }
            cursor += length;
        }
        if (globalMix == 0.0f)
            resetProcessors();
    }
    if (cursor < frames && globalMix == 1.0f)
    {
        float* remainder[] = { samples[0] + cursor, channels == 2 ? samples[1] + cursor : nullptr };
        renderWet(remainder, channels, frames - cursor);
    }
    if (globalMix == 0.0f)
        reading.inputPeak = std::max(reading.inputPeak, reading.preTrimPeak);

    double squares = 0.0;
    for (int channel = 0; channel < channels; ++channel)
        for (int frame = 0; frame < frames; ++frame)
        {
            const auto sample = samples[channel][frame];
            reading.outputPeak = std::max(reading.outputPeak, std::abs(sample));
            squares += static_cast<double>(sample) * sample;
        }
    reading.outputRms = static_cast<float>(std::sqrt(squares / (static_cast<double>(channels) * frames)));
    if (settings.meterEnabled)
        loudness.add(samples, channels, frames, reading);
}

void VoiceChain::Loudness::prepare(double rate) noexcept
{
    const auto shelfWarp = std::tan(std::numbers::pi * 1681.974450955533 / rate);
    const auto shelfQ = 0.7071752369554196;
    const auto highGain = std::pow(10.0, 3.999843853973347 / 20.0);
    const auto bandGain = std::pow(highGain, 0.4996667741545416);
    const auto shelfNorm = 1.0 + shelfWarp / shelfQ + shelfWarp * shelfWarp;
    shelf.coefficients = {
        (highGain + bandGain * shelfWarp / shelfQ + shelfWarp * shelfWarp) / shelfNorm,
        2.0 * (shelfWarp * shelfWarp - highGain) / shelfNorm,
        (highGain - bandGain * shelfWarp / shelfQ + shelfWarp * shelfWarp) / shelfNorm,
        2.0 * (shelfWarp * shelfWarp - 1.0) / shelfNorm,
        (1.0 - shelfWarp / shelfQ + shelfWarp * shelfWarp) / shelfNorm
    };

    const auto passWarp = std::tan(std::numbers::pi * 38.13547087602444 / rate);
    const auto passQ = 0.5003270373238773;
    const auto passNorm = 1.0 + passWarp / passQ + passWarp * passWarp;
    highPass.coefficients = {
        1.0, -2.0, 1.0,
        2.0 * (passWarp * passWarp - 1.0) / passNorm,
        (1.0 - passWarp / passQ + passWarp * passWarp) / passNorm
    };
    blockSamples = static_cast<int>(std::round(rate / 10.0));
    reset();
}

void VoiceChain::Loudness::reset() noexcept
{
    shelf.z1 = {};
    shelf.z2 = {};
    highPass.z1 = {};
    highPass.z2 = {};
    recent = {};
    gatedEnergy = {};
    gatedCount = {};
    absoluteCount = 0;
    absoluteEnergy = 0.0;
    energy = 0.0;
    samples = 0;
    write = 0;
    filled = 0;
}

void VoiceChain::Loudness::add(float* const* data, int channels, int frames, MeterReading& meters) noexcept
{
    for (int frame = 0; frame < frames; ++frame)
    {
        for (int channel = 0; channel < channels; ++channel)
        {
            const auto bounded = std::clamp(data[channel][frame], -64.0f, 64.0f);
            const auto weighted = static_cast<double>(highPass.tick(shelf.tick(bounded, channel), channel));
            energy += weighted * weighted;
        }
        if (++samples == blockSamples)
            finishBlock(meters);
    }
    shelf.removeDenormals();
    highPass.removeDenormals();
}

void VoiceChain::Loudness::finishBlock(MeterReading& meters) noexcept
{
    recent[static_cast<std::size_t>(write)] = energy / blockSamples;
    energy = 0.0;
    samples = 0;
    write = (write + 1) % 30;
    filled = std::min(filled + 1, 30);
    if (filled < 4)
        return;

    double mean = 0.0;
    for (int i = 1; i <= 4; ++i)
        mean += recent[static_cast<std::size_t>((write + 30 - i) % 30)] * 0.25;
    meters.momentaryLufs = toLufs(mean);
    if (filled == 30)
    {
        double sum = 0.0;
        for (const auto interval : recent)
            sum += interval;
        meters.shortTermLufs = toLufs(sum / 30.0);
    }

    if (meters.momentaryLufs <= -70.0f)
        return;

    // Histogram buckets bound the memory of the integrated meter across long broadcasts.
    const auto bin = static_cast<std::size_t>(std::clamp(std::lround((meters.momentaryLufs + 70.0f) * 10.0f), 0l, 1100l));
    gatedEnergy[bin] += mean;
    ++gatedCount[bin];
    absoluteEnergy += mean;
    ++absoluteCount;
    const auto relativeGate = toLufs(absoluteEnergy / static_cast<double>(absoluteCount)) - 10.0f;
    const auto first = static_cast<std::size_t>(std::clamp(std::lround((relativeGate + 70.0f) * 10.0f), 0l, 1100l));
    double sum = 0.0;
    std::uint64_t count = 0;
    for (std::size_t i = first; i < gatedCount.size(); ++i)
    {
        sum += gatedEnergy[i];
        count += gatedCount[i];
    }
    if (count > 0)
        meters.integratedLufs = toLufs(sum / static_cast<double>(count));
}
}
