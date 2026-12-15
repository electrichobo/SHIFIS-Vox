#include "Plugin.h"
#include <cmath>

namespace shifis {

juce::String bandId(int band, const char* field)
{
    return "tone" + juce::String(band + 1) + field;
}

const std::vector<Control>& controls()
{
    static const auto list = [] {
        std::vector<Control> result;
        auto toggle = [&](Stage stage, const char* id, const char* name, bool initial, int band = -1) {
            result.push_back({stage, id, name, {}, 0, 1, initial ? 1.0f : 0.0f, 1, 0, Control::toggle, band});
        };
        auto dial = [&](Stage stage, juce::String id, juce::String name, const char* unit,
                        float low, float high, float initial, float step, float centre = 0, int band = -1) {
            result.push_back({stage, id, name, unit, low, high, initial, step, centre, Control::dial, band});
        };
        auto amount = [&](Stage stage, const char* enabled, const char* name, const char* id) {
            toggle(stage, enabled, name, false);
            dial(stage, id, "Amount", "%", 0, 100, 20, 1);
        };

        toggle(Stage::count, "bypass", "Global bypass", false);
        toggle(Stage::input, "inputOn", "Input trim", true);
        dial(Stage::input, "inputDb", "Trim", "dB", -24, 24, 0, 0.1f);
        amount(Stage::declick, "clickOn", "Declick", "click");
        amount(Stage::plosive, "plosiveOn", "Deplosive", "plosive");
        toggle(Stage::highPass, "highOn", "High-pass", true);
        dial(Stage::highPass, "highHz", "Cutoff", "Hz", 35, 180, 75, 1, 80);
        toggle(Stage::hum, "humOn", "Dehum", false);
        dial(Stage::hum, "humHz", "Mains frequency", "Hz", 50, 60, 60, 10);
        amount(Stage::noise, "noiseOn", "Denoise", "noise");
        amount(Stage::room, "roomOn", "De-reverb", "room");
        toggle(Stage::expander, "expandOn", "Expander", false);
        dial(Stage::expander, "expandThreshold", "Threshold", "dBFS", -80, -15, -45, 0.1f);
        dial(Stage::expander, "expandRatio", "Ratio", ":1", 1, 10, 2, 0.1f, 3);
        dial(Stage::expander, "expandRange", "Range", "dB", 0, 60, 12, 0.1f, 15);
        toggle(Stage::corrective, "correctOn", "Corrective EQ", false);
        dial(Stage::corrective, "correctHz", "Frequency", "Hz", 40, 12000, 250, 1, 700);
        dial(Stage::corrective, "correctDb", "Gain", "dB", -18, 12, -2, 0.1f);
        dial(Stage::corrective, "correctQ", "Q", "", 0.25f, 12, 1, 0.01f, 2);
        toggle(Stage::deesser, "essOn", "De-esser", false);
        dial(Stage::deesser, "essHz", "Frequency", "Hz", 2500, 12000, 6500, 1, 6000);
        dial(Stage::deesser, "essThreshold", "Threshold", "dBFS", -60, -6, -25, 0.1f);
        dial(Stage::deesser, "essRange", "Range", "dB", 0, 15, 5, 0.1f);
        toggle(Stage::compressor, "compOn", "Compressor", false);
        dial(Stage::compressor, "compThreshold", "Threshold", "dBFS", -55, 0, -18, 0.1f);
        dial(Stage::compressor, "compRatio", "Ratio", ":1", 1, 10, 2, 0.1f, 3);
        dial(Stage::compressor, "compAttack", "Attack", "ms", 1, 80, 12, 0.1f, 10);
        dial(Stage::compressor, "compRelease", "Release", "ms", 20, 500, 130, 1, 110);
        toggle(Stage::tonal, "toneOn", "Tonal EQ", false);
        constexpr float frequencies[]{65, 110, 180, 300, 500, 900, 1600, 3000, 5500, 10000};
        for (int band = 0; band < 10; ++band) {
            const auto prefix = "Band " + juce::String(band + 1) + " ";
            toggle(Stage::tonal, bandId(band, "On").toRawUTF8(), (prefix + "enabled").toRawUTF8(), false, band);
            dial(Stage::tonal, bandId(band, "Hz"), prefix + "frequency", "Hz", 25, 20000, frequencies[band], 1, 800, band);
            dial(Stage::tonal, bandId(band, "Db"), prefix + "gain", "dB", -15, 15, 0, 0.1f, 0, band);
            dial(Stage::tonal, bandId(band, "Q"), prefix + "Q", "", 0.25f, 12, 1, 0.01f, 2, band);
            result.push_back({Stage::tonal, bandId(band, "Shape"), prefix + "shape", {}, 0, 2, 0, 1, 0, Control::shape, band});
        }
        toggle(Stage::output, "outputOn", "Output trim", true);
        dial(Stage::output, "outputDb", "Trim", "dB", -24, 18, 0, 0.1f);
        toggle(Stage::limiter, "limitOn", "Limiter", true);
        dial(Stage::limiter, "ceiling", "Sample ceiling", "dBFS", -12, 0, -1.5f, 0.1f);
        toggle(Stage::meter, "meterOn", "Loudness meter", true);
        dial(Stage::hum, "humHarmonics", "Harmonics", "", 1, 3, 3, 1);
        dial(Stage::expander, "expandAttack", "Attack", "ms", 0.1f, 50, 2, 0.1f, 5);
        dial(Stage::expander, "expandRelease", "Release", "ms", 10, 1000, 120, 1, 150);
        dial(Stage::limiter, "limitRelease", "Release", "ms", 10, 1000, 75, 1, 100);
        return result;
    }();
    return list;
}

static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout result;
    for (const auto& control : controls()) {
        const juce::ParameterID id{control.id, 1};
        if (control.kind == Control::toggle) {
            result.add(std::make_unique<juce::AudioParameterBool>(id, control.name, control.initial != 0));
        } else if (control.kind == Control::shape) {
            result.add(std::make_unique<juce::AudioParameterChoice>(id, control.name,
                juce::StringArray{"Bell", "Low shelf", "High shelf"}, 0));
        } else {
            juce::NormalisableRange<float> range(control.minimum, control.maximum, control.step);
            if (control.centre > control.minimum && control.centre < control.maximum)
                range.setSkewForCentre(control.centre);
            result.add(std::make_unique<juce::AudioParameterFloat>(id, control.name, range, control.initial,
                juce::AudioParameterFloatAttributes().withLabel(control.unit)));
        }
    }
    return result;
}

