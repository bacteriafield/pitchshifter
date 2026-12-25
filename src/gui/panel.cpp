/*
    MIT License

    Copyright (c) 2025 Evandro

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.

*/

#include "panel.h"

#include "core/audio/effects/reverb.h"
#include "core/audio/effects/voice.h"

#include <algorithm>
#include <cmath>

using PCore::VocalChain;

namespace {
    constexpr int kTickMs = 50;

    // Block names in the engine, one per matrix row; the last row is not a block
    const char* const kBlocks[Panel::RowCount] = { "comp", "voice", "eq", "gate", "fx", "delay", "reverb", nullptr };

    // The unit has a compressor "Type" and does not say more. Ours are ratios.
    struct { const char* name; float ratio; } const kCompTypes[] = {
        { "SOFT", 2 }, { "MEDIUM", 4 }, { "HARD", 8 }, { "LIMIT", 20 },
    };

    // The display is six characters of fourteen segments: capitals without accents
    QString forDisplay(const QString& s) {
        QString out;
        for (const QChar c : s.normalized(QString::NormalizationForm_D).toUpper())
            if (c.category() != QChar::Mark_NonSpacing) out += c;
        return out;
    }

    IO::StreamConfig streamConfig() {
        IO::StreamConfig cfg;
        cfg.sampleRate = 48000;
        cfg.framesPerBlock = 512;
        cfg.inputChannels = 1;
        cfg.outputChannels = 2;
        return cfg;
    }
}

Panel::Panel(QObject* parent)
    : QObject(parent), engine_(streamConfig().sampleRate, streamConfig().framesPerBlock,
                               streamConfig().inputChannels, streamConfig().outputChannels) {
    std::string err;
    if (!bank_.loadUser(&err)) status_ = tr("User presets not loaded: %1").arg(QString::fromStdString(err));

    err.clear();
    const bool ok = driver_.initialize(streamConfig(), &PCore::AudioEngine::driverCallback, &engine_, &err) &&
                    driver_.start(&err);
    load(0);
    if (!ok) {
        driver_.shutdown();   // so the next listing looks for devices again
        status_ = tr("No audio: %1").arg(QString::fromStdString(err));
        say("NO AUD", 60);
    }

    connect(&timer_, &QTimer::timeout, this, &Panel::tick);
    timer_.start(kTickMs);
}

Panel::~Panel() { driver_.stop(); }

// With no audio callback nobody empties the chain's queue of changes
void Panel::pump() {
    if (!driver_.running()) engine_.chain().process(nullptr, nullptr, 0);
}

void Panel::set(const std::string& path, float v) {
    engine_.chain().set(path, v);
    pump();
}

int Panel::typeOf(const char* block) const {
    const std::string b(block);
    return get(b + ".on") >= 0.5f ? static_cast<int>(std::lround(get(b + ".type"))) : -1;
}

// ---- the display -----------------------------------------------------------

void Panel::say(const QString& text, int ticks) {
    message_ = text;
    messageTicks_ = ticks;
    scroll_ = 0;
    emit changed();
}

QString Panel::display() const {
    const bool message = messageTicks_ > 0;
    QString s = forDisplay(message ? message_ : bypassed_ ? QStringLiteral("BYPASS") : presetName());
    if (s.size() <= 6) return s.leftJustified(6);

    // Hold the beginning for a moment, then walk
    const QString loop = s + "   ";
    const int at = std::max(0, scroll_ - 4) % static_cast<int>(loop.size());
    return (loop + loop).mid(at, 6);
}

QString Panel::number() const { return QStringLiteral("%1").arg((preset_ + 1) % 100, 2, 10, QChar('0')); }

QVariantList Panel::leds() const {
    QVariantList list;
    for (int r = 0; r < RowCount; ++r)
        list << (kBlocks[r] ? get(std::string(kBlocks[r]) + ".on") >= 0.5f : row_ == r);
    return list;
}

// ---- the knobs -------------------------------------------------------------

