//
// Does a recording hold exactly what the engine played, in every format?
// Drives the audio callback by hand, so it needs no audio device. Records into
// data/songs/ under the directory it runs from.
//
//   build/bin/record_check
//

#include "core/audio/audio_engine.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace PCore;
using Bytes = std::vector<unsigned char>;

static int failures = 0;

static void check(bool ok, const std::string& what) {
    std::printf("%s  %s\n", ok ? "ok" : "FAIL", what.c_str());
    if (!ok) ++failures;
}

static uint32_t number(const Bytes& b, size_t at, int n, bool bigEndian) {
    uint32_t v = 0;
    for (int i = 0; i < n; ++i)
        v |= static_cast<uint32_t>(b.at(at + (bigEndian ? n - 1 - i : i))) << (8 * i);
    return v;
}

// Where a chunk's contents start, walking the chunks like any reader does. 0 if absent.
static size_t chunk(const Bytes& b, const char* id, bool bigEndian) {
    for (size_t at = 12; at + 8 <= b.size();) {
        if (std::memcmp(&b[at], id, 4) == 0) return at + 8;
        const uint32_t size = number(b, at + 4, 4, bigEndian);
        at += 8 + size + (size & 1);
    }
    return 0;
}

static void checkFormat(const AudioFormat& f, int channels) {
    const std::string what = std::string(f.name) + (channels == 1 ? " mono: " : " stereo: ");
    const int rate = 44100, block = 512, blocks = 41;
    AudioEngine engine(rate, block, 1, channels);
    std::string err;
    if (!engine.startRecording(f, &err)) { check(false, what + err); return; }
    check(!engine.startRecording(f, &err), what + "a second start is refused");

    std::vector<float> played;
    std::vector<float> in(block), left(block), right(block);
    size_t n = 0;
    for (int b = 0; b < blocks; ++b) {
        const int frames = b == 0 ? block - 1 : block;   // an odd total, so 24-bit mono needs its pad byte
        for (int i = 0; i < frames; ++i, ++n)
            in[i] = 0.5f * static_cast<float>(std::sin(0.05 * static_cast<double>(n)));
        const float* ip[1] = { in.data() };
        float* op[2] = { left.data(), right.data() };
        AudioEngine::driverCallback(ip, op, static_cast<unsigned long>(frames), &engine);
        played.insert(played.end(), left.begin(), left.begin() + frames);
    }

    const bool stopped = engine.recorder().stop(&err);
    check(stopped && engine.recorder().droppedFrames() == 0, what + "recorded without losses " + err);

    const std::filesystem::path path = std::filesystem::u8path(engine.recorder().path());
    check(path.is_absolute() && path.extension() == f.extension &&
          path.parent_path().filename() == "songs", what + "saved in songs/ with its extension");

    std::ifstream file(path, std::ios::binary);
    const Bytes b((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    std::filesystem::remove(path);

    const bool aiff = f.container == AudioFormat::Aiff;
    const uint32_t bytes = static_cast<uint32_t>(f.bits / 8);
    const uint32_t frames = static_cast<uint32_t>(n);
    const size_t fmt = chunk(b, aiff ? "COMM" : "fmt ", aiff);
    size_t data = chunk(b, aiff ? "SSND" : "data", aiff);
    if (!fmt || !data) { check(false, what + "has its chunks"); return; }

    check(number(b, 4, 4, aiff) + 8 == b.size() && b.size() % 2 == 0, what + "the file size is right");
    if (aiff) {
        check(number(b, fmt, 2, true) == static_cast<uint32_t>(channels) && number(b, fmt + 2, 4, true) == frames &&
              number(b, fmt + 6, 2, true) == static_cast<uint32_t>(f.bits), what + "the header is right");
        // 44100 as an 80-bit float
        const unsigned char expected[10] = { 0x40, 0x0E, 0xAC, 0x44, 0, 0, 0, 0, 0, 0 };
        check(std::memcmp(&b[fmt + 8], expected, 10) == 0, what + "the sample rate is right");
        data += 8;
    } else {
        check(number(b, fmt, 2, false) == (f.isFloat ? 3u : 1u) &&
              number(b, fmt + 2, 2, false) == static_cast<uint32_t>(channels) &&
              number(b, fmt + 4, 4, false) == static_cast<uint32_t>(rate) &&
              number(b, fmt + 14, 2, false) == static_cast<uint32_t>(f.bits) &&
              number(b, data - 4, 4, false) == frames * bytes * static_cast<uint32_t>(channels), what + "the header is right");
    }

    double worst = 0;
    for (size_t i = 0; i < n; ++i) {
        for (int c = 0; c < channels; ++c) {
            const uint32_t raw = number(b, data + (i * channels + c) * bytes, static_cast<int>(bytes), aiff);
            double v;
            if (f.isFloat) {
                float x;
                std::memcpy(&x, &raw, 4);
                v = x;
            } else {
                const int shift = 32 - f.bits;
                v = static_cast<int32_t>(raw << shift) / 2147483648.0;
            }
            worst = std::max(worst, std::fabs(v - played[i]));
        }
    }
    check(worst < (f.bits == 16 ? 5e-5 : 1e-6), what + "the samples are what was played");
}

int main() {
    for (const AudioFormat& f : audioFormats())
        for (int channels : { 1, 2 }) checkFormat(f, channels);

    // Two in the same second must not share a file
    AudioEngine a(48000, 512, 1, 2);
    std::string err, first;
    a.startRecording(audioFormats().front(), &err);
    a.recorder().stop();
    first = a.recorder().path();
    a.startRecording(audioFormats().front(), &err);
    a.recorder().stop();
    check(first != a.recorder().path() && std::filesystem::exists(std::filesystem::u8path(first)),
          "a recording never replaces another");
    std::filesystem::remove(std::filesystem::u8path(first));
    std::filesystem::remove(std::filesystem::u8path(a.recorder().path()));

    std::printf(failures ? "record check FAILED (%d)\n" : "record check OK\n", failures);
    return failures != 0;
}
