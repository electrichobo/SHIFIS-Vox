#include "Plugin.h"
#include <array>
#include <cmath>
#include <optional>

namespace shifis {
namespace {

const juce::Colour ink{0xfff3ebd9}, muted{0xffc8c0ad}, panel{0xff252c29}, recess{0xff131916},
                   edge{0xff919b8b}, amber{0xffefb36d}, face{0xff1d2420}, shadow{0xff0b100e},
                   backdrop{0xff192431};

struct StageText { const char* name; const char* help; };
constexpr std::array<StageText, static_cast<size_t>(Stage::count)> stages{{
    {"Input", "Run a five-second gain check while speaking loudly. Apply its trim suggestion if valid."},
    {"Declick", "Softens isolated ticks. Use a light touch to preserve speech consonants."},
    {"Deplosive", "Softens short bursts of low-frequency air from P and B sounds."},
    {"High-pass", "Rolls off low rumble. Lower the cutoff if the voice loses body."},
    {"Dehum", "Notches mains hum and its harmonics. Choose 50 or 60 Hz for your power supply."},
    {"Denoise", "Reduces steady background noise in two frequency bands."},
    {"De-reverb", "Reduces late room tails in gaps. Reflections that overlap speech can still be heard."},
    {"Expander", "Turns down sound below the threshold. Range sets the maximum reduction."},
    {"Corrective EQ", "Use a narrow cut to reduce a resonance before the compressor."},
    {"De-esser", "Turns down the upper band when S and SH sounds get sharp."},
    {"Compressor", "Brings down loud phrases. Leave room for the voice to rise and fall."},
    {"Tonal EQ", "Select a point or band. Drag for frequency and gain, or use the named controls."},
    {"Output trim", "Sets the level feeding the limiter. Watch the output meter as you adjust."},
    {"Limiter", "Catches peaks at the sample ceiling. Leave headroom for inter-sample peaks."},
    {"Loudness", "Reads momentary and short-term loudness. Speak to fill the meter windows."}
}};
constexpr std::array<const char*, static_cast<size_t>(Stage::count)> stageEnableIds{{
    "inputOn", "clickOn", "plosiveOn", "highOn", "humOn", "noiseOn", "roomOn",
    "expandOn", "correctOn", "essOn", "compOn", "toneOn", "outputOn", "limitOn", "meterOn"
}};

using SliderLink = juce::AudioProcessorValueTreeState::SliderAttachment;
using ButtonLink = juce::AudioProcessorValueTreeState::ButtonAttachment;
using ChoiceLink = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

void buttonStyle(juce::Button& button)
{
    button.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    button.setWantsKeyboardFocus(true);
}

class ConsoleLook final : public juce::LookAndFeel_V4 {
public:
    ConsoleLook()
    {
        setColour(juce::Label::textColourId, ink);
        setColour(juce::TextButton::buttonColourId, panel);
        setColour(juce::TextButton::buttonOnColourId, amber);
        setColour(juce::TextButton::textColourOffId, ink);
        setColour(juce::TextButton::textColourOnId, recess);
        setColour(juce::ComboBox::backgroundColourId, panel);
        setColour(juce::ComboBox::outlineColourId, edge);
        setColour(juce::ComboBox::textColourId, ink);
        setColour(juce::ComboBox::arrowColourId, ink);
        setColour(juce::ComboBox::focusedOutlineColourId, amber);
        setColour(juce::PopupMenu::backgroundColourId, recess);
        setColour(juce::PopupMenu::textColourId, ink);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, amber);
        setColour(juce::PopupMenu::highlightedTextColourId, recess);
        setColour(juce::Slider::textBoxTextColourId, ink);
        setColour(juce::Slider::textBoxBackgroundColourId, recess);
        setColour(juce::Slider::textBoxOutlineColourId, edge);
        setColour(juce::Slider::rotarySliderFillColourId, amber);
        setColour(juce::Slider::rotarySliderOutlineColourId, edge);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour& base,
                              bool over, bool down) override
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(shadow);
        g.fillRoundedRectangle(bounds.translated(0.0f, 1.0f), 3.0f);
        const auto top = down ? base.darker(0.18f) : over ? base.brighter(0.18f) : base.brighter(0.08f);
        const auto bottom = down ? base.brighter(0.08f) : base.darker(0.18f);
        g.setGradientFill(juce::ColourGradient(top, bounds.getX(), bounds.getY(),
                                               bottom, bounds.getX(), bounds.getBottom(), false));
        g.fillRoundedRectangle(bounds, 3.0f);
        g.setColour(button.hasKeyboardFocus(true) ? amber : edge);
        g.drawRoundedRectangle(bounds, 3.0f, button.hasKeyboardFocus(true) ? 2.0f : 1.0f);
        g.setColour(down ? shadow : ink.withAlpha(0.20f));
        g.drawHorizontalLine(juce::roundToInt(bounds.getY()) + 2, bounds.getX() + 5.0f, bounds.getRight() - 5.0f);
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool down,
                      int buttonX, int buttonY, int buttonWidth, int buttonHeight,
                      juce::ComboBox& box) override
    {
        LookAndFeel_V4::drawComboBox(g, width, height, down, buttonX, buttonY, buttonWidth, buttonHeight, box);
        const auto frame = juce::Rectangle<float>(static_cast<float>(width), static_cast<float>(height)).reduced(1.0f);
        if (box.hasKeyboardFocus(true) || down) {
            g.setColour(amber);
            g.drawRoundedRectangle(frame, 3.0f, 2.0f);
        } else if (box.isMouseOver(true)) {
            g.setColour(muted);
            g.drawRoundedRectangle(frame, 3.0f, 1.0f);
        }
    }

