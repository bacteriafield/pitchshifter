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

#include "reverb.h"

#include <algorithm>
#include <cmath>

namespace PCore {

    namespace {
        struct Recipe {
            const char* name;
            float size;         // scales the delay lines
            float preMs;        // gap before the reverb starts
            float tailS;        // time to fall 60dB with "decay" all the way up
            float brightHz;     // damping filter with "damping" at 0
        };

        const Recipe kRecipes[Reverb::TypeCount] = {
            //  name       size   pre    tail   bright
            { "Hall",     1.20f, 20.0f,  6.0f, 12000.0f },
            { "Plate",    0.50f,  0.0f,  4.0f, 18000.0f },
            { "Room",     0.35f,  5.0f,  1.5f, 11000.0f },
            { "Chamber",  0.65f, 10.0f,  2.5f, 13000.0f },
            { "Garage",   0.55f,  8.0f,  2.0f,  6000.0f },
            { "Church",   1.60f, 30.0f,  9.0f,  9000.0f },
            { "Arena",    1.90f, 45.0f,  8.0f,  8000.0f },
            { "Space",    2.20f, 60.0f, 20.0f, 15000.0f },
        };
        constexpr float kMaxSize = 2.2f;
        constexpr float kMaxPreMs = 60.0f;

        // Unrelated lengths, so the echoes never line up into a pitch
        const float kLineMs[] = { 29.7f, 34.1f, 39.3f, 43.7f, 50.3f, 56.9f, 63.1f, 71.9f };
        const float kDiffuserMs[] = { 7.3f, 4.1f, 1.9f };
        constexpr float kDiffusion = 0.6f;
    }

    const char* Reverb::typeName(int type) {
        return kRecipes[std::clamp(type, 0, TypeCount - 1)].name;
    }

    Reverb::Reverb(int sampleRate) : sampleRate_(sampleRate) {}

    void Reverb::prepare(int sampleRate, int /*maxBlock*/, int /*inChans*/, int /*outChans*/) {
        sampleRate_ = sampleRate;

        // Sized for the largest type up front, so setParameters never
        // reallocates on the audio thread.
        const auto room = [&](float ms) { return static_cast<size_t>(ms * 0.001f * sampleRate_) + 4; };
        pre_.resize(room(kMaxPreMs));
        for (int i = 0; i < kDiffusers; ++i) diffuser_[i].resize(room(kDiffuserMs[i]));
        for (int i = 0; i < kLines; ++i) line_[i].resize(room(kLineMs[i] * kMaxSize));
        std::fill(std::begin(lp_), std::end(lp_), 0.0f);
        recalculate();
    }

    void Reverb::recalculate() {
        const Recipe& r = kRecipes[type_];
        const float perMs = 0.001f * static_cast<float>(sampleRate_);
        const float tail = r.tailS * (0.08f + 0.92f * decay_);

        preSamples_ = r.preMs * perMs;
        for (int i = 0; i < kDiffusers; ++i) diffuserSamples_[i] = kDiffuserMs[i] * perMs;
        for (int i = 0; i < kLines; ++i) {
            const float ms = kLineMs[i] * r.size;
            lineSamples_[i] = std::floor(ms * perMs);
            feedback_[i] = std::pow(10.0f, -3.0f * ms * 0.001f / tail);
        }

        // A longer tail piles up more sound: feed it less, so DECAY is not a volume knob
        const float g = feedback_[kLines / 2];
        inputGain_ = 0.7f * std::sqrt(1.0f - g * g);

        // From the type's own brightness down to 1kHz
        const float hz = r.brightHz * std::pow(1000.0f / r.brightHz, damping_);
        lpCoeff_ = 1.0f - std::exp(-dsp::kTwoPi * hz / static_cast<float>(sampleRate_));
    }

    void Reverb::process(const float* const* in, float* const* out, unsigned long frames) {
        if (!out || !out[0]) return;

        const float* x = (in && in[0]) ? in[0] : nullptr;
        float* y = out[0];
        if (!x) { std::fill_n(y, frames, 0.0f); return; }

        for (unsigned long n = 0; n < frames; ++n) {
            // read(d) before this sample is written is d + 1 samples ago
            float v = pre_.read(preSamples_);
            pre_.write(x[n]);
            if (preSamples_ < 1.0f) v = x[n];

            // Allpasses smear each word before the network repeats it
            for (int i = 0; i < kDiffusers; ++i) {
                const float d = diffuser_[i].read(diffuserSamples_[i] - 1.0f);
                const float w = v + kDiffusion * d;
                diffuser_[i].write(w);
                v = d - kDiffusion * w;
            }

            float tap[kLines];
            float sum = 0.0f, wet = 0.0f;
            for (int i = 0; i < kLines; ++i) {
                lp_[i] += lpCoeff_ * (line_[i].read(lineSamples_[i] - 1.0f) - lp_[i]);
                tap[i] = lp_[i] * feedback_[i];
                sum += tap[i];
                wet += (i & 1) ? -tap[i] : tap[i];
            }

            // Householder mix: every line feeds every other, without gaining energy
            sum *= 2.0f / kLines;
            for (int i = 0; i < kLines; ++i)
                line_[i].write(v * inputGain_ + tap[i] - sum);

            y[n] = dsp::lerp(mix_, x[n], wet);
        }
    }

    void Reverb::setParameters(const std::string& param, float value) {
        if (param == "mix") { mix_ = std::clamp(value, 0.0f, 1.0f); return; }
        else if (param == "type")    type_ = std::clamp(static_cast<int>(std::lround(value)), 0, TypeCount - 1);
        else if (param == "decay")   decay_ = std::clamp(value, 0.0f, 0.99f);
        else if (param == "damping") damping_ = std::clamp(value, 0.0f, 1.0f);
        else return;
        recalculate();
    }
}
