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

#ifndef PCORE_AUDIO_FILE_H
#define PCORE_AUDIO_FILE_H

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace PCore {

    struct AudioFormat {
        enum Container { Wav, Aiff };

        const char* id;          // what the CLI takes, e.g. "wav16"
        const char* name;        // what the panel shows
        const char* extension;   // from helpers/filesystem.h
        Container container;
        int bits;
        bool isFloat;
    };

    // Every format a recording can be saved in. The first is the default.
    const std::vector<AudioFormat>& audioFormats();
    const AudioFormat* findAudioFormat(const std::string& id);   // nullptr if unknown

    // An uncompressed audio file being written, WAV or AIFF.
    class AudioFileWriter {
    public:
        ~AudioFileWriter() { std::string ignored; close(&ignored); }

        bool open(const std::filesystem::path& path, const AudioFormat& format,
                  int sampleRate, int channels, std::string* err);

        // Interleaved samples, -1 .. 1. Integer formats clip what is outside.
        bool write(const float* samples, std::size_t frames, std::string* err);

        // Fills in the sizes the header could not know at the start.
        bool close(std::string* err);

    private:
        std::vector<unsigned char> header() const;

        std::ofstream file_;
        AudioFormat format_{};
        int sampleRate_ = 0;
        int channels_ = 0;
        std::uint64_t dataBytes_ = 0;
        std::vector<unsigned char> bytes_;
    };
}

#endif // PCORE_AUDIO_FILE_H