    void drawComboBoxTextWhenNothingSelected(juce::Graphics& g, juce::ComboBox& box,
                                             juce::Label& label) override
    {
        g.setColour(muted);
        g.setFont(label.getFont());
        g.drawFittedText(box.getTextWhenNothingSelected(), label.getLocalBounds().reduced(3, 0),
                         label.getJustificationType(), 1);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float position,
                          float start, float end, juce::Slider& slider) override
    {
        const float radius = std::min({width * 0.32f, height * 0.40f, 34.0f});
        const juce::Point<float> centre{static_cast<float>(x) + width * 0.5f, static_cast<float>(y) + height * 0.5f};
        for (int tick = 0; tick <= 10; ++tick) {
            const float angle = start + (end - start) * tick * 0.1f;
            const bool major = tick == 0 || tick == 5 || tick == 10;
            g.setColour(major ? ink : edge);
            g.drawLine({centre.getPointOnCircumference(radius + 5.0f, angle),
                        centre.getPointOnCircumference(radius + (major ? 11.0f : 8.0f), angle)},
                       major ? 1.5f : 1.0f);
        }
        const auto mount = juce::Rectangle<float>{radius * 2 + 6.0f, radius * 2 + 6.0f}.withCentre(centre);
        g.setColour(shadow);
        g.fillEllipse(mount.translated(0.0f, 2.0f));
        g.setGradientFill(juce::ColourGradient(edge.brighter(0.18f), mount.getX(), mount.getY(),
                                               face, mount.getRight(), mount.getBottom(), false));
        g.fillEllipse(mount);
        const auto cap = mount.reduced(4.0f);
        g.setGradientFill(juce::ColourGradient(slider.isMouseOverOrDragging() ? juce::Colour{0xff58645a}
                                               : juce::Colour{0xff48554b}, cap.getX(), cap.getY(),
                                               juce::Colour{0xff263129}, cap.getRight(), cap.getBottom(), false));
        g.fillEllipse(cap);
        g.setColour(slider.hasKeyboardFocus(true) ? amber : edge);
        g.drawEllipse(cap, slider.hasKeyboardFocus(true) ? 2.0f : 1.0f);
        const float angle = start + (end - start) * position;
        g.setColour(amber);
        g.drawLine({centre.getPointOnCircumference(radius * 0.38f, angle),
                    centre.getPointOnCircumference(radius * 0.79f, angle)}, 3.0f);
        g.setColour(shadow);
        g.fillEllipse(juce::Rectangle<float>{5.0f, 5.0f}.withCentre(centre));
    }
};

class Equalizer final : public juce::Component {
public:
    Equalizer(Plugin& owner, juce::ComboBox& band) : plugin(owner), selected(band)
    {
        setTitle("Tonal EQ response");
        setDescription("Select a band and use the frequency and gain controls to edit with the keyboard.");
        setMouseCursor(juce::MouseCursor::CrosshairCursor);
    }

    void paint(juce::Graphics& g) override
    {
        auto area = plot();
        g.fillAll(recess);
        g.setColour(edge);
        g.drawRect(getLocalBounds().toFloat(), 1.0f);
        g.setFont(11.0f);
        for (const int hz : {50, 100, 250, 500, 1000, 2500, 5000, 10000}) {
            const auto x = toX(static_cast<float>(hz));
            g.setColour(panel.brighter(0.14f));
            g.drawVerticalLine(juce::roundToInt(x), area.getY(), area.getBottom());
            g.setColour(muted);
            g.drawText(hz < 1000 ? juce::String(hz) : juce::String(hz / 1000.0f) + "k",
                       juce::roundToInt(x) - 15, juce::roundToInt(area.getBottom()) + 4, 30, 15,
                       juce::Justification::centred);
        }
        for (auto db : {-15, -10, -5, 0, 5, 10, 15}) {
            const auto y = toY(static_cast<float>(db));
            g.setColour(db == 0 ? edge : panel.brighter(0.14f));
            g.drawHorizontalLine(juce::roundToInt(y), area.getX(), area.getRight());
            if (db % 10 == 0) {
                g.setColour(muted);
                g.drawText(juce::String(db), 3, juce::roundToInt(y) - 7, 23, 14, juce::Justification::centredRight);
            }
        }

        const bool eqOn = plugin.value("toneOn") > 0.5f && plugin.value("bypass") < 0.5f;
        g.setColour(eqOn ? amber : muted);
        g.strokePath(response, juce::PathStrokeType(1.8f));

        for (int band = 0; band < 10; ++band) {
            const auto bounds = juce::Rectangle<float>{20.0f, 20.0f}.withCentre(point(band));
            const bool current = band == selected.getSelectedItemIndex();
            g.setColour(current ? amber : recess);
            g.fillEllipse(bounds);
            g.setColour(eqOn && plugin.value(bandId(band, "On")) > 0.5f ? amber : edge);
            g.drawEllipse(bounds, 1.5f);
            g.setColour(current ? recess : ink);
            g.drawText(juce::String(band + 1), bounds.toNearestInt(), juce::Justification::centred);
        }
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        float distance = 16.0f;
        dragged = -1;
        for (int band = 0; band < 10; ++band) {
            const auto d = point(band).getDistanceFrom(event.position);
            if (d <= distance) { distance = d; dragged = band; }
        }
        if (dragged < 0) return;
        selected.setSelectedItemIndex(dragged);
        for (auto field : {"Hz", "Db"})
            plugin.parameters.getParameter(bandId(dragged, field))->beginChangeGesture();
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        if (dragged < 0) return;
        const auto set = [&](const char* field, float number) {
            auto* parameter = plugin.parameters.getParameter(bandId(dragged, field));
            parameter->setValueNotifyingHost(parameter->convertTo0to1(number));
        };
        set("Hz", std::round(fromX(event.position.x)));
        set("Db", 0.1f * std::round(10.0f * (15.0f - 30.0f * juce::jlimit(0.0f, 1.0f,
            (event.position.y - plot().getY()) / plot().getHeight()))));
        repaint();
    }

