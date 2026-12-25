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

#include "vocal_chain.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <string_view>

namespace PCore {

    static const char* const kFxNames[VocalChain::FxTypeCount] = {
        "Chorus", "Flanger", "Phaser", "Tremolo", "Vibrato", "Strobe",
        "Doubler", "Envelope", "Pixelator", "Detune", "Pitch Shifter", "Whammy",
    };

    static const char* const kDelayNames[VocalChain::DelayTypeCount] = {
        "Digital", "Analog",
    };

    // How each effect sounds when it is picked. Several share an engine, so every
    // type sets all it uses. Keys are short: they must not allocate (see apply).
    struct FxDefault { int type; const char* key; float value; };
    static const FxDefault kFxDefaults[] = {
        { VocalChain::FxChorus, "lfo_rate_hz", 0.8f }, { VocalChain::FxChorus, "depth_ms", 6.0f },
        { VocalChain::FxChorus, "base_delay_ms", 15.0f }, { VocalChain::FxChorus, "mix", 0.4f },
        // all wet, so only the pitch wobble is heard
        { VocalChain::FxVibrato, "lfo_rate_hz", 5.0f }, { VocalChain::FxVibrato, "depth_ms", 2.0f },
        { VocalChain::FxVibrato, "base_delay_ms", 2.0f }, { VocalChain::FxVibrato, "mix", 1.0f },
        // a slow, shallow second voice ~25ms behind
        { VocalChain::FxDoubler, "lfo_rate_hz", 0.15f }, { VocalChain::FxDoubler, "depth_ms", 1.0f },
        { VocalChain::FxDoubler, "base_delay_ms", 25.0f }, { VocalChain::FxDoubler, "mix", 0.5f },

        { VocalChain::FxFlanger, "rate", 0.5f }, { VocalChain::FxFlanger, "delay", 2.0f },
        { VocalChain::FxFlanger, "depth", 0.7f }, { VocalChain::FxFlanger, "feedback", 0.5f },
        { VocalChain::FxFlanger, "mix", 0.5f },

        { VocalChain::FxPhaser, "rate", 0.5f }, { VocalChain::FxPhaser, "freq", 1000.0f },
        { VocalChain::FxPhaser, "octaves", 1.0f }, { VocalChain::FxPhaser, "q", 0.7f },
        { VocalChain::FxPhaser, "feedback", 0.5f }, { VocalChain::FxPhaser, "mix", 1.0f },

        { VocalChain::FxTremolo, "rate", 5.0f }, { VocalChain::FxTremolo, "depth", 0.7f },
        { VocalChain::FxTremolo, "waveform", 0.0f },   // sine
        // square tremolo at full depth: the voice chops
        { VocalChain::FxStrobe, "rate", 8.0f }, { VocalChain::FxStrobe, "depth", 1.0f },
        { VocalChain::FxStrobe, "waveform", 2.0f },    // square

        { VocalChain::FxEnvelope, "min_hz", 250.0f }, { VocalChain::FxEnvelope, "max_hz", 3000.0f },
        { VocalChain::FxEnvelope, "sensitivity", 6.0f }, { VocalChain::FxEnvelope, "q", 2.0f },
        { VocalChain::FxEnvelope, "attack", 8.0f }, { VocalChain::FxEnvelope, "release", 120.0f },
        { VocalChain::FxEnvelope, "mix", 1.0f },

        { VocalChain::FxPixelator, "bits", 6.0f }, { VocalChain::FxPixelator, "downsample", 8.0f },
        { VocalChain::FxPixelator, "mix", 1.0f },

        // ~15 cents, blended, to thicken without a pitch jump
        { VocalChain::FxDetune, "semitones", 0.15f }, { VocalChain::FxDetune, "mix", 0.5f },
        { VocalChain::FxPitch, "semitones", -12.0f }, { VocalChain::FxPitch, "mix", 0.5f },
        { VocalChain::FxWhammy, "mix", 1.0f },
    };

