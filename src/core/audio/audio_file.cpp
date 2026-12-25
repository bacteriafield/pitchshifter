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

#include "audio_file.h"
#include "../helpers/filesystem.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace PCore {

    const std::vector<AudioFormat>& audioFormats() {
        static const std::vector<AudioFormat> formats = {
            { "wav",    "WAV 24-bit",       AUDIO_EXT_WAV,  AudioFormat::Wav,  24, false },
            { "wav16",  "WAV 16-bit",       AUDIO_EXT_WAV,  AudioFormat::Wav,  16, false },
            { "wav32f", "WAV 32-bit float", AUDIO_EXT_WAV,  AudioFormat::Wav,  32, true },
            { "aiff",   "AIFF 24-bit",      AUDIO_EXT_AIFF, AudioFormat::Aiff, 24, false },
            { "aiff16", "AIFF 16-bit",      AUDIO_EXT_AIFF, AudioFormat::Aiff, 16, false },
        };
        return formats;
    }

    const AudioFormat* findAudioFormat(const std::string& id) {
        for (const AudioFormat& f : audioFormats())
            if (id == f.id) return &f;
        return nullptr;
    }

    // Both containers count bytes in 32 bits, and many readers treat them as
    // signed. Just under 2 GB is about two hours of 24-bit stereo at 48 kHz.
    static constexpr std::uint64_t kMaxDataBytes = 0x7FFFFFFFu - 1024;

    namespace {
        using Bytes = std::vector<unsigned char>;

        void tag(Bytes& b, const char* id) { b.insert(b.end(), id, id + 4); }

        void little(Bytes& b, std::uint32_t v, int n) {
            for (int i = 0; i < n; ++i) b.push_back(static_cast<unsigned char>(v >> (8 * i)));
        }

        void big(Bytes& b, std::uint32_t v, int n) {
            for (int i = n - 1; i >= 0; --i) b.push_back(static_cast<unsigned char>(v >> (8 * i)));
        }

        // AIFF keeps its sample rate as an 80-bit float
        void extended(Bytes& b, std::uint32_t v) {
            int shift = 0;
            while (!(v & 0x80000000u)) { v <<= 1; ++shift; }
            big(b, static_cast<std::uint32_t>(16383 + 31 - shift), 2);
            big(b, v, 4);
            big(b, 0, 4);
        }
    }

    std::vector<unsigned char> AudioFileWriter::header() const {
        const auto data = static_cast<std::uint32_t>(dataBytes_);
        const std::uint32_t pad = data & 1;   // chunks are padded to an even size
        const auto rate = static_cast<std::uint32_t>(sampleRate_);
        const auto frame = static_cast<std::uint32_t>(channels_ * format_.bits / 8);
        const std::uint32_t frames = data / frame;

        Bytes b;
        if (format_.container == AudioFormat::Wav) {
            // Float WAVs carry an extension size in "fmt " and a "fact" chunk
            const std::uint32_t extra = format_.isFloat ? 2 + 12 : 0;
            tag(b, "RIFF"); little(b, 36 + extra + data + pad, 4); tag(b, "WAVE");
            tag(b, "fmt "); little(b, format_.isFloat ? 18 : 16, 4);
            little(b, format_.isFloat ? 3 : 1, 2);
            little(b, static_cast<std::uint32_t>(channels_), 2);
            little(b, rate, 4);
            little(b, rate * frame, 4);
            little(b, frame, 2);
            little(b, static_cast<std::uint32_t>(format_.bits), 2);
            if (format_.isFloat) {
                little(b, 0, 2);
                tag(b, "fact"); little(b, 4, 4); little(b, frames, 4);
            }
            tag(b, "data"); little(b, data, 4);
        } else {
            tag(b, "FORM"); big(b, 46 + data + pad, 4); tag(b, "AIFF");
            tag(b, "COMM"); big(b, 18, 4);
            big(b, static_cast<std::uint32_t>(channels_), 2);
            big(b, frames, 4);
            big(b, static_cast<std::uint32_t>(format_.bits), 2);
            extended(b, rate);
            tag(b, "SSND"); big(b, 8 + data, 4); big(b, 0, 4); big(b, 0, 4);
        }
        return b;
    }

    bool AudioFileWriter::open(const std::filesystem::path& path, const AudioFormat& format,
                               int sampleRate, int channels, std::string* err) {
        if (sampleRate <= 0 || channels <= 0) {
            if (err) *err = "invalid sample rate or channel count";
            return false;
        }
        format_ = format;
        sampleRate_ = sampleRate;
        channels_ = channels;
        dataBytes_ = 0;

        file_.clear();
        file_.open(path, std::ios::binary | std::ios::trunc);
        const Bytes h = header();
        if (file_) file_.write(reinterpret_cast<const char*>(h.data()), static_cast<std::streamsize>(h.size()));
        if (!file_) {
            file_.close();
            if (err) *err = "cannot write " + path.u8string();
            return false;
        }
        return true;
    }

    bool AudioFileWriter::write(const float* samples, std::size_t frames, std::string* err) {
        const std::size_t count = frames * static_cast<std::size_t>(channels_);
        const std::size_t size = count * static_cast<std::size_t>(format_.bits / 8);
        if (dataBytes_ + size > kMaxDataBytes) {
            if (err) *err = "the file reached the 2 GB limit of its format";
            return false;
        }

        bytes_.clear();
        const float scale = static_cast<float>((1u << (format_.bits - 1)) - 1);
        for (std::size_t i = 0; i < count; ++i) {
            const float x = std::isfinite(samples[i]) ? samples[i] : 0.0f;
            if (format_.isFloat) {
                std::uint32_t raw;
                std::memcpy(&raw, &x, sizeof raw);
                little(bytes_, raw, 4);
                continue;
            }
            const auto v = static_cast<std::uint32_t>(std::lround(std::clamp(x, -1.0f, 1.0f) * scale));
            if (format_.container == AudioFormat::Aiff) big(bytes_, v, format_.bits / 8);
            else                                        little(bytes_, v, format_.bits / 8);
        }

        file_.write(reinterpret_cast<const char*>(bytes_.data()), static_cast<std::streamsize>(size));
        if (!file_) {
            if (err) *err = "write failed (is the disk full?)";
            return false;
        }
        dataBytes_ += size;
        return true;
    }

    bool AudioFileWriter::close(std::string* err) {
        if (!file_.is_open()) return true;

        // After a failed write the frames before it are still good: keep them.
        file_.clear();
        const Bytes h = header();
        file_.seekp(static_cast<std::streamoff>(h.size() + dataBytes_));
        if (dataBytes_ & 1) file_.put(0);
        file_.seekp(0);
        file_.write(reinterpret_cast<const char*>(h.data()), static_cast<std::streamsize>(h.size()));
        file_.close();
        if (!file_) {
            if (err) *err = "could not finish the file (is the disk full?)";
            return false;
        }
        return true;
    }
}
