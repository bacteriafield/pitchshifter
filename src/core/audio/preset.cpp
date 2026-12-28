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

#include "preset.h"
#include "vocal_chain.h"
#include "../helpers/filesystem.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <locale>
#include <ostream>
#include <sstream>

namespace PCore {

    const std::map<std::string, float>& PresetBank::defaults() {
        // Everything off and every level at unity, so an empty preset is a wire.
        static const std::map<std::string, float> d = {
            { "in.level", 0.0f }, { "out.level", 0.0f },

            { "comp.on", 0.0f }, { "comp.threshold", -20.0f }, { "comp.ratio", 4.0f },
            { "comp.attack", 15.0f }, { "comp.release", 150.0f }, { "comp.makeup", 0.0f },

            { "voice.on", 0.0f }, { "voice.type", 0.0f }, { "voice.mix", 1.0f },

            { "eq.on", 0.0f },
            { "eq.band0", 0.0f }, { "eq.band1", 0.0f }, { "eq.band2", 0.0f }, { "eq.band3", 0.0f },
            { "eq.band4", 0.0f }, { "eq.band5", 0.0f }, { "eq.band6", 0.0f }, { "eq.band7", 0.0f },
            { "eq.band8", 0.0f }, { "eq.band9", 0.0f },
            { "eq.peak_db", 0.0f }, { "eq.peak_hz", 1000.0f },

            { "gate.on", 0.0f }, { "gate.threshold", -60.0f },
            { "gate.attack", 1.0f }, { "gate.release", 80.0f },

            { "fx.on", 0.0f }, { "fx.type", 0.0f }, { "fx.pedal", 0.0f },

            { "delay.on", 0.0f }, { "delay.type", 0.0f }, { "delay.time_ms", 350.0f },
            { "delay.feedback", 0.3f }, { "delay.mix", 0.3f },

            { "reverb.on", 0.0f }, { "reverb.type", 0.0f }, { "reverb.decay", 0.35f },
            { "reverb.damping", 0.4f }, { "reverb.mix", 0.25f },

            // Out of the box the pedal is a volume pedal (see VocalChain::PedalTarget)
            { "expr.p1", 1.0f }, { "expr.min1", 0.0f }, { "expr.max1", 1.0f },
            { "expr.p2", 0.0f }, { "expr.min2", 0.0f }, { "expr.max2", 1.0f },
            { "expr.p3", 0.0f }, { "expr.min3", 0.0f }, { "expr.max3", 1.0f },
        };
        return d;
    }

    const std::vector<Preset>& PresetBank::factory() {
        // The names are real Vocal 300 factory presets, from its manual. The
        // settings are ours: DigiTech's values aren't published.
        static const std::vector<Preset> f = {
            { "Vocal Delay", {
                { "comp.on", 1 }, { "comp.threshold", -18 }, { "comp.makeup", 3 },
                { "gate.on", 1 }, { "gate.threshold", -55 },
                { "delay.on", 1 }, { "delay.time_ms", 380 }, { "delay.feedback", 0.35f }, { "delay.mix", 0.3f },
                { "reverb.on", 1 }, { "reverb.mix", 0.2f },
            } },
            { "Monster", {
                { "voice.on", 1 }, { "voice.type", Voice::Monster },
                { "gate.on", 1 }, { "gate.threshold", -50 },
                { "reverb.on", 1 }, { "reverb.mix", 0.15f },
            } },
            { "50's Slapback Delay", {
                { "voice.on", 1 }, { "voice.type", Voice::TubePre },
                { "delay.on", 1 }, { "delay.type", VocalChain::DelayAnalog },
                { "delay.time_ms", 110 }, { "delay.feedback", 0.1f }, { "delay.mix", 0.35f },
            } },
            { "Grunge Vocal", {
                { "comp.on", 1 }, { "comp.ratio", 6 }, { "comp.makeup", 2 },
                { "voice.on", 1 }, { "voice.type", Voice::Grunge },
                { "gate.on", 1 }, { "gate.threshold", -45 },
                { "reverb.on", 1 }, { "reverb.mix", 0.15f },
            } },
            { "Thicken", {
                { "comp.on", 1 }, { "comp.makeup", 2 },
                { "fx.on", 1 }, { "fx.type", VocalChain::FxDoubler },
                { "reverb.on", 1 }, { "reverb.mix", 0.2f },
            } },
            { "Vocal Plate", {
                { "comp.on", 1 },
                { "eq.on", 1 }, { "eq.band0", -3 }, { "eq.band9", 3 },
                { "reverb.on", 1 }, { "reverb.type", Reverb::Plate }, { "reverb.decay", 0.5f }, { "reverb.mix", 0.35f },
            } },
            { "Wizard", {
                { "voice.on", 1 }, { "voice.type", Voice::Wizard },
                { "delay.on", 1 }, { "delay.time_ms", 300 }, { "delay.feedback", 0.4f }, { "delay.mix", 0.25f },
                { "reverb.on", 1 }, { "reverb.mix", 0.3f },
            } },
            { "Warm Tube Delay", {
                { "voice.on", 1 }, { "voice.type", Voice::TubePre },
                { "delay.on", 1 }, { "delay.type", VocalChain::DelayAnalog },
                { "delay.time_ms", 420 }, { "delay.feedback", 0.45f }, { "delay.mix", 0.3f },
                { "reverb.on", 1 }, { "reverb.mix", 0.15f },
            } },
            { "Distorted Tremolo", {
                { "voice.on", 1 }, { "voice.type", Voice::Overdrive },
                { "fx.on", 1 }, { "fx.type", VocalChain::FxTremolo }, { "fx.rate", 6 }, { "fx.depth", 0.8f },
            } },
            { "Karaoke Delay", {
                { "comp.on", 1 }, { "comp.threshold", -22 }, { "comp.makeup", 4 },
                { "eq.on", 1 }, { "eq.peak_db", 2 },
                { "delay.on", 1 }, { "delay.time_ms", 320 }, { "delay.feedback", 0.3f }, { "delay.mix", 0.25f },
                { "reverb.on", 1 }, { "reverb.decay", 0.6f }, { "reverb.mix", 0.3f },
            } },
            { "Mars Man", {
                { "voice.on", 1 }, { "voice.type", Voice::Alien },
                { "fx.on", 1 }, { "fx.type", VocalChain::FxFlanger },
                { "reverb.on", 1 }, { "reverb.mix", 0.2f },
            } },
        };
        return f;
    }