std::vector<Panel::Knob> Panel::rowKnobs(int row) const {
    // Where the unit prints nothing but we have a parameter, the knob still works.
    switch (row) {
    case Compressor:
        return { { "Comp On/Off", "comp", 0, 1, "", 1, false, Knob::OnOff },
                 { "Type", "comp.ratio", 0, 3, "", 1, false, Knob::CompType },
                 { "Gain", "comp.makeup", 0, 24, "%+.0fdB" },
                 { "Threshold", "comp.threshold", -40, 0, "%.0fdB" } };
    case Voice:
        return { { "Voice Type/Off", "voice", 0, PCore::Voice::TypeCount, "", 1, false, Knob::TypeOrOff },
                 { "Drive", "voice.drive", 0, 40, "%.0fdB" },
                 { "Tone", "voice.tone", 1000, 16000, "%.0fHZ", 0, true },
                 { "Level", "voice.mix", 0, 1, "%.0f%%" } };
    case Equalizer:
        return { { "Bass", "eq.band0", -20, 20, "%+.0fdB" },
                 { "Midrange", "eq.peak_db", -20, 20, "%+.0fdB" },
                 { "Mid Frequency", "eq.peak_hz", 200, 5000, "%.0fHZ", 0, true },
                 { "Treble", "eq.band9", -20, 20, "%+.0fdB" } };
    case Gate:
        return { { "Gate On/Off", "gate", 0, 1, "", 1, false, Knob::OnOff },
                 { "Threshold", "gate.threshold", -90, 0, "%.0fdB" },
                 { "Attack", "gate.attack", 0.1, 50, "%.1fMS" },
                 { "Release", "gate.release", 5, 1000, "%.0fMS", 0, true } };
    case Delay:
        return { { "Delay Type/Off", "delay", 0, VocalChain::DelayTypeCount, "", 1, false, Knob::TypeOrOff },
                 { "Delay Time", "delay.time_ms", 0, 1000, "%.0fMS" },
                 { "Feedback", "delay.feedback", 0, 1, "%.0f%%" },
                 { "Delay Level", "delay.mix", 0, 1, "%.0f%%" } };
    case Reverb:
        return { { "Reverb Type/Off", "reverb", 0, PCore::Reverb::TypeCount, "", 1, false, Knob::TypeOrOff },
                 { "Decay", "reverb.decay", 0, 0.99, "%.0f%%" },
                 { "Damping", "reverb.damping", 0, 1, "%.0f%%" },
                 { "Reverb Level", "reverb.mix", 0, 1, "%.0f%%" } };
    case Expression: {
        const std::string n = std::to_string(slot_);
        return { { "Expression Pedal", "", 1, VocalChain::kPedalSlots, "EXP %.0f", 1, false, Knob::Slot },
                 { "Parameter Assign", "expr.p" + n, 0, double(VocalChain::pedalTargets().size() - 1), "", 1, false, Knob::Target },
                 { "Minimum Value", "expr.min" + n, 0, 1, "%.0f%%" },
                 { "Maximum Value", "expr.max" + n, 0, 1, "%.0f%%" } };
    }
    default: break;
    }

    // EFFECTS: "Parameter 1", "Parameter 2" and "Mod Level" depend on the type
    const Knob type { "Effects Type/Off", "fx", 0, VocalChain::FxTypeCount, "", 1, false, Knob::TypeOrOff };
    const Knob none {};
    const Knob mix { "Mod Level", "fx.mix", 0, 1, "%.0f%%" };
    switch (static_cast<int>(std::lround(get("fx.type")))) {
    case VocalChain::FxChorus:
        return { type, { "Rate", "fx.lfo_rate_hz", 0.05, 5, "%.1fHZ" }, { "Depth", "fx.depth_ms", 1, 25, "%.0fMS" }, mix };
    case VocalChain::FxFlanger:
        return { type, { "Rate", "fx.rate", 0, 10, "%.1fHZ" }, { "Depth", "fx.depth", 0, 1, "%.0f%%" }, mix };
    case VocalChain::FxPhaser:
        return { type, { "Rate", "fx.rate", 0.5, 10, "%.1fHZ" }, { "Depth", "fx.octaves", 0, 2, "%.1fOC" }, mix };
    case VocalChain::FxVibrato:
        return { type, { "Rate", "fx.lfo_rate_hz", 0.05, 5, "%.1fHZ" }, { "Depth", "fx.depth_ms", 1, 25, "%.0fMS" }, mix };
    case VocalChain::FxTremolo: case VocalChain::FxStrobe:
        return { type, { "Rate", "fx.rate", 0.5, 15, "%.1fHZ" }, { "Depth", "fx.depth", 0, 1, "%.0f%%" }, none };
    case VocalChain::FxDoubler:
        return { type, { "Delay", "fx.base_delay_ms", 1, 50, "%.0fMS", 1 }, { "Depth", "fx.depth_ms", 1, 25, "%.0fMS" }, mix };
    case VocalChain::FxEnvelope:
        return { type, { "Sensitivity", "fx.sensitivity", 0.5, 40, "%.1f" }, { "Q", "fx.q", 0.5, 8, "Q %.1f" }, mix };
    case VocalChain::FxPixelator:
        return { type, { "Bits", "fx.bits", 1, 16, "%.0fBIT", 1 }, { "Rate", "fx.downsample", 1, 64, "1/%.0f", 1 }, mix };
    case VocalChain::FxDetune:
        return { type, { "Shift", "fx.semitones", -1, 1, "%+.2f" }, none, mix };
    case VocalChain::FxPitch:
        return { type, { "Shift", "fx.semitones", -24, 24, "%+.0fST", 1 }, none, mix };
    default:   // Whammy: the pedal does the work
        return { type, none, none, mix };
    }
}