    void mouseUp(const juce::MouseEvent&) override { endDrag(); }
    ~Equalizer() override { endDrag(); }
    void resized() override { refresh(); }

    void refresh()
    {
        if (getWidth() <= 66 || getHeight() <= 44) return;
        VoiceChain::Settings settings;
        const double rate = plugin.displayRate.load(std::memory_order_relaxed);
        settings.tonalEnabled = plugin.value("toneOn") > 0.5f && plugin.value("bypass") < 0.5f;
        if (settings.tonalEnabled) {
            for (int band = 0; band < 10; ++band) {
                auto& filter = settings.tonalBands[static_cast<size_t>(band)];
                filter.enabled = plugin.value(bandId(band, "On")) > 0.5f;
                if (!filter.enabled) continue;
                filter.hz = plugin.value(bandId(band, "Hz"));
                filter.db = plugin.value(bandId(band, "Db"));
                filter.q = plugin.value(bandId(band, "Q"));
                filter.type = static_cast<VoiceChain::BandType>(static_cast<int>(plugin.value(bandId(band, "Shape"))));
            }
        }
        response.clear();
        const auto area = plot();
        for (int step = 0; step <= 240; ++step) {
            const auto x = area.getX() + area.getWidth() * (step / 240.0f);
            const auto y = toY(VoiceChain::tonalResponseDb(settings, rate, fromX(x)));
            if (step == 0) response.startNewSubPath(x, y);
            else response.lineTo(x, y);
        }
        repaint();
    }

private:
    Plugin& plugin;
    juce::ComboBox& selected;
    int dragged = -1;
    juce::Path response;
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced(33, 12).withTrimmedBottom(20); }
    float toX(float hz) const { return plot().getX() + plot().getWidth() * std::log(hz / 25.0f) / std::log(800.0f); }
    float fromX(float x) const { return 25.0f * std::pow(800.0f, juce::jlimit(0.0f, 1.0f, (x - plot().getX()) / plot().getWidth())); }
    float toY(float db) const { return plot().getY() + plot().getHeight() * (15.0f - juce::jlimit(-15.0f, 15.0f, db)) / 30.0f; }
    juce::Point<float> point(int band) const { return {toX(plugin.value(bandId(band, "Hz"))), toY(plugin.value(bandId(band, "Db")))}; }
    void endDrag()
    {
        if (dragged < 0) return;
        for (auto field : {"Hz", "Db"})
            plugin.parameters.getParameter(bandId(dragged, field))->endChangeGesture();
        dragged = -1;
    }
};

