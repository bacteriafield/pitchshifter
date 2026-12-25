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

#include "recorder.h"
#include "../helpers/filesystem.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <vector>

namespace fs = std::filesystem;

namespace PCore {

    // A name nothing uses yet: a recording never replaces another one.
    static fs::path newRecordingPath(const char* extension) {
        const std::time_t now = std::time(nullptr);
        char stamp[32] = "";
        std::strftime(stamp, sizeof stamp, " %Y-%m-%d %H-%M-%S", std::localtime(&now));

        const fs::path dir = fs::absolute(RECORDINGS_PATH);
        fs::create_directories(dir);

        const std::string base = std::string(UNTITLED_SONG) + stamp;
        fs::path path = dir / (base + extension);
        for (int n = 2; fs::exists(path); ++n)
            path = dir / (base + " (" + std::to_string(n) + ")" + extension);
        return path;
    }

    bool Recorder::start(const AudioFormat& format, int sampleRate, int channels, std::string* err) {
        if (recording()) {
            if (err) *err = "already recording";
            return false;
        }

        channels_ = std::clamp(channels, 1, kMaxChannels);
        fs::path path;
        try {
            path = newRecordingPath(format.extension);
        } catch (const fs::filesystem_error& e) {
            if (err) *err = e.what();
            return false;
        }
        if (!file_.open(path, format, sampleRate, channels_, err)) return false;

        path_ = path.u8string();
        sampleRate_ = sampleRate;
        error_.clear();
        failed_ = false;
        finish_ = false;
        written_ = 0;
        dropped_ = 0;
        ring_.clear();

        thread_ = std::thread(&Recorder::writerMain, this);
        active_.store(true, std::memory_order_release);
        return true;
    }

    bool Recorder::stop(std::string* err) {
        if (!recording()) {
            if (err) *err = "not recording";
            return false;
        }
        active_ = false;
        finish_ = true;
        thread_.join();

        std::string closeErr;
        const bool closed = file_.close(&closeErr);
        if (failed_ || !closed) {
            if (err) *err = failed_ ? error_ : closeErr;
            return false;
        }
        return true;
    }

    void Recorder::push(const float* const* channels, unsigned long frames) {
        if (!active_.load(std::memory_order_acquire) || !channels || !channels[0]) return;

        // A mono output leaves the second channel empty
        const float* left = channels[0];
        const float* right = channels_ > 1 && channels[1] ? channels[1] : left;
        for (unsigned long i = 0; i < frames; ++i) {
            if (!ring_.push({ left[i], right[i] })) {
                dropped_.fetch_add(frames - i, std::memory_order_relaxed);
                return;
            }
        }
    }

    // Writes everything waiting on the ring. False once the file fails.
    bool Recorder::drain() {
        std::vector<float> block;
        block.reserve(4096 * kMaxChannels);
        for (;;) {
            block.clear();
            Frame f;
            std::size_t frames = 0;
            while (frames < 4096 && ring_.pop(f)) {
                block.insert(block.end(), f.begin(), f.begin() + channels_);
                ++frames;
            }
            if (frames == 0) return true;
            if (!file_.write(block.data(), frames, &error_)) return false;
            written_.fetch_add(frames, std::memory_order_relaxed);
        }
    }

    void Recorder::writerMain() {
        for (;;) {
            const bool last = finish_.load(std::memory_order_acquire);   // read before the final drain
            if (!drain()) {
                active_ = false;
                failed_.store(true, std::memory_order_release);
                return;
            }
            if (last) return;
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    }
}