Plugin::Plugin()
    : AudioProcessor(BusesProperties().withInput("Voice Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Voice Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "SHIFIS_VOX", layout())
{
    for (const auto& control : controls())
        values.push_back(parameters.getRawParameterValue(control.id));
}

bool Plugin::isBusesLayoutSupported(const BusesLayout& buses) const
{
    const auto input = buses.getMainInputChannelSet();
    return input == buses.getMainOutputChannelSet()
        && (input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo());
}

void Plugin::prepareToPlay(double rate, int)
{
    chain.prepare(rate);
    processingRate = std::isfinite(rate) && rate >= 8000.0 ? rate : 48000.0;
    displayRate.store(rate, std::memory_order_relaxed);
    setLatencySamples(0);
}

void Plugin::reset() { chain.reset(); }
void Plugin::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) { render(buffer, false); }
void Plugin::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) { render(buffer, true); }
juce::AudioProcessorParameter* Plugin::getBypassParameter() const { return parameters.getParameter("bypass"); }
juce::AudioProcessorEditor* Plugin::createEditor() { return makeConsole(*this); }

void Plugin::render(juce::AudioBuffer<float>& buffer, bool forceBypass)
{
    juce::ScopedNoDenormals noDenormals;
    for (int channel = getTotalNumInputChannels(); channel < buffer.getNumChannels(); ++channel)
        buffer.clear(channel, 0, buffer.getNumSamples());
    size_t index = 0;
    auto next = [&] { return values[index++]->load(std::memory_order_relaxed); };
    auto enabled = [&] { return next() > 0.5f; };
    auto amount = [&] { const auto on = enabled(); const auto percent = next(); return on ? 0.01f * percent : 0.0f; };

    VoiceChain::Settings s;
    s.bypass = enabled() || forceBypass;
    s.inputEnabled = enabled();
    s.inputDb = next();
    s.restoration.declick = amount();
    s.restoration.deplosive = amount();
    s.highPassEnabled = enabled();
    s.highPassHz = next();
    s.dehumEnabled = enabled();
    s.humHz = next();
    s.restoration.denoise = amount();
    s.restoration.dereverb = amount();
    s.expanderEnabled = enabled();
    s.expanderThresholdDb = next();
    s.expanderRatio = next();
    s.expanderRangeDb = next();
    s.correctiveEnabled = enabled();
    s.correctiveHz = next();
    s.correctiveDb = next();
    s.correctiveQ = next();
    s.deesserEnabled = enabled();
    s.deesserHz = next();
    s.deesserThresholdDb = next();
    s.deesserRangeDb = next();
    s.compressorEnabled = enabled();
    s.compressorThresholdDb = next();
    s.compressorRatio = next();
    s.compressorAttackMs = next();
    s.compressorReleaseMs = next();
    s.tonalEnabled = enabled();
    for (auto& band : s.tonalBands) {
        band.enabled = enabled();
        band.hz = next();
        band.db = next();
        band.q = next();
        band.type = static_cast<VoiceChain::BandType>(static_cast<int>(next()));
    }
    s.outputEnabled = enabled();
    s.outputDb = next();
    s.limiterEnabled = enabled();
    s.ceilingDb = next();
    s.meterEnabled = enabled();
    s.humHarmonics = static_cast<int>(next());
    s.expanderAttackMs = next();
    s.expanderReleaseMs = next();
    s.limiterReleaseMs = next();

    if (gainCheckRequest.exchange(false, std::memory_order_acq_rel)) {
        gainCheckMaximum = 0;
        gainCheckRemaining = static_cast<int>(processingRate * 5.0);
        gainCheckState.store(2, std::memory_order_release);
    }
    if (gainCheckRemaining > 0) {
        const auto count = std::min(gainCheckRemaining, buffer.getNumSamples());
        for (int channel = 0; channel < juce::jmin(2, getTotalNumInputChannels()); ++channel) {
            const auto* samples = buffer.getReadPointer(channel);
            for (int frame = 0; frame < count; ++frame)
                if (std::isfinite(samples[frame]))
                    gainCheckMaximum = std::max(gainCheckMaximum, std::abs(samples[frame]));
        }
        gainCheckRemaining -= count;
        if (gainCheckRemaining == 0) {
            gainCheckPeak.store(gainCheckMaximum, std::memory_order_relaxed);
            gainCheckState.store(3, std::memory_order_release);
        }
    }

    if (resetMeter.exchange(false, std::memory_order_relaxed))
        chain.resetLoudness();
    chain.setSettings(s);
    chain.process(buffer.getArrayOfWritePointers(), juce::jmin(2, buffer.getNumChannels()), buffer.getNumSamples());
    const auto& m = chain.meters();
    rawPeak.store(m.preTrimPeak, std::memory_order_relaxed);
    inputPeak.store(m.inputPeak, std::memory_order_relaxed);
    outputPeak.store(m.outputPeak, std::memory_order_relaxed);
    momentary.store(m.momentaryLufs, std::memory_order_relaxed);
    shortTerm.store(m.shortTermLufs, std::memory_order_relaxed);
    integrated.store(m.integratedLufs, std::memory_order_relaxed);
    expansion.store(m.expanderReductionDb, std::memory_order_relaxed);
    deessing.store(m.deesserReductionDb, std::memory_order_relaxed);
    compression.store(m.compressorReductionDb, std::memory_order_relaxed);
    limiting.store(m.limiterReductionDb, std::memory_order_relaxed);
}