Panel::Knob Panel::knob(int index) const {
    if (index == 4) return { "Input Gain", "in.level", -24, 24, "%+.0fdB" };
    if (row_ >= 0) return rowKnobs(row_)[index];
    if (index == 3) return { "Master Level", "out.level", -24, 12, "%+.0fdB" };

    const auto eq = rowKnobs(Equalizer);
    return index == 0 ? eq[0] : index == 1 ? eq[1] : eq[3];
}

double Panel::value(const Knob& k) const {
    switch (k.kind) {
    case Knob::OnOff:     return get(k.path + ".on") >= 0.5f;
    case Knob::TypeOrOff: return typeOf(k.path.c_str()) + 1;
    case Knob::Slot:      return slot_;
    case Knob::CompType: {
        const float ratio = get(k.path, 4);
        int best = 0;
        for (int i = 1; i < 4; ++i)
            if (std::fabs(kCompTypes[i].ratio - ratio) < std::fabs(kCompTypes[best].ratio - ratio)) best = i;
        return best;
    }
    default: return get(k.path);
    }
}

void Panel::setValue(const Knob& k, double v) {
    leaveBypass();
    switch (k.kind) {
    case Knob::OnOff:
        set(k.path + ".on", v >= 0.5 ? 1.0f : 0.0f);
        break;
    case Knob::TypeOrOff:
        if (v < 0.5) { set(k.path + ".on", 0); break; }
        set(k.path + ".type", static_cast<float>(v - 1));
        set(k.path + ".on", 1);
        break;
    case Knob::Slot:
        slot_ = static_cast<int>(std::lround(v));
        break;
    case Knob::CompType:
        set(k.path, kCompTypes[std::clamp(static_cast<int>(std::lround(v)), 0, 3)].ratio);
        break;
    default:
        set(k.path, static_cast<float>(v));
        // The unit's equalizer has no switch: touching it is what turns it on
        if (k.path.compare(0, 3, "eq.") == 0 && get("eq.on") < 0.5f) set("eq.on", 1);
    }
}

QString Panel::text(const Knob& k) const {
    const double v = value(k);
    const int i = static_cast<int>(std::lround(v));
    switch (k.kind) {
    case Knob::OnOff:    return i ? "ON" : "OFF";
    case Knob::CompType: return kCompTypes[i].name;
    case Knob::Target:
        return VocalChain::pedalTargets()[std::clamp<int>(i, 0, static_cast<int>(k.hi))].name;
    case Knob::TypeOrOff:
        if (i == 0) return "OFF";
        return k.path == "voice" ? PCore::Voice::typeName(i - 1) : k.path == "fx" ? VocalChain::fxName(i - 1)
             : k.path == "delay" ? VocalChain::delayName(i - 1) : PCore::Reverb::typeName(i - 1);
    default: {
        const bool percent = std::string(k.format).find("%%") != std::string::npos;
        return QString::asprintf(k.format, percent ? v * 100 : v);
    }
    }
}

QVariantList Panel::knobs() const {
    QVariantList list;
    for (int i = 0; i < 5; ++i) {
        const Knob k = knob(i);
        double position = 0.5;
        if (k.name) {
            const double v = value(k);
            position = k.log ? std::log(std::max(v, k.lo) / k.lo) / std::log(k.hi / k.lo) : (v - k.lo) / (k.hi - k.lo);
        }
        list << QVariantMap { { "name", k.name ? k.name : "" }, { "text", k.name ? text(k) : QString() },
                              { "position", std::clamp(position, 0.0, 1.0) }, { "used", k.name != nullptr } };
    }
    return list;
}