    static std::string trim(const std::string& s) {
        const size_t first = s.find_first_not_of(" \t\r");
        if (first == std::string::npos) return std::string();
        const size_t last = s.find_last_not_of(" \t\r");
        return s.substr(first, last - first + 1);
    }

    static bool fail(std::string* err, int line, const char* what) {
        if (err) *err = "line " + std::to_string(line) + ": " + what;
        return false;
    }

    const Preset* PresetBank::find(const std::string& name) const {
        for (const Preset& p : user_)
            if (p.name == name) return &p;
        for (const Preset& p : factory())
            if (p.name == name) return &p;
        return nullptr;
    }

    bool PresetBank::store(const Preset& preset, std::string* err) {
        // A name the text format can't round-trip would silently come back
        // different next session, so refuse it up front.
        if (preset.name.empty() || preset.name != trim(preset.name) ||
            preset.name.find_first_of("[]\r\n") != std::string::npos) {
            if (err) *err = "invalid preset name '" + preset.name + "'";
            return false;
        }

        for (Preset& p : user_) {
            if (p.name == preset.name) {
                p = preset;
                return true;
            }
        }

        if (user_.size() >= kUserSlots) {
            if (err) *err = "all " + std::to_string(kUserSlots) + " user slots are full";
            return false;
        }
        user_.push_back(preset);
        return true;
    }

    bool PresetBank::parse(std::istream& in, std::vector<Preset>& out, std::string* err) {
        std::string raw;
        int lineNo = 0;
        bool inPreset = false;

        while (std::getline(in, raw)) {
            ++lineNo;
            const std::string line = trim(raw);
            if (line.empty() || line[0] == '#') continue;

            if (line[0] == '[') {
                const std::string name = (line.size() >= 2 && line.back() == ']')
                                       ? trim(line.substr(1, line.size() - 2))
                                       : std::string();
                if (name.empty()) return fail(err, lineNo, "expected [preset name]");
                out.push_back(Preset{ name, {} });
                inPreset = true;
                continue;
            }

            const size_t eq = line.find('=');
            if (!inPreset || eq == std::string::npos)
                return fail(err, lineNo, "expected key=value inside a [preset]");

            const std::string key = trim(line.substr(0, eq));
            const std::string val = trim(line.substr(eq + 1));

            // Not strtof: it follows the system's language, and where the decimal
            // separator is a comma it stops at the point in "0.35".
            float v = 0.0f;
            std::istringstream number(val);
            number.imbue(std::locale::classic());
            number >> v;
            if (key.empty() || number.fail() || !number.eof() || !std::isfinite(v))
                return fail(err, lineNo, "expected key=<number>");

            out.back().values[key] = v;
        }
        return true;
    }

    void PresetBank::write(std::ostream& out, const std::vector<Preset>& presets) {
        const std::locale previous = out.imbue(std::locale::classic());
        const auto precision = out.precision(std::numeric_limits<float>::max_digits10);
        out << "# PitchShifter user presets\n";
        for (const Preset& p : presets) {
            out << "\n[" << p.name << "]\n";
            for (const auto& kv : p.values)
                out << kv.first << '=' << kv.second << '\n';
        }
        out.precision(precision);
        out.imbue(previous);
    }