float Plugin::value(const juce::String& id) const noexcept
{
    if (auto* parameter = parameters.getRawParameterValue(id))
        return parameter->load(std::memory_order_relaxed);
    return 0;
}

void Plugin::startGainCheck() noexcept
{
    gainCheckState.store(1, std::memory_order_release);
    gainCheckRequest.store(true, std::memory_order_release);
}

float Plugin::suggestedInputDb() const noexcept
{
    if (gainCheckState.load(std::memory_order_acquire) != 3)
        return std::numeric_limits<float>::quiet_NaN();
    const auto peak = gainCheckPeak.load(std::memory_order_relaxed);
    if (!std::isfinite(peak) || peak < 0.004f || peak >= 1.0f)
        return std::numeric_limits<float>::quiet_NaN();
    const auto db = -6.0f - 20.0f * std::log10(peak);
    return db >= -24.0f && db <= 24.0f ? db : std::numeric_limits<float>::quiet_NaN();
}

bool Plugin::writeValue(const juce::String& id, float value)
{
    if (auto* parameter = parameters.getParameter(id)) {
        const auto normalised = parameter->convertTo0to1(value);
        if (parameter->getValue() != normalised) {
            parameter->beginChangeGesture();
            parameter->setValueNotifyingHost(normalised);
            parameter->endChangeGesture();
        }
        return true;
    }
    return false;
}