void Panel::turnKnob(int index, double position) {
    if (index < 0 || index > 4) return;
    const Knob k = knob(index);
    if (!k.name) return;
    position = std::clamp(position, 0.0, 1.0);
    double v = k.log ? k.lo * std::pow(k.hi / k.lo, position) : k.lo + position * (k.hi - k.lo);
    if (k.step > 0) v = std::round(v / k.step) * k.step;
    if (k.step == 0 || v != value(k)) setValue(k, v);
    say(text(k));
}

void Panel::nudgeKnob(int index, int steps) {
    if (index < 0 || index > 4) return;
    const Knob k = knob(index);
    if (!k.name) return;
    const double by = k.step > 0 ? k.step / (k.hi - k.lo) : 0.02;
    turnKnob(index, knobs()[index].toMap()["position"].toDouble() + steps * by);
}

// ---- the matrix ------------------------------------------------------------

void Panel::select() { selectRow(row_ + 1 < RowCount ? row_ + 1 : -1); }

void Panel::selectRow(int row) {
    static const char* const names[RowCount] = { "COMP", "VOICE", "EQ", "GATE", "EFFECT", "DELAY", "REVERB", "EXPRES" };
    row_ = row >= 0 && row < RowCount && row != row_ ? row : -1;
    if (row_ >= 0) say(names[row_]);
    else { messageTicks_ = 0; emit changed(); }
}

void Panel::toggleRow(int row) {
    if (row < 0 || row >= RowCount) return;
    if (!kBlocks[row]) { selectRow(row); return; }
    leaveBypass();
    const std::string path = std::string(kBlocks[row]) + ".on";
    const bool on = get(path) < 0.5f;
    set(path, on ? 1.0f : 0.0f);
    say(on ? "ON" : "OFF");
}

void Panel::pickType(int row, int type) {
    if (row != Voice && row != Effects && row != Reverb) return;
    const Knob k = rowKnobs(row)[0];
    if (type < 0 || type >= k.hi) return;
    // The one that is playing switches off, as turning the knob to Off would
    setValue(k, type == typeOf(kBlocks[row]) ? 0 : type + 1);
    row_ = row;
    say(text(k));
}

// ---- footswitches and pedal ------------------------------------------------

int Panel::presetCount() const {
    return static_cast<int>(PCore::PresetBank::factory().size() + bank_.user().size());
}

const PCore::Preset& Panel::preset(int index) const {
    const auto& factory = PCore::PresetBank::factory();
    const auto nf = static_cast<int>(factory.size());
    return index < nf ? factory[index] : bank_.user()[index - nf];
}

QString Panel::presetName() const { return QString::fromStdString(preset(preset_).name); }

void Panel::load(int index) {
    const int n = presetCount();
    preset_ = ((index % n) + n) % n;
    bypassed_ = false;
    bypassSaved_.clear();
    pump();
    engine_.chain().loadPreset(preset(preset_));
    pump();
    pedal_ = engine_.chain().whammyActive() ? get("fx.pedal") : 1.0;
    messageTicks_ = 0;
    scroll_ = 0;
    emit changed();
}

void Panel::changePreset(int by) { load(preset_ + by); }

void Panel::toggleBypass() {
    if (bypassed_) { leaveBypass(); emit changed(); return; }
    for (const char* block : kBlocks) {
        if (!block) continue;
        const std::string path = std::string(block) + ".on";
        bypassSaved_[path] = get(path);
        set(path, 0);
    }
    bypassed_ = true;
    messageTicks_ = 0;
    emit changed();
}

void Panel::leaveBypass() {
    if (!bypassed_) return;
    for (const auto& kv : bypassSaved_) set(kv.first, kv.second);
    bypassSaved_.clear();
    bypassed_ = false;
}

void Panel::setPedal(double position) {
    pedal_ = std::clamp(position, 0.0, 1.0);
    engine_.chain().setPedal(static_cast<float>(pedal_));
    pump();
    say(QString::asprintf(engine_.chain().whammyActive() ? "WHM%3.0f" : "EXP%3.0f", pedal_ * 100));
}