    static std::string environment(const char* name) {
        const char* v = std::getenv(name);
        return v ? v : "";
    }

#if !defined(_WIN32)
    // The user's documents folder. On Linux its name follows the language
    // ("Documentos"), and the desktop writes down which one it is.
    static std::filesystem::path documents(const std::string& home) {
        namespace fs = std::filesystem;
#if !defined(__APPLE__)
        const std::string config = environment("XDG_CONFIG_HOME");
        std::ifstream dirs((config.empty() ? fs::path(home) / ".config" : fs::path(config)) / "user-dirs.dirs");
        const std::string key = "XDG_DOCUMENTS_DIR=\"";
        for (std::string line; std::getline(dirs, line);) {
            if (line.compare(0, key.size(), key) != 0) continue;
            std::string value = line.substr(key.size(), line.find('"', key.size()) - key.size());
            if (value.compare(0, 6, "$HOME/") == 0) value = home + value.substr(5);
            if (fs::path(value).is_absolute()) return value;
        }
#endif
        return fs::path(home) / "Documents";
    }
#endif

    std::string PresetBank::userFile() {
        namespace fs = std::filesystem;
        fs::path dir;
        if (const std::string chosen = environment("PITCHSHIFTER_DATA"); !chosen.empty())
            dir = chosen;
#if defined(_WIN32)
        else if (const std::string appData = environment("APPDATA"); !appData.empty())
            dir = fs::path(appData) / "PitchShifter";
#else
        else if (const std::string home = environment("HOME"); !home.empty())
            dir = documents(home) / "pitchshifter" / "presets";
#endif
        return (dir / USER_PRESETS_FILE).string();
    }

    bool PresetBank::loadUser(std::string* err) {
        namespace fs = std::filesystem;
        std::vector<std::string> files = { userFile() };
        // Older versions kept the file in the folder for application data, and
        // before that in whatever directory they ran from
#if !defined(_WIN32)
        if (const std::string home = environment("HOME"); !home.empty() && environment("PITCHSHIFTER_DATA").empty()) {
#if defined(__APPLE__)
            const fs::path old = fs::path(home) / "Library/Application Support/PitchShifter";
#else
            const std::string data = environment("XDG_DATA_HOME");
            const fs::path old = (data.empty() ? fs::path(home) / ".local/share" : fs::path(data)) / "pitchshifter";
#endif
            files.push_back((old / USER_PRESETS_FILE).string());
        }
#endif
        files.push_back(USER_PRESETS_FILE);

        std::error_code ignored;
        for (const std::string& file : files)
            if (fs::exists(file, ignored)) return load(file, err);
        return true;
    }

    bool PresetBank::load(const std::string& file, std::string* err) {
        std::ifstream f(file);
        if (!f) {
            if (err) *err = "cannot open " + file;
            return false;
        }

        // The next save would replace a file we can't read, so keep a copy of it
        const auto keepCopy = [&] {
            std::error_code ignored;
            std::filesystem::copy_file(file, file + ".bad", std::filesystem::copy_options::overwrite_existing, ignored);
        };

        std::vector<Preset> parsed;
        if (!parse(f, parsed, err)) { keepCopy(); return false; }

        // All or nothing: a bad file leaves the current user presets alone.
        std::vector<Preset> previous;
        previous.swap(user_);
        for (const Preset& p : parsed) {
            if (!store(p, err)) {
                user_.swap(previous);
                keepCopy();
                return false;
            }
        }
        return true;
    }

    bool PresetBank::save(const std::string& file, std::string* err) const {
        // Write beside the target and rename over it, so a crash mid-write
        // can't destroy the presets that were already there.
        const std::string tmp = file + ".tmp";
        const std::filesystem::path folder = std::filesystem::path(file).parent_path();
        std::error_code ignored;   // if this fails, so does opening the file below
        if (!folder.empty()) std::filesystem::create_directories(folder, ignored);
        {
            std::ofstream f(tmp, std::ios::trunc);
            if (!f) {
                if (err) *err = "cannot write " + tmp;
                return false;
            }
            write(f, user_);
            f.flush();
            if (!f) {
                if (err) *err = "write failed for " + tmp;
                return false;
            }
        }

        if (std::rename(tmp.c_str(), file.c_str()) != 0) {
            // Windows refuses to rename over an existing file.
            std::remove(file.c_str());
            if (std::rename(tmp.c_str(), file.c_str()) != 0) {
                if (err) *err = "cannot replace " + file;
                return false;
            }
        }
        return true;
    }
}