juce::MemoryBlock Plugin::preset(int stage) const
{
    juce::MemoryOutputStream stream;
    stream.writeInt(0x58564653);
    stream.writeInt(2);
    stream.writeInt(stage);
    for (size_t index = 0; index < controls().size(); ++index) {
        if (stage < 0 || static_cast<int>(controls()[index].stage) == stage) {
            stream.writeInt(static_cast<int>(index));
            stream.writeFloat(values[index]->load(std::memory_order_relaxed));
        }
    }
    return stream.getMemoryBlock();
}

bool Plugin::restorePreset(const void* data, size_t bytes, int stage)
{
    if (data == nullptr || bytes < 20 || bytes > 4096 || (bytes - 12) % 8 != 0)
        return false;
    juce::MemoryInputStream stream(data, bytes, false);
    if (stream.readInt() != 0x58564653)
        return false;
    const auto version = stream.readInt();
    if ((version != 1 && version != 2) || stream.readInt() != stage
        || stage < -2 || stage >= static_cast<int>(Stage::count))
        return false;

    std::vector<std::pair<int, float>> entries;
    const auto legacyEnd = std::find_if(controls().begin(), controls().end(), [](const Control& control) {
        return control.id == "meterOn";
    });
    if (legacyEnd == controls().end()) return false;
    const auto oldCount = static_cast<size_t>(std::distance(controls().begin(), legacyEnd) + 1);
    for (size_t index = 0; index < controls().size(); ++index) {
        const auto& control = controls()[index];
        if (stage >= 0 && static_cast<int>(control.stage) != stage) continue;
        if (version == 1 && index >= oldCount) {
            entries.emplace_back(static_cast<int>(index), control.initial);
            continue;
        }
        if (stream.getNumBytesRemaining() < 8 || stream.readInt() != static_cast<int>(index)) return false;
        const auto number = stream.readFloat();
        if (!std::isfinite(number) || number < control.minimum || number > control.maximum) return false;
        entries.emplace_back(static_cast<int>(index), number);
    }
    if (!stream.isExhausted()) return false;
    for (const auto& [index, number] : entries) {
        const auto& control = controls()[static_cast<size_t>(index)];
        auto* parameter = parameters.getParameter(control.id);
        if (stage == -2)
            parameter->setValueNotifyingHost(parameter->convertTo0to1(number));
        else
            writeValue(control.id, number);
    }
    return true;
}

void Plugin::getStateInformation(juce::MemoryBlock& block) { block = preset(-2); }
void Plugin::setStateInformation(const void* data, int size)
{
    if (size > 0)
        restorePreset(data, static_cast<size_t>(size), -2);
}

void Plugin::applyFactory(int profile)
{
    if (profile < 1 || profile > 7)
        return;
    for (const auto& control : controls()) {
        if (control.stage != Stage::input)
            writeValue(control.id, control.initial);
    }
    if (profile == 1)
        return;

    if (profile >= 5) {
        writeValue("highHz", profile == 5 ? 60.0f : profile == 6 ? 75.0f : 90.0f);
        return;
    }

    if (profile == 2) {
        writeValue("highHz", 65);
        writeValue("compOn", 1);
        writeValue("compThreshold", -19);
        writeValue("outputDb", 1);
        writeValue("essOn", 1);
        writeValue("essRange", 2.5f);
    } else if (profile == 3) {
        writeValue("highHz", 80);
        writeValue("compOn", 1);
        writeValue("compRatio", 2.3f);
        writeValue("outputDb", 2);
        writeValue("expandOn", 1);
        writeValue("expandThreshold", -48);
        writeValue("expandRatio", 1.8f);
        writeValue("expandRange", 6);
        writeValue("essOn", 1);
        writeValue("essRange", 3);
    } else {
        writeValue("highHz", 80);
        writeValue("noiseOn", 1);
        writeValue("noise", 32);
    }
}

}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new shifis::Plugin; }