    const std::vector<VocalChain::PedalTarget>& VocalChain::pedalTargets() {
        // Presets store the position in this list: only ever add at the end.
        static const std::vector<PedalTarget> targets = {
            { "Off", "", 0, 0 },
            { "Volume", "out.pedal", 0, 1 },
            { "Input Gain", "in.level", -24, 24 },
            { "Voice Drive", "voice.drive", 0, 40 },
            { "Voice Tone", "voice.tone", 1000, 16000 },
            { "Voice Mix", "voice.mix", 0, 1 },
            { "Midrange", "eq.peak_db", -20, 20 },
            { "Mid Freq", "eq.peak_hz", 200, 5000 },
            { "FX Mix", "fx.mix", 0, 1 },
            { "Delay Time", "delay.time_ms", 0, 1000 },
            { "Delay Fdbk", "delay.feedback", 0, 1 },
            { "Delay Level", "delay.mix", 0, 1 },
            { "Rev Decay", "reverb.decay", 0, 0.99f },
            { "Rev Level", "reverb.mix", 0, 1 },
        };
        return targets;
    }

    const char* VocalChain::fxName(int type) {
        return kFxNames[std::clamp(type, 0, FxTypeCount - 1)];
    }

    const char* VocalChain::delayName(int type) {
        return kDelayNames[std::clamp(type, 0, DelayTypeCount - 1)];
    }

    VocalChain::VocalChain(int sampleRate)
        : sampleRate_(sampleRate),
          comp_(sampleRate), voice_(sampleRate), eq_(sampleRate), gate_(sampleRate),
          chorus_(sampleRate), flanger_(sampleRate), phaser_(sampleRate), tremolo_(sampleRate),
          envelope_(sampleRate), pixelator_(sampleRate), pitch_(sampleRate),
          delay_(sampleRate), reverb_(sampleRate),
          queue_(1024) {}

    void VocalChain::prepare(int sampleRate, int maxBlock, int /*inChans*/, int outChans) {
        sampleRate_ = sampleRate;
        maxBlock_   = std::max(1, maxBlock);
        outChans_   = std::max(1, outChans);

        AudioNode* const nodes[] = {
            &comp_, &voice_, &eq_, &gate_,
            &chorus_, &flanger_, &phaser_, &tremolo_, &envelope_, &pixelator_, &pitch_,
            &delay_, &reverb_,
        };
        for (AudioNode* n : nodes)
            n->prepare(sampleRate, maxBlock_, 1, 1);

        bufA_.assign(maxBlock_, 0.0f);
        bufB_.assign(maxBlock_, 0.0f);
        setFxType(fxType_);
    }

    void VocalChain::process(const float* const* in, float* const* out, unsigned long frames) {
        ParamChange change;
        while (queue_.pop(change))
            apply(change.path, change.value);

        if (!out) return;
        const float* src = (in && in[0]) ? in[0] : nullptr;

        for (unsigned long done = 0; done < frames;) {
            const unsigned long n = std::min<unsigned long>(frames - done, static_cast<unsigned long>(maxBlock_));
            float* a = bufA_.data();
            float* b = bufB_.data();

            for (unsigned long i = 0; i < n; ++i)
                a[i] = src ? src[done + i] * inLevel_ : 0.0f;

            // Each block reads `a` and writes `b`, then they swap -- so no
            // effect ever has to be safe to run in place.
            auto run = [&](AudioNode& node) {
                const float* ip[1] = { a };
                float* op[1] = { b };
                node.process(ip, op, n);
                std::swap(a, b);
            };

            // ponytail: blocks switch on and off with no crossfade, so toggling
            // one mid-phrase can click. Add a short gain ramp per block (like
            // AudioNoise's do_effect_step) if that turns out to be audible.
            if (on_[BComp])   run(comp_);
            if (on_[BVoice])  run(voice_);
            if (on_[BEq])     run(eq_);
            if (on_[BGate])   run(gate_);
            if (on_[BFx])     run(fxNode());
            if (on_[BDelay])  run(delay_);
            if (on_[BReverb]) run(reverb_);

            for (int c = 0; c < outChans_; ++c) {
                if (!out[c]) continue;
                for (unsigned long i = 0; i < n; ++i)
                    out[c][done + i] = a[i] * outLevel_ * pedalGain_;
            }
            done += n;
        }
    }

    bool VocalChain::known(const std::string& path) {
        static const char* const kBlocks[] = {
            "in.", "out.", "comp.", "voice.", "eq.", "gate.", "fx.", "delay.", "reverb.", "expr.",
        };
        if (path.size() >= sizeof(ParamChange::path)) return false;
        for (const char* b : kBlocks) {
            const size_t len = std::strlen(b);
            if (path.size() > len && path.compare(0, len, b) == 0)
                return true;
        }
        return false;
    }

