#include "VoiceChain.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <numbers>
#include <string_view>
#include <vector>

namespace {

using shifis::VoiceChain;
using Signal = std::vector<float>;

constexpr int rate = 48000;
int failures = 0;

void check(bool success, std::string_view message)
{
    if (!success) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

bool near(float actual, float expected, float tolerance)
{
    return std::abs(actual - expected) <= tolerance;
}

Signal sine(float frequency, float peak, int frames = rate)
{
    Signal signal(static_cast<std::size_t>(frames));
    const double radiansPerSample = 2.0 * std::numbers::pi * frequency / rate;
    for (int frame = 0; frame < frames; ++frame)
        signal[static_cast<std::size_t>(frame)] = peak * static_cast<float>(std::sin(frame * radiansPerSample));
    return signal;
}

float rms(const Signal& signal, std::size_t start)
{
    double power = 0.0;
    for (std::size_t frame = start; frame < signal.size(); ++frame)
        power += static_cast<double>(signal[frame]) * signal[frame];
    return static_cast<float>(std::sqrt(power / static_cast<double>(signal.size() - start)));
}

VoiceChain::Settings neutral()
{
    VoiceChain::Settings settings;
    settings.highPassEnabled = false;
    settings.limiterEnabled = false;
    settings.meterEnabled = false;
    return settings;
}

VoiceChain::Settings engaged()
{
    VoiceChain::Settings settings;
    settings.inputDb = 3.0f;
    settings.restoration = {0.4f, 0.4f, 0.4f, 0.4f};
    settings.dehumEnabled = true;
    settings.expanderEnabled = true;
    settings.correctiveEnabled = true;
    settings.deesserEnabled = true;
    settings.compressorEnabled = true;
    settings.tonalEnabled = true;
    for (std::size_t band = 0; band < settings.tonalBands.size(); ++band)
        settings.tonalBands[band] = {true, 90.0f * static_cast<float>(band + 1), 1.0f, 1.0f};
    settings.outputDb = 8.0f;
    return settings;
}

void render(VoiceChain& chain, Signal& left, Signal* right = nullptr, std::size_t blockSize = 128)
{
    for (std::size_t start = 0; start < left.size(); start += blockSize) {
        std::array<float*, 2> buffers{left.data() + start, right ? right->data() + start : nullptr};
        chain.process(buffers.data(), right ? 2 : 1, static_cast<int>(std::min(blockSize, left.size() - start)));
    }
}

void passThroughAndBypass()
{
    VoiceChain chain;
    chain.setSettings(neutral());
    chain.prepare(rate);
    const auto original = sine(750.0f, 0.75f);
    auto signal = original;
    render(chain, signal);
    check(signal == original, "neutral stages pass finite samples unchanged");

    auto settings = engaged();
    settings.bypass = true;
    chain.setSettings(settings);
    auto right = original;
    render(chain, signal, &right);
    constexpr std::size_t settled = rate / 100;
    check(std::equal(signal.begin() + settled, signal.end(), original.begin() + settled)
          && std::equal(right.begin() + settled, right.end(), original.begin() + settled),
          "global bypass passes audio on both channels after its transition");
    signal = {std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(),
              std::numeric_limits<float>::quiet_NaN(), 0.125f};
    render(chain, signal);
    check(signal == Signal{0.0f, 0.0f, 0.0f, 0.125f}, "bypass sanitizes non-finite inputs");

    settings = neutral();
    settings.inputDb = 6.0f;
    chain.setSettings(settings);
    chain.reset();
    signal = original;
    render(chain, signal);
    const auto trim = std::pow(10.0f, 6.0f / 20.0f);
    check(near(rms(signal, 0), trim * rms(original, 0), 0.0001f), "input trim applies requested gain");
}

void filters()
{
    auto settings = neutral();
    settings.highPassEnabled = true;
    settings.highPassHz = 100.0f;
    VoiceChain chain;
    chain.setSettings(settings);
    chain.prepare(rate);

    auto low = sine(25.0f, 0.25f);
    auto high = sine(1000.0f, 0.25f);
    const float lowDry = rms(low, rate / 2);
    const float highDry = rms(high, rate / 2);
    render(chain, low);
    chain.reset();
    render(chain, high);
    check(rms(low, rate / 2) < 0.1f * lowDry, "100 Hz high-pass attenuates 25 Hz");
    check(near(rms(high, rate / 2), highDry, 0.002f), "high-pass preserves 1 kHz");

    settings.highPassEnabled = false;
    settings.dehumEnabled = true;
    settings.humHz = 60.0f;
    chain.setSettings(settings);
    chain.reset();
    auto hum = sine(120.0f, 0.25f, 2 * rate);
    render(chain, hum);
    check(rms(hum, rate) < 0.02f, "60 Hz dehum attenuates its second harmonic");
    settings.humHarmonics = 1;
    chain.setSettings(settings);
    chain.reset();
    auto fundamentalOnly = sine(120.0f, 0.25f, 2 * rate);
    const auto drySecond = rms(fundamentalOnly, rate);
    render(chain, fundamentalOnly);
    check(rms(fundamentalOnly, rate) > 0.95f * drySecond,
          "Fundamental-only dehum preserves the second harmonic");

    settings.tonalEnabled = true;
    settings.tonalBands[9] = {true, 1000.0f, -4.0f, 1.0f};
    check(near(VoiceChain::tonalResponseDb(settings, rate, 1000.0f), -4.0f, 0.01f),
          "tonal response includes the tenth control point");
}

void limiterAndStereoLink()
{
    auto settings = neutral();
    settings.limiterEnabled = true;
    settings.ceilingDb = -6.0f;
    VoiceChain chain;
    chain.setSettings(settings);
    chain.prepare(rate);
    Signal left(128, 1.5f);
    Signal right(128, -0.3f);
    render(chain, left, &right);
    const float ceiling = std::pow(10.0f, -6.0f / 20.0f);
    check(std::all_of(left.begin(), left.end(), [ceiling](float sample) { return near(sample, ceiling, 0.0001f); }),
          "sample limiter catches the first over-ceiling sample and holds its ceiling");
    check(std::all_of(right.begin(), right.end(), [ceiling](float sample) { return near(sample, -0.2f * ceiling, 0.0001f); }),
          "linked limiter applies matched gain to the quieter channel");
    check(chain.meters().limiterReductionDb > 8.0f, "limiter reports gain reduction");

    settings.limiterEnabled = false;
    chain.setSettings(settings);
    chain.reset();
    settings.limiterEnabled = true;
    chain.setSettings(settings);
    Signal enabling(128, 1.5f);
    render(chain, enabling);
    check(std::all_of(enabling.begin(), enabling.end(), [ceiling](float sample) { return sample <= ceiling + 0.0001f; }),
          "enabling limiter holds its sample ceiling throughout the fade");
}

void blockIndependenceAndFiniteOutput()
{
    auto left = sine(212.0f, 0.55f);
    auto right = sine(6827.0f, 0.20f);
    for (std::size_t frame = 0; frame < left.size(); ++frame) {
        const float envelope = (frame / 1777) % 2 == 0 ? 0.08f : 1.0f;
        left[frame] *= envelope;
        right[frame] *= envelope;
    }
    left[123] = std::numeric_limits<float>::quiet_NaN();
    right[500] = std::numeric_limits<float>::infinity();
    auto otherLeft = left;
    auto otherRight = right;
    VoiceChain chain;
    chain.setSettings(engaged());
    chain.prepare(rate);
    render(chain, left, &right, 47);
    chain.reset();
    render(chain, otherLeft, &otherRight, 256);
    const auto finite = [](float sample) { return std::isfinite(sample); };
    check(std::all_of(left.begin(), left.end(), finite) && std::all_of(right.begin(), right.end(), finite),
          "engaged chain produces finite output from invalid input samples");
    const auto similar = [](float a, float b) { return near(a, b, 0.000001f); };
    check(std::equal(left.begin(), left.end(), otherLeft.begin(), similar)
          && std::equal(right.begin(), right.end(), otherRight.begin(), similar),
          "static settings produce equivalent signals at different host block sizes");
}

void restoration()
{
    auto settings = neutral();
    settings.restoration.declick = 1.0f;
    VoiceChain chain;
    chain.setSettings(settings);
    chain.prepare(rate);
    Signal click(rate);
    click[rate / 2] = 0.9f;
    render(chain, click);
    check(std::abs(click[rate / 2]) < 0.02f && click[rate / 2 - 1] == 0.0f && click[rate / 2 + 1] == 0.0f,
          "declick reduces an isolated impulse without introducing adjacent samples");

    settings.restoration = {};
    settings.restoration.deplosive = 1.0f;
    chain.setSettings(settings);
    chain.reset();
    auto burst = sine(40.0f, 0.5f, rate / 5);
    for (std::size_t i = 0; i < burst.size(); ++i)
        burst[i] *= static_cast<float>(std::exp(-18.0 * static_cast<double>(i) / rate));
    const float dryLow = rms(burst, 0);
    render(chain, burst);
    check(rms(burst, 0) < 0.8f * dryLow, "deplosive reduces a decaying 40 Hz burst");

    settings.restoration = {};
    settings.restoration.denoise = 1.0f;
    chain.setSettings(settings);
    chain.reset();
    Signal noise(rate * 8);
    std::uint32_t generator = 2027;
    for (auto& sample : noise) {
        generator = 1664525u * generator + 1013904223u;
        sample = 0.02f * (static_cast<float>(generator >> 8) / 8388608.0f - 1.0f);
    }
    const float dryNoise = rms(noise, rate * 7);
    render(chain, noise);
    check(rms(noise, rate * 7) < 0.5f * dryNoise, "denoise learns and reduces stationary broadband noise");

    settings.restoration = {};
    settings.restoration.dereverb = 1.0f;
    chain.setSettings(settings);
    chain.reset();
    auto dryTail = sine(600.0f, 0.4f, rate / 2);
    constexpr std::size_t tailStart = 3840;
    for (std::size_t i = tailStart; i < dryTail.size(); ++i)
        dryTail[i] *= 0.125f * static_cast<float>(std::exp(-11.0 * static_cast<double>(i - tailStart) / rate));
    auto wetTail = dryTail;
    render(chain, wetTail);
    check(std::equal(wetTail.begin(), wetTail.begin() + tailStart, dryTail.begin())
          && rms(wetTail, 5280) < 0.75f * rms(dryTail, 5280), "room-tail reduction preserves direct tone and attenuates a modeled decay");
}

void loudness()
{
    auto settings = neutral();
    settings.meterEnabled = true;
    VoiceChain chain;
    chain.setSettings(settings);
    chain.prepare(rate);
    Signal silent(rate);
    render(chain, silent);
    check(std::isinf(chain.meters().integratedLufs) && chain.meters().integratedLufs < 0.0f,
          "integrated loudness excludes digital silence");

    chain.resetLoudness();
    auto left = sine(1000.0f, 0.1f, 4 * rate);
    render(chain, left);
    const auto mono = chain.meters();
    check(near(mono.momentaryLufs, -23.0f, 0.3f)
          && near(mono.shortTermLufs, -23.0f, 0.3f)
          && near(mono.integratedLufs, -23.0f, 0.3f), "1 kHz mono reference reads approximately -23 LUFS");

    chain.resetLoudness();
    check(std::isinf(chain.meters().momentaryLufs), "reset clears momentary loudness");
    auto right = left;
    render(chain, left, &right);
    check(near(chain.meters().integratedLufs - mono.integratedLufs, 3.0103f, 0.1f),
          "identical stereo channels add 3.01 LU to the mono result");
}

struct MeterSegment {
    double seconds;
    double peakDb;
};

VoiceChain::MeterReading meterReference(int sampleRate, std::initializer_list<MeterSegment> segments)
{
    auto settings = neutral();
    settings.meterEnabled = true;
    VoiceChain chain;
    chain.setSettings(settings);
    chain.prepare(sampleRate);
    std::array<float, 128> left{}, right{};
    std::array<float*, 2> pointers{left.data(), right.data()};
    int elapsed = 0;
    for (const auto segment : segments) {
        const auto frames = static_cast<int>(std::lround(segment.seconds * sampleRate));
        const auto amplitude = std::pow(10.0, segment.peakDb / 20.0);
        for (int start = 0; start < frames; start += 128) {
            const auto count = std::min(128, frames - start);
            for (int frame = 0; frame < count; ++frame) {
                const auto phase = 2.0 * std::numbers::pi * 1000.0 * (elapsed + start + frame) / sampleRate;
                left[frame] = right[frame] = static_cast<float>(amplitude * std::sin(phase));
            }
            chain.process(pointers.data(), 2, count);
        }
        elapsed += frames;
    }
    return chain.meters();
}

void ebuLoudnessReferences()
{
    for (const int sampleRate : {44100, 48000, 96000}) {
        const auto reading = meterReference(sampleRate, {{20.0, -23.0}});
        check(near(reading.momentaryLufs, -23.0f, 0.1f)
              && near(reading.shortTermLufs, -23.0f, 0.1f)
              && near(reading.integratedLufs, -23.0f, 0.1f),
              "EBU Tech 3341 test 1 stereo tone at 44.1, 48, and 96 kHz");
    }
    const auto quiet = meterReference(rate, {{20.0, -33.0}});
    check(near(quiet.momentaryLufs, -33.0f, 0.1f)
          && near(quiet.shortTermLufs, -33.0f, 0.1f)
          && near(quiet.integratedLufs, -33.0f, 0.1f),
          "EBU Tech 3341 test 2 quiet stereo tone");
    check(near(meterReference(rate, {{10.0, -36.0}, {60.0, -23.0}, {10.0, -36.0}}).integratedLufs,
               -23.0f, 0.1f), "EBU Tech 3341 test 3 relative gate");
    check(near(meterReference(rate, {{10.0, -72.0}, {10.0, -36.0}, {60.0, -23.0},
                                     {10.0, -36.0}, {10.0, -72.0}}).integratedLufs,
               -23.0f, 0.1f), "EBU Tech 3341 test 4 absolute and relative gates");
    check(near(meterReference(rate, {{20.0, -26.0}, {20.1, -20.0}, {20.0, -26.0}}).integratedLufs,
               -23.0f, 0.1f), "EBU Tech 3341 test 5 changing level");
}

void benchmark(std::string_view label, const VoiceChain::Settings& settings)
{
    constexpr int duration = 20;
    auto left = sine(191.0f, 0.35f, duration * rate);
    auto right = sine(5923.0f, 0.10f, duration * rate);
    VoiceChain chain;
    chain.setSettings(settings);
    chain.prepare(rate);
    const auto start = std::chrono::steady_clock::now();
    render(chain, left, &right);
    const auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::cout << label << ": " << elapsed * 1000.0 << " ms to process " << duration
              << " seconds, 48 kHz stereo, 128 frames/block (" << 100.0 * elapsed / duration
              << "% of real time on this run)\n";
}

void benchmarkInstances(int sampleRate, int block)
{
    constexpr int instances = 8;
    const int blocks = 20 * sampleRate / block;
    std::array<VoiceChain, instances> chains;
    std::array<std::vector<float>, instances> left, right;
    std::vector<float> sourceLeft(block), sourceRight(block);
    for (int frame = 0; frame < block; ++frame) {
        sourceLeft[frame] = 0.35f * std::sin(2.0 * std::numbers::pi * 191.0 * frame / sampleRate);
        sourceRight[frame] = 0.10f * std::sin(2.0 * std::numbers::pi * 5923.0 * frame / sampleRate);
    }
    for (int instance = 0; instance < instances; ++instance) {
        chains[instance].setSettings(engaged());
        chains[instance].prepare(sampleRate);
        left[instance].resize(block);
        right[instance].resize(block);
    }
    std::vector<double> times;
    times.reserve(blocks);
    for (int iteration = 0; iteration < blocks; ++iteration) {
        for (int instance = 0; instance < instances; ++instance) {
            std::copy(sourceLeft.begin(), sourceLeft.end(), left[instance].begin());
            std::copy(sourceRight.begin(), sourceRight.end(), right[instance].begin());
        }
        const auto start = std::chrono::steady_clock::now();
        for (int instance = 0; instance < instances; ++instance) {
            std::array<float*, 2> pointers{left[instance].data(), right[instance].data()};
            chains[instance].process(pointers.data(), 2, block);
        }
        times.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
    }
    std::sort(times.begin(), times.end());
    std::cout << instances << " fully enabled instances at " << sampleRate << " Hz, " << block
              << " frames/block: median "
              << times[times.size() / 2] << " ms, p99 " << times[times.size() * 99 / 100]
              << " ms, worst " << times.back() << " ms; host buffer "
              << 1000.0 * block / sampleRate << " ms\n";
}

}

int main(int argc, char* argv[])
{
    passThroughAndBypass();
    filters();
    limiterAndStereoLink();
    blockIndependenceAndFiniteOutput();
    restoration();
    loudness();
    ebuLoudnessReferences();
    if (failures > 0)
        return 1;

    std::cout << "Voice chain checks passed\n";
    if (argc == 2 && std::string_view(argv[1]) == "--benchmark") {
        benchmark("Factory defaults", {});
        benchmark("Neutral, no loudness", neutral());
        auto compressorOnly = neutral();
        compressorOnly.compressorEnabled = true;
        benchmark("Compressor only", compressorOnly);
        auto expanderOnly = neutral();
        expanderOnly.expanderEnabled = true;
        expanderOnly.expanderThresholdDb = -10.0f;
        benchmark("Expander only", expanderOnly);
        auto tonalOnly = neutral();
        tonalOnly.tonalEnabled = true;
        for (auto& band : tonalOnly.tonalBands)
            band = {true, 1000.0f, 1.0f, 1.0f};
        benchmark("Ten tonal bands", tonalOnly);
        benchmark("All stages and ten EQ bands", engaged());
        for (const int sampleRate : {44100, 48000, 96000})
            for (const int block : {64, 128, 1024})
                benchmarkInstances(sampleRate, block);
    }
    return 0;
}
