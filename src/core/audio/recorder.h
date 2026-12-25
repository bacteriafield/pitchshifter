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

#ifndef PCORE_AUDIO_RECORDER_H
#define PCORE_AUDIO_RECORDER_H

#include "audio_file.h"
#include "../rt/ring_buffer.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <string>
#include <thread>

namespace PCore {
    //
    // Records what the engine plays. The audio callback only pushes frames on a
    // lock-free ring; a thread of our own takes them off and writes the file.
    //
    // start(), stop() and the queries belong to the control thread.
    //
    class Recorder {
    public:
        static constexpr int kMaxChannels = 2;

        Recorder() : ring_(1u << 17) {}   // 2.7s at 48kHz, for when the disk stalls
        ~Recorder() { stop(); }

        // Starts a new file in RECORDINGS_PATH, named after the date and time.
        bool start(const AudioFormat& format, int sampleRate, int channels, std::string* err);

        // Finishes the file. False if some of it could not be written; what
        // was written before that is kept.
        bool stop(std::string* err = nullptr);

        bool recording() const { return thread_.joinable(); }
        bool failed() const { return failed_.load(std::memory_order_acquire); }   // stop() says why
        double seconds() const { return static_cast<double>(written_.load(std::memory_order_relaxed)) / sampleRate_; }
        std::uint64_t droppedFrames() const { return dropped_.load(std::memory_order_relaxed); }
        const std::string& path() const { return path_; }   // the current or last file, absolute

        // Audio thread only. Does nothing unless recording.
        void push(const float* const* channels, unsigned long frames);

    private:
        using Frame = std::array<float, kMaxChannels>;

        void writerMain();
        bool drain();

        SpscRing<Frame> ring_;
        std::thread thread_;
        std::atomic<bool> active_{false};     // the audio thread should push
        std::atomic<bool> finish_{false};     // the writer should empty the ring and leave
        std::atomic<bool> failed_{false};
        std::atomic<std::uint64_t> written_{0};
        std::atomic<std::uint64_t> dropped_{0};

        AudioFileWriter file_;
        std::string error_;                   // the writer's; read after failed_ or join()
        std::string path_;
        int sampleRate_ = 48000;
        int channels_ = kMaxChannels;
    };
}

#endif // PCORE_AUDIO_RECORDER_H