    bool VocalChain::set(const std::string& path, float value) {
        if (!known(path)) return false;

        // A pedal slot about to change lets go of what it was moving
        if (path.compare(0, 6, "expr.p") == 0 && path.size() == 7 && !releasePedal(path[6] - '0')) return false;
        if (!push(path, value)) return false;

        // A new type loads its own settings, so the old type's knob tweaks no
        // longer describe what is running. Forget them.
        if (path == "fx.type" || path == "voice.type") {
            const std::string prefix = path.substr(0, path.find('.') + 1);
            for (auto it = values_.begin(); it != values_.end();) {
                const bool inBlock = it->first.compare(0, prefix.size(), prefix) == 0;
                const std::string key = inBlock ? it->first.substr(prefix.size()) : std::string();
                const bool keep = !inBlock || key == "on" || key == "type" || key == "pedal" ||
                                  (prefix == "voice." && key == "mix");
                it = keep ? std::next(it) : values_.erase(it);
            }
        }

        values_[path] = value;

        // Show what the type set, so the knobs start from what is heard
        const int type = static_cast<int>(std::lround(value));
        if (path == "voice.type") {
            for (const char* key : { "drive", "level", "tone" })
                values_[std::string("voice.") + key] = Voice::typeDefault(type, key);
        } else if (path == "fx.type") {
            for (const FxDefault& d : kFxDefaults)
                if (d.type == std::clamp(type, 0, FxTypeCount - 1)) values_[std::string("fx.") + d.key] = d.value;
        }
        return true;
    }

    bool VocalChain::push(const std::string& path, float value) {
        ParamChange change {};
        std::memcpy(change.path, path.c_str(), path.size() + 1);
        change.value = value;
        return queue_.push(change);
    }

    // The target of a pedal slot, or nullptr when it is off.
    static const VocalChain::PedalTarget* pedalTarget(float value) {
        const auto& targets = VocalChain::pedalTargets();
        const long i = std::lround(value);
        return i > 0 && i < static_cast<long>(targets.size()) ? &targets[i] : nullptr;
    }

    // Puts a slot's parameter back where the preset has it.
    bool VocalChain::releasePedal(int slot) {
        const PedalTarget* t = pedalTarget(get("expr.p" + std::to_string(slot)));
        if (!t) return true;
        const float value = get(t->path, std::strcmp(t->path, "out.pedal") == 0 ? 1.0f : NAN);
        return std::isnan(value) || push(t->path, value);
    }

    bool VocalChain::whammyActive() const {
        return get("fx.on") >= 0.5f && std::lround(get("fx.type")) == FxWhammy;
    }

    bool VocalChain::setPedal(float position) {
        position = std::clamp(position, 0.0f, 1.0f);
        const bool whammy = whammyActive();
        bool ok = true;
        if (whammy) ok = push("out.pedal", 1.0f) && set("fx.pedal", position);

        for (int slot = 1; slot <= kPedalSlots; ++slot) {
            const std::string n = std::to_string(slot);
            const PedalTarget* t = pedalTarget(get("expr.p" + n));
            if (!t || (whammy && std::strcmp(t->path, "out.pedal") == 0)) continue;

            const float at = dsp::lerp(position, get("expr.min" + n, 0.0f), get("expr.max" + n, 1.0f));
            ok = push(t->path, dsp::lerp(std::clamp(at, 0.0f, 1.0f), t->lo, t->hi)) && ok;
        }
        return ok;
    }

    float VocalChain::get(const std::string& path, float fallback) const {
        const auto it = values_.find(path);
        return it == values_.end() ? fallback : it->second;
    }

    static bool isTypeKey(const std::string& key) {
        return key.size() > 5 && key.compare(key.size() - 5, 5, ".type") == 0;
    }

    bool VocalChain::loadPreset(const Preset& preset) {
        std::map<std::string, float> merged = PresetBank::defaults();
        for (const auto& kv : preset.values)
            merged[kv.first] = kv.second;

        values_.clear();

        // Types first: selecting a type loads its recipe, which the preset's
        // own knob values must then be allowed to override.
        bool ok = push("out.pedal", 1.0f);
        for (const auto& kv : merged)
            if (isTypeKey(kv.first)) ok = set(kv.first, kv.second) && ok;
        for (const auto& kv : merged)
            if (!isTypeKey(kv.first)) ok = set(kv.first, kv.second) && ok;
        return ok;
    }

