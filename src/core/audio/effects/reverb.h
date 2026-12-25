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

#ifndef REVERB_H
#define REVERB_H

#include "../audio_node.h"
#include "dsp.h"

#include <string>
#include <vector>

namespace PCore {
    //
    // The eight reverbs printed on the Vocal 300. One feedback delay network --
    // eight delay lines that feed each other -- sized and damped per type. The
    // names are DigiTech's; the settings are ours, each built to sound like
    // its name.
    //
    class Reverb : public AudioNode {
    public:
        enum Type { Hall, Plate, Room, Chamber, Garage, Church, Arena, Space, TypeCount };

        static const char* typeName(int type);

        explicit Reverb(int sampleRate);

        void prepare(int sampleRate, int maxBlock, int inChans, int outChans) override;
        void process(const float* const* in, float* const* out, unsigned long frames) override;

        // "type", "decay" 0 .. 0.99 (of the type's longest tail),
        // "damping" 0 .. 1 (how fast the highs die), "mix" 0 .. 1
        void setParameters(const std::string& param, float value);

    private:
        static constexpr int kLines = 8;
        static constexpr int kDiffusers = 3;

        int sampleRate_;
        int type_ = Hall;
        float decay_ = 0.5f;
        float damping_ = 0.4f;
        float mix_ = 0.25f;

        dsp::DelayLine pre_;
        dsp::DelayLine diffuser_[kDiffusers];
        dsp::DelayLine line_[kLines];
        float lp_[kLines] = {};      // damping filter state

        float preSamples_ = 0.0f;
        float diffuserSamples_[kDiffusers] = {};
        float lineSamples_[kLines] = {};
        float feedback_[kLines] = {};
        float lpCoeff_ = 1.0f;
        float inputGain_ = 0.35f;

        void recalculate();
    };
}

#endif // REVERB_H