class Console final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit Console(Plugin& owner)
        : AudioProcessorEditor(owner), plugin(owner), equalizer(owner, bands)
    {
        setLookAndFeel(&appearance);
        setTitle("SHIFIS-Vox voice processor");
        setResizable(true, true);
        setResizeLimits(900, 700, 1400, 1000);

        addChildComponent(stage);
        stage.setTitle("Selected signal chain stage");
        for (size_t index = 0; index < stages.size(); ++index)
            stage.addItem(stages[index].name, static_cast<int>(index) + 1);
        stage.setSelectedId(1, juce::dontSendNotification);
        stage.onChange = [this] { refreshControls(); };
        for (size_t index = 0; index < stageButtons.size(); ++index) {
            auto& button = stageButtons[index];
            setupButton(button, stages[index].name, [this, index] {
                stage.setSelectedId(static_cast<int>(index) + 1, juce::sendNotificationSync);
            });
            button.setClickingTogglesState(false);
            button.setDescription(stages[index].help);
        }

        addAndMakeVisible(factory);
        factory.setTitle("Factory profile");
        factory.setTextWhenNothingSelected("Factory profiles");
        factory.addItem("Clean starting point", 1);
        factory.addItem("Close-mic studio", 2);
        factory.addItem("Live broadcast", 3);
        factory.addItem("Room noise cleanup", 4);
        factory.addItem("Low register start", 5);
        factory.addItem("Middle register start", 6);
        factory.addItem("High register start", 7);
        factory.onChange = [this] {
            if (factory.getSelectedId() > 0) {
                const auto name = factory.getText();
                plugin.applyFactory(factory.getSelectedId());
                status.setText(name + " loaded. Input trim kept.", juce::dontSendNotification);
                factory.setSelectedId(0, juce::dontSendNotification);
            }
        };

        setupButton(bypass, "Bypass all", {});
        bypass.setClickingTogglesState(true);
        bypassLink = std::make_unique<ButtonLink>(plugin.parameters, "bypass", bypass);
        bypass.onStateChange = [this] { refreshStageButtons(); repaint(20, 142, 226, 25); };
        setupButton(saveChain, "Save chain", [this] { choosePreset(true, -1); });
        setupButton(loadChain, "Load chain", [this] { choosePreset(false, -1); });
        setupButton(saveStage, "Save stage", [this] { choosePreset(true, stage.getSelectedItemIndex()); });
        setupButton(loadStage, "Load stage", [this] { choosePreset(false, stage.getSelectedItemIndex()); });
        setupButton(resetReading, "Reset loudness", [this] {
            plugin.resetMeter.store(true, std::memory_order_relaxed);
            status.setText("Loudness reset requested.", juce::dontSendNotification);
        });
        setupButton(checkGain, "Check gain", [this] {
            plugin.startGainCheck();
            applyGain.setEnabled(false);
            gainReading.setText("Waiting for audio...", juce::dontSendNotification);
        });
        setupButton(applyGain, "Apply trim", [this] {
            const auto suggestion = plugin.suggestedInputDb();
            if (!std::isfinite(suggestion)) return;
            plugin.writeValue("inputOn", 1.0f);
            plugin.writeValue("inputDb", std::round(suggestion * 10.0f) / 10.0f);
            status.setText("Input trim set from five seconds of peak audio.", juce::dontSendNotification);
        });
        applyGain.setEnabled(false);
        addAndMakeVisible(gainReading);
        gainReading.setColour(juce::Label::textColourId, muted);
        gainReading.setText("Run gain check with your loudest speech.", juce::dontSendNotification);
        setupButton(stageSwitch, "Active", {});
        stageSwitch.setClickingTogglesState(true);
        stageSwitch.onStateChange = [this] {
            const auto on = stageSwitch.getToggleState();
            if (stageSwitch.getButtonText() != (on ? "Active" : "Bypassed"))
                stageSwitch.setButtonText(on ? "Active" : "Bypassed");
            refreshStageButtons();
        };

        addChildComponent(equalizer);
        addChildComponent(bands);
        bands.setTitle("Tonal EQ band");
        for (int band = 1; band <= 10; ++band)
            bands.addItem("Band " + juce::String(band), band);
        bands.setSelectedId(1, juce::dontSendNotification);
        bands.onChange = [this] { refreshControls(); };

        addChildComponent(shape);
        shape.setTitle("Band filter shape");
        shape.addItem("Bell", 1);
        shape.addItem("Low shelf", 2);
        shape.addItem("High shelf", 3);
        setupButton(bandSwitch, "Band on", {});
        bandSwitch.setClickingTogglesState(true);
        bandSwitch.onStateChange = [this] {
            bandSwitch.setButtonText(bandSwitch.getToggleState() ? "Band on" : "Band off");
        };

        for (auto* box : {&stage, &factory, &bands, &shape})
            box->setMouseCursor(juce::MouseCursor::PointingHandCursor);

        for (size_t index = 0; index < knobs.size(); ++index) {
            auto& knob = knobs[index];
            knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            knob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 94, 26);
            knob.setWantsKeyboardFocus(true);
            knob.setMouseCursor(juce::MouseCursor::DraggingHandCursor);
            addChildComponent(knob);
            addChildComponent(knobNames[index]);
            knobNames[index].setJustificationType(juce::Justification::centred);
        }

        addAndMakeVisible(help);
        help.setMinimumHorizontalScale(1.0f);
        addAndMakeVisible(status);
        status.setColour(juce::Label::textColourId, muted);
        status.setText("Select a link to inspect its settings. Bypassed links keep their settings.", juce::dontSendNotification);
        constexpr const char* meterTitles[]{"Input peak", "Output peak", "Momentary loudness",
                                           "Short-term loudness", "Integrated loudness estimate"};
        for (size_t index = 0; index < meterValues.size(); ++index) {
            auto& label = meterValues[index];
            label.setTitle(meterTitles[index]);
            label.setJustificationType(index < 2 ? juce::Justification::centredRight : juce::Justification::centred);
            label.setColour(juce::Label::textColourId, index < 2 ? muted : amber);
            label.setFont(juce::Font(juce::FontOptions(index < 2 ? 15.0f : 24.0f)));
            label.setText("Waiting for signal", juce::dontSendNotification);
            addAndMakeVisible(label);
        }
        setSize(1000, 760);
        refreshControls();

        int focus = 1;
        for (auto* control : std::array<juce::Component*, 4>{&factory, &saveChain, &loadChain, &bypass})
            control->setExplicitFocusOrder(focus++);
        for (auto& button : stageButtons) button.setExplicitFocusOrder(focus++);
        for (auto* control : std::array<juce::Component*, 6>{&stageSwitch, &saveStage, &loadStage,
                                                              &bands, &bandSwitch, &shape})
            control->setExplicitFocusOrder(focus++);
        for (size_t index = 0; index < knobs.size(); ++index)
            knobs[index].setExplicitFocusOrder(focus++);
        resetReading.setExplicitFocusOrder(focus++);
        checkGain.setExplicitFocusOrder(focus++);
        applyGain.setExplicitFocusOrder(focus++);
        startTimerHz(18);
    }

    ~Console() override
    {
        stopTimer();
        chooser.reset();
        setLookAndFeel(nullptr);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(backdrop);
        g.setGradientFill(juce::ColourGradient(panel.brighter(0.15f), 0.0f, 0.0f,
                                               recess, 0.0f, 58.0f, false));
        g.fillRect(0, 0, getWidth(), 58);
        g.setColour(edge.withAlpha(0.55f));
        g.drawHorizontalLine(57, 0.0f, static_cast<float>(getWidth()));
        g.setColour(ink);
        g.setFont(juce::Font(juce::FontOptions(26.0f).withStyle("Bold")));
        g.drawText("SHIFIS-Vox", 20, 0, 180, 58, juce::Justification::centredLeft);

        const int half = (getWidth() - 48) / 2;
        const auto meterOn = plugin.value("meterOn") > 0.5f;
        drawMeter(g, {20, 72, half, 56}, "Input peak", true, true);
        drawMeter(g, {28 + half, 72, half, 56}, "Output peak", false, meterOn);

        const auto selected = stage.getSelectedItemIndex();
        const int chainLeft = 20, chainTop = 173, chainWidth = 226, rowHeight = 31;
        g.setColour(muted);
        g.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
        g.drawText(plugin.value("bypass") > 0.5f ? "SIGNAL PATH / BYPASSED" : "SIGNAL PATH / TOP DOWN",
                   chainLeft, 142, chainWidth, 25, juce::Justification::centredLeft);
        for (size_t index = 0; index + 1 < stages.size(); ++index) {
            const int y = chainTop + static_cast<int>(index) * rowHeight + 26;
            g.setColour(edge);
            g.drawLine(static_cast<float>(chainLeft + 17), static_cast<float>(y),
                       static_cast<float>(chainLeft + 17), static_cast<float>(y + 5), 1.5f);
        }
        g.setColour(panel);
        const auto plate = juce::Rectangle<int>{264, 184, getWidth() - 284, getHeight() - 242};
        g.fillRect(plate);
        g.setColour(shadow);
        g.drawRect(plate, 2);
        g.setColour(edge.withAlpha(0.55f));
        g.drawHorizontalLine(plate.getY() + 2, static_cast<float>(plate.getX() + 3),
                             static_cast<float>(plate.getRight() - 3));
        g.drawVerticalLine(plate.getX() + 2, static_cast<float>(plate.getY() + 3),
                           static_cast<float>(plate.getBottom() - 3));
        for (const auto point : {juce::Point<int>{plate.getX() + 9, plate.getY() + 9},
                                 juce::Point<int>{plate.getRight() - 10, plate.getY() + 9},
                                 juce::Point<int>{plate.getX() + 9, plate.getBottom() - 10},
                                 juce::Point<int>{plate.getRight() - 10, plate.getBottom() - 10}}) {
            g.setColour(shadow);
            g.fillEllipse(static_cast<float>(point.x - 3), static_cast<float>(point.y - 3), 6.0f, 6.0f);
            g.setColour(edge);
            g.drawLine(static_cast<float>(point.x - 2), static_cast<float>(point.y + 1),
                       static_cast<float>(point.x + 2), static_cast<float>(point.y - 1), 1.0f);
        }
        if (selected >= 0) {
            const bool tonal = selected == static_cast<int>(Stage::tonal);
            g.setColour(ink);
            g.setFont(juce::Font(juce::FontOptions(tonal ? 22.0f : 24.0f).withStyle("Bold")));
            g.drawText(stages[static_cast<size_t>(selected)].name, 280, tonal ? 190 : 194,
                       getWidth() - 314, tonal ? 30 : 42,
                       juce::Justification::centredLeft);
        }
        if (selected == static_cast<int>(Stage::meter)) {
            const auto cell = (getWidth() - 340) / 3;
            drawLoudness(g, {280, 340, cell, 104}, "Momentary");
            drawLoudness(g, {290 + cell, 340, cell, 104}, "Short-term");
            drawLoudness(g, {300 + cell * 2, 340, cell, 104}, "Integrated estimate");
        }
        if (selected == static_cast<int>(Stage::input)) {
            g.setColour(muted);
            g.setFont(15.0f);
            const auto raw = juce::Decibels::gainToDecibels(plugin.rawPeak.load(), -90.0f);
            const auto reading = raw <= -89.0f ? juce::String("No signal")
                : juce::String(raw, 1) + " dBFS" + (raw >= 0 ? "  CLIP" : "");
            g.drawText("Before trim  " + reading, 280, 496,
                       getWidth() - 314, 24, juce::Justification::centredLeft);
        }

        const auto reduction = [this, selected]() -> std::optional<float> {
            if (selected == static_cast<int>(Stage::expander)) return plugin.expansion.load();
            if (selected == static_cast<int>(Stage::deesser)) return plugin.deessing.load();
            if (selected == static_cast<int>(Stage::compressor)) return plugin.compression.load();
            if (selected == static_cast<int>(Stage::limiter)) return plugin.limiting.load();
            return {};
        }();
        if (reduction) {
            g.setColour(muted);
            g.setFont(15.0f);
            g.drawText("Gain reduction  " + juce::String(*reduction, 1) + " dB", 280, getHeight() - 117,
                       getWidth() - 314, 28, juce::Justification::centredLeft);
        }
    }

    void resized() override
    {
        const auto width = getWidth();
        const int half = (width - 48) / 2;
        meterValues[0].setBounds(20 + half - 160, 72, 160, 25);
        meterValues[1].setBounds(28 + half * 2 - 160, 72, 160, 25);
        const int loudnessCell = (width - 340) / 3;
        for (int index = 0; index < 3; ++index)
            meterValues[static_cast<size_t>(index + 2)].setBounds(280 + index * (loudnessCell + 10), 375, loudnessCell, 69);
        auto top = juce::Rectangle<int>{210, 10, width - 230, 38};
        bypass.setBounds(top.removeFromRight(92));
        top.removeFromRight(7);
        loadChain.setBounds(top.removeFromRight(94));
        top.removeFromRight(7);
        saveChain.setBounds(top.removeFromRight(94));
        top.removeFromRight(7);
        factory.setBounds(top);

        for (size_t index = 0; index < stageButtons.size(); ++index)
            stageButtons[index].setBounds(20, 173 + static_cast<int>(index) * 31, 226, 27);
        stageSwitch.setBounds(280, 139, 105, 37);
        loadStage.setBounds(width - 130, 139, 110, 37);
        saveStage.setBounds(width - 249, 139, 110, 37);
        status.setBounds(20, getHeight() - 46, width - 40, 30);
        resetReading.setBounds(280, 460, 140, 38);
        checkGain.setBounds(280, 548, 135, 38);
        applyGain.setBounds(425, 548, 135, 38);
        gainReading.setBounds(575, 548, width - 610, 38);
        const bool tonal = stage.getSelectedItemIndex() == static_cast<int>(Stage::tonal);
        help.setBounds(280, tonal ? 220 : 239, width - 314, tonal ? 24 : 50);

        int y = 318;
        auto controlsWidth = width - 314;
        auto controlsX = 280;
        if (tonal) {
            const auto graphHeight = (getHeight() - 700) / 2 + 150;
            equalizer.setBounds(280, 247, width - 314, graphHeight);
            y = 255 + graphHeight;
            bands.setBounds(280, y + 4, 122, 33);
            bandSwitch.setBounds(280, y + 43, 122, 33);
            shape.setBounds(280, y + 82, 122, 33);
            controlsX = 419;
            controlsWidth = width - 453;
        }

        int count = 0;
        for (const auto& knob : knobs) if (knob.isVisible()) ++count;
        if (count == 0) return;
        const auto cell = controlsWidth / count;
        for (int index = 0; index < count; ++index) {
            knobNames[static_cast<size_t>(index)].setBounds(controlsX + cell * index, y, cell, 25);
            knobs[static_cast<size_t>(index)].setBounds(controlsX + cell * index + 6, y + 24, cell - 12, 102);
        }
    }