    Preset VocalChain::snapshot(const std::string& name) const {
        return Preset{ name, values_ };
    }

    void VocalChain::apply(const char* path, float v) {
        const std::string_view p(path);
        const size_t dot = p.find('.');
        if (dot == std::string_view::npos) return;

        const std::string_view block = p.substr(0, dot);

        // ponytail: every parameter name is 15 chars or fewer, so this string
        // lives in the small-string buffer and never allocates on the audio
        // thread. A longer name would -- keep them short.
        const std::string key(p.substr(dot + 1));

        if (key == "on") {
            const bool on = v >= 0.5f;
            if (block == "comp")        on_[BComp]   = on;
            else if (block == "voice")  on_[BVoice]  = on;
            else if (block == "eq")     on_[BEq]     = on;
            else if (block == "gate")   on_[BGate]   = on;
            else if (block == "fx")     on_[BFx]     = on;
            else if (block == "delay")  on_[BDelay]  = on;
            else if (block == "reverb") on_[BReverb] = on;
            return;
        }

        if (block == "in") {
            if (key == "level") inLevel_ = dsp::dbToLevel(std::clamp(v, -24.0f, 24.0f));
        }
        else if (block == "out") {
            if (key == "level") outLevel_ = dsp::dbToLevel(std::clamp(v, -24.0f, 24.0f));
            else if (key == "pedal") {
                const float p = std::clamp(v, 0.0f, 1.0f);
                pedalGain_ = p * p;   // roughly how loudness is heard; silent at the heel
            }
        }
        else if (block == "comp") {
            comp_.setParameters(key, v);
        }
        else if (block == "voice") {
            if (key == "type") voice_.setType(static_cast<int>(std::lround(v)));
            else               voice_.setParameters(key, v);
        }
        else if (block == "eq") {
            eq_.setParameters(key, v);
        }
        else if (block == "gate") {
            gate_.setParameters(key, v);
        }
        else if (block == "fx") {
            if (key == "type") {
                setFxType(static_cast<int>(std::lround(v)));
            } else if (key == "pedal") {
                pedal_ = std::clamp(v, 0.0f, 1.0f);
                if (fxType_ == FxWhammy) pitch_.setParameters("octave", pedal_);
            } else {
                fxSet(key, v);
            }
        }
        else if (block == "delay") {
            if (key == "type")
                delay_.setParameters("tone", std::lround(v) == DelayAnalog ? 0.3f : 1.0f);
            else
                delay_.setParameters(key, v);
        }
        else if (block == "reverb") {
            reverb_.setParameters(key, v);
        }
    }

    void VocalChain::setFxType(int type) {
        fxType_ = std::clamp(type, 0, FxTypeCount - 1);

        // Selecting a type loads that type's settings onto its engine; any
        // fx.* values the preset carries are applied on top afterwards.
        for (const FxDefault& d : kFxDefaults)
            if (d.type == fxType_) fxSet(d.key, d.value);
        if (fxType_ == FxWhammy) pitch_.setParameters("octave", pedal_);   // 0 .. +1 octave
    }

    void VocalChain::fxSet(const std::string& key, float value) {
        switch (fxType_) {
        case FxChorus: case FxVibrato: case FxDoubler: chorus_.setParameters(key, value);    break;
        case FxFlanger:                                flanger_.setParameters(key, value);   break;
        case FxPhaser:                                 phaser_.setParameters(key, value);    break;
        case FxTremolo: case FxStrobe:                 tremolo_.setParameters(key, value);   break;
        case FxEnvelope:                               envelope_.setParameters(key, value);  break;
        case FxPixelator:                              pixelator_.setParameters(key, value); break;
        default:                                       pitch_.setParameters(key, value);     break;
        }
    }

    AudioNode& VocalChain::fxNode() {
        switch (fxType_) {
        case FxChorus: case FxVibrato: case FxDoubler: return chorus_;
        case FxFlanger:                                return flanger_;
        case FxPhaser:                                 return phaser_;
        case FxTremolo: case FxStrobe:                 return tremolo_;
        case FxEnvelope:                               return envelope_;
        case FxPixelator:                              return pixelator_;
        default:                                       return pitch_;
        }
    }
}