QString Panel::store(const QString& name) {
    // Store the sound, not the moment: a bypassed preset is not a silent one
    const bool wasBypassed = bypassed_;
    leaveBypass();

    const std::string n = name.simplified().toStdString();
    std::string err;
    const PCore::PresetBank before = bank_;
    if (!bank_.store(engine_.chain().snapshot(n), &err) || !bank_.saveUser(&err)) {
        bank_ = before;   // not on disk, so don't pretend to have it
        if (wasBypassed) toggleBypass();
        return n.empty() ? tr("Give the preset a name.") : QString::fromStdString(err);
    }
    const auto& user = bank_.user();
    for (size_t i = 0; i < user.size(); ++i)
        if (user[i].name == n) preset_ = static_cast<int>(PCore::PresetBank::factory().size() + i);
    say("STORED");
    return {};
}

// ---- audio interfaces and recording ----------------------------------------

QVariantMap Panel::devices() const {
    QVariantList inputs { QVariantMap { { "id", -1 }, { "name", tr("System default") } } };
    QVariantList outputs = inputs;
    int input = 0, output = 0;
    for (const IO::DeviceInfo& d : driver_.listDevices()) {
        const QVariantMap entry { { "id", d.id }, { "name", QString::fromStdString(d.name + " (" + d.apiName + ")") } };
        if (d.maxInputChannels > 0) {
            if (d.id == driver_.inputDeviceId()) input = static_cast<int>(inputs.size());
            inputs << entry;
        }
        if (d.maxOutputChannels > 0) {
            if (d.id == driver_.outputDeviceId()) output = static_cast<int>(outputs.size());
            outputs << entry;
        }
    }
    return { { "inputs", inputs }, { "outputs", outputs }, { "input", input }, { "output", output } };
}

QStringList Panel::formats() const {
    QStringList list;
    for (const PCore::AudioFormat& f : PCore::audioFormats()) list << f.name;
    return list;
}

QString Panel::applyAudio(int inputId, int outputId, int format) {
    format_ = std::clamp<int>(format, 0, static_cast<int>(PCore::audioFormats().size()) - 1);
    emit changed();
    if (driver_.running() && inputId == driver_.inputDeviceId() && outputId == driver_.outputDeviceId()) return {};

    std::string err;
    const bool ok = driver_.selectDevices(inputId, outputId, &err);
    status_ = driver_.running() ? QString() : tr("No audio: %1").arg(QString::fromStdString(err));
    say(ok ? "AUD OK" : driver_.running() ? "FAILED" : "NO AUD");
    return ok ? QString() : tr("Those devices did not open: %1").arg(QString::fromStdString(err));
}

QString Panel::recordTime() const {
    const int s = recording() ? static_cast<int>(engine_.recorder().seconds()) : 0;
    return QStringLiteral("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QChar('0'));
}

void Panel::toggleRecording() {
    PCore::Recorder& rec = engine_.recorder();
    std::string err;
    if (!rec.recording()) {
        if (!driver_.running()) err = "the audio is not running";
        else if (engine_.startRecording(PCore::audioFormats()[format_], &err)) {
            status_ = tr("Recording to %1").arg(QString::fromStdString(rec.path()));
            emit changed();
            return;
        }
        status_ = tr("The recording did not start: %1").arg(QString::fromStdString(err));
        emit changed();
        return;
    }

    const bool ok = rec.stop(&err);
    const QString path = QString::fromStdString(rec.path());
    status_ = !ok ? tr("The recording stopped: %1. What came before is in %2").arg(QString::fromStdString(err), path)
            : rec.droppedFrames() ? tr("Saved %1, but the disk fell behind and %2 frames are missing").arg(path).arg(rec.droppedFrames())
            : tr("Saved %1").arg(path);
    emit changed();
}

// ---- time ------------------------------------------------------------------

void Panel::tick() {
    ++ticks_;
    bool dirty = false;

    if (messageTicks_ > 0 && --messageTicks_ == 0) { scroll_ = 0; dirty = true; }
    if (ticks_ % 6 == 0) {   // long names walk across the display
        ++scroll_;
        dirty = dirty || (messageTicks_ > 0 ? message_ : presetName()).size() > 6;
    }

    if (engine_.takeInputPeak() * std::pow(10.0f, get("in.level") / 20) >= 0.99f) {
        dirty = dirty || clipTicks_ == 0;
        clipTicks_ = 6;
    } else if (clipTicks_ > 0 && --clipTicks_ == 0) {
        dirty = true;
    }

    if (engine_.recorder().recording()) {
        if (engine_.recorder().failed()) { toggleRecording(); return; }   // stops it and says why
        dirty = dirty || ticks_ % 10 == 0;
    }
    if (dirty) emit changed();
}