private:
    Plugin& plugin;
    ConsoleLook appearance;
    juce::ComboBox stage, factory, bands, shape;
    std::array<juce::TextButton, static_cast<size_t>(Stage::count)> stageButtons;
    juce::TextButton bypass, saveChain, loadChain, saveStage, loadStage, stageSwitch, bandSwitch, resetReading, checkGain, applyGain;
    juce::Label help, status, gainReading;
    std::array<juce::Label, 5> meterValues;
    Equalizer equalizer;
    std::array<juce::Slider, 5> knobs;
    std::array<juce::Label, 5> knobNames;
    std::array<std::unique_ptr<SliderLink>, 5> knobLinks;
    std::unique_ptr<ButtonLink> bypassLink, switchLink, bandLink;
    std::unique_ptr<ChoiceLink> shapeLink;
    std::unique_ptr<juce::FileChooser> chooser;
    float inDisplay = 0.0f, outDisplay = 0.0f;
    std::array<float, 52> eqSnapshot{};
    double eqRate = 0.0;

    void setupButton(juce::TextButton& button, const juce::String& text, std::function<void()> action)
    {
        button.setButtonText(text);
        button.setTitle(text);
        button.onClick = std::move(action);
        buttonStyle(button);
        addAndMakeVisible(button);
    }

    void refreshControls()
    {
        auto indexValue = stage.getSelectedItemIndex();
        if (indexValue < 0) return;
        auto selected = static_cast<Stage>(indexValue);
        const bool tonal = selected == Stage::tonal;
        auto band = bands.getSelectedItemIndex();
        for (size_t index = 0; index < knobs.size(); ++index) {
            knobLinks[index].reset();
            knobs[index].setVisible(false);
            knobNames[index].setVisible(false);
        }
        switchLink.reset();
        bandLink.reset();
        shapeLink.reset();
        stageSwitch.setTitle(juce::String(stages[static_cast<size_t>(indexValue)].name) + " enabled");
        bandSwitch.setTitle("Selected band enabled");
        help.setText(stages[static_cast<size_t>(indexValue)].help, juce::dontSendNotification);
        refreshStageButtons();
        bands.setVisible(tonal);
        equalizer.setVisible(tonal);
        shape.setVisible(tonal);
        bandSwitch.setVisible(tonal);
        resetReading.setVisible(selected == Stage::meter);
        checkGain.setVisible(selected == Stage::input);
        applyGain.setVisible(selected == Stage::input);
        gainReading.setVisible(selected == Stage::input);
        for (size_t index = 2; index < meterValues.size(); ++index)
            meterValues[index].setVisible(selected == Stage::meter);
        size_t dial = 0;
        for (const auto& control : controls()) {
            if (control.stage != selected || (control.band >= 0 && control.band != band)) continue;
            if (control.kind == Control::toggle) {
                if (control.band < 0)
                    switchLink = std::make_unique<ButtonLink>(plugin.parameters, control.id, stageSwitch);
                else
                    bandLink = std::make_unique<ButtonLink>(plugin.parameters, control.id, bandSwitch);
            } else if (control.kind == Control::shape) {
                shapeLink = std::make_unique<ChoiceLink>(plugin.parameters, control.id, shape);
            } else {
                knobs[dial].setTitle(control.name);
                knobs[dial].setTextValueSuffix(control.unit.isEmpty() ? "" : " " + control.unit);
                knobNames[dial].setText(tonal ? control.name.fromFirstOccurrenceOf(
                    " " + juce::String(band + 1) + " ", false, false) : control.name, juce::dontSendNotification);
                knobs[dial].setDoubleClickReturnValue(true, control.initial);
                knobLinks[dial] = std::make_unique<SliderLink>(plugin.parameters, control.id, knobs[dial]);
                knobs[dial].setVisible(true);
                knobNames[dial].setVisible(true);
                ++dial;
            }
        }
        stageSwitch.onStateChange();
        bandSwitch.onStateChange();
        resized();
        if (tonal) equalizer.refresh();
        repaint();
    }

    void refreshStageButtons()
    {
        const bool wholeChainBypassed = plugin.value("bypass") > 0.5f;
        for (size_t index = 0; index < stageButtons.size(); ++index) {
            const bool on = plugin.value(stageEnableIds[index]) > 0.5f;
            auto& button = stageButtons[index];
            const auto number = juce::String(static_cast<int>(index) + 1).paddedLeft('0', 2);
            const auto state = !on ? "Bypassed" : index == static_cast<size_t>(Stage::meter) ? "Metering"
                               : wholeChainBypassed ? "Paused" : "On";
            const auto label = number + "  " + stages[index].name + "  ·  " + state;
            if (button.getButtonText() != label) {
                button.setButtonText(label);
                button.setTitle("Stage " + number + ", " + stages[index].name + ", " + state);
            }
            const bool selected = static_cast<int>(index) == stage.getSelectedItemIndex();
            if (button.getToggleState() != selected) button.setToggleState(selected, juce::dontSendNotification);
        }
    }

    void choosePreset(bool save, int scope)
    {
        if (chooser != nullptr) return;
        auto selection = juce::File{};
        if (save) {
            auto name = scope < 0 ? "SHIFIS-Vox chain" : stages[static_cast<size_t>(scope)].name;
            selection = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                .getChildFile(juce::String(name) + ".shifisvox");
        }
        chooser = std::make_unique<juce::FileChooser>(save ? "Save SHIFIS-Vox preset" : "Load SHIFIS-Vox preset",
                                                    selection, "*.shifisvox");
        const auto flags = juce::FileBrowserComponent::canSelectFiles
                         | (save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                                 : juce::FileBrowserComponent::openMode);
        chooser->launchAsync(flags, [safe = juce::Component::SafePointer<Console>(this), save, scope](const juce::FileChooser& dialog) {
            if (safe == nullptr) return;
            auto file = dialog.getResult();
            if (file != juce::File{}) {
                bool success = false;
                if (save) {
                    const auto block = safe->plugin.preset(scope);
                    success = file.replaceWithData(block.getData(), block.getSize());
                } else if (file.getSize() <= 4096) {
                    std::array<char, 4097> bytes{};
                    if (auto stream = file.createInputStream()) {
                        const int count = stream->read(bytes.data(), static_cast<int>(bytes.size()));
                        if (count > 0)
                            success = safe->plugin.restorePreset(bytes.data(), static_cast<size_t>(count), scope);
                    }
                }
                safe->status.setText(success ? (save ? "Saved " : "Loaded ") + file.getFileName()
                    : save ? "Preset could not be saved. Check the folder permissions."
                           : "Preset could not be loaded. Choose a preset for this scope.",
                    juce::dontSendNotification);
            }
            juce::MessageManager::callAsync([safe] { if (safe != nullptr) safe->chooser.reset(); });
        });
    }

    void timerCallback() override
    {
        refreshStageButtons();
        repaint(20, 142, 226, 25);
        if (stage.getSelectedItemIndex() == static_cast<int>(Stage::input)) {
            const auto check = plugin.gainCheckState.load(std::memory_order_acquire);
            const auto suggestion = plugin.suggestedInputDb();
            applyGain.setEnabled(std::isfinite(suggestion));
            const auto message = check == 1 ? juce::String("Waiting for audio...")
                : check == 2 ? juce::String("Measuring for five seconds...")
                : check == 3 && std::isfinite(suggestion) ? juce::String("Suggested trim ") + juce::String(suggestion, 1) + " dB"
                : check == 3 && plugin.gainCheckPeak.load() >= 1.0f ? juce::String("Input clips. Lower interface gain.")
                : check == 3 ? juce::String("Signal too low. Raise interface gain.")
                : juce::String("Run gain check with loudest speech.");
            gainReading.setText(message, juce::dontSendNotification);
        }
        inDisplay = std::max(inDisplay * 0.88f, plugin.inputPeak.load());
        outDisplay = std::max(outDisplay * 0.88f, plugin.outputPeak.load());
        const bool meterOn = plugin.value("meterOn") > 0.5f;
        const auto peakText = [](float peak, bool enabled) -> juce::String {
            if (!enabled) return "Off";
            if (peak <= 0.001f) return "No signal";
            const auto db = juce::Decibels::gainToDecibels(peak);
            return juce::String(db, 1) + " dBFS" + (db >= 0.0f ? "  CLIP" : "");
        };
        meterValues[0].setText(peakText(inDisplay, true), juce::dontSendNotification);
        meterValues[1].setText(peakText(outDisplay, meterOn), juce::dontSendNotification);
        repaint(20, 72, getWidth() - 40, 60);
        const auto selected = static_cast<Stage>(stage.getSelectedItemIndex());
        if (selected == Stage::meter) {
            const std::array readings{plugin.momentary.load(), plugin.shortTerm.load(), plugin.integrated.load()};
            for (size_t index = 0; index < readings.size(); ++index) {
                const auto reading = readings[index];
                meterValues[index + 2].setText(!meterOn ? "Off" : std::isfinite(reading) && reading > -100.0f
                    ? juce::String(reading, 1) + " LUFS" : "Waiting for signal", juce::dontSendNotification);
            }
        } else if (selected != Stage::tonal)
            repaint(37, getHeight() - 120, getWidth() - 74, 34);
        if (!equalizer.isVisible()) return;
        size_t index = 0;
        const double rate = plugin.displayRate.load(std::memory_order_relaxed);
        bool changed = eqRate != rate;
        eqRate = rate;
        for (const auto& control : controls()) {
            if (control.stage != Stage::tonal && control.id != "bypass") continue;
            const auto value = plugin.value(control.id);
            changed |= eqSnapshot[index] != value;
            eqSnapshot[index++] = value;
        }
        if (changed) equalizer.refresh();
    }

    void drawMeter(juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& label,
                   bool input, bool enabled) const
    {
        auto header = bounds.removeFromTop(25);
        g.setFont(juce::Font(juce::FontOptions(14.0f).withStyle("Bold")));
        g.setColour(ink);
        g.drawText(label, header, juce::Justification::centredLeft);
        const float display = input ? inDisplay : outDisplay;
        const auto db = juce::Decibels::gainToDecibels(display, -60.0f);
        auto rail = bounds.removeFromTop(21).toFloat();
        g.setColour(shadow);
        g.fillRect(rail);
        const auto proportion = (juce::jlimit(-60.0f, 0.0f, db) + 60.0f) / 60.0f;
        const auto slots = rail.reduced(3.0f, 3.0f);
        constexpr int segments = 30;
        const float pitch = slots.getWidth() / segments;
        for (int index = 0; index < segments; ++index) {
            const auto block = juce::Rectangle<float>{slots.getX() + index * pitch, slots.getY(),
                                                       std::max(1.0f, pitch - 2.0f), slots.getHeight()};
            g.setColour(enabled && (index + 1) / static_cast<float>(segments) <= proportion
                            ? (index >= 27 ? ink : amber) : panel.brighter(0.12f));
            g.fillRect(block);
        }
        g.setColour(edge);
        g.drawRect(rail);
        g.setFont(10.0f);
        for (const int mark : {-36, -24, -12, -6, 0}) {
            const float at = rail.getX() + rail.getWidth() * (mark + 60.0f) / 60.0f;
            g.setColour(mark == -6 && input ? ink : muted);
            g.drawText(juce::String(mark), juce::roundToInt(at) - 13, juce::roundToInt(rail.getBottom()),
                       26, 12, juce::Justification::centred);
            if (mark == -6 && input)
                g.drawVerticalLine(juce::roundToInt(at), rail.getY(), rail.getBottom());
        }
    }

    static void drawLoudness(juce::Graphics& g, juce::Rectangle<int> box, const juce::String& label)
    {
        g.setColour(recess);
        g.fillRect(box);
        g.setColour(edge);
        g.drawRect(box);
        g.setColour(ink);
        g.setFont(16.0f);
        g.drawText(label, box.removeFromTop(35), juce::Justification::centred);
    }
};

}

juce::AudioProcessorEditor* makeConsole(Plugin& plugin) { return new Console(plugin); }

}
