//
// Do several effects really run together in one preset? Renders offline through
// the same VocalChain the program uses: all seven blocks at once must stay
// finite and audible, each block must change the sound, every one of the twelve
// effects must work in the mix, and a saved preset must render identically.
//

#include "core/audio/vocal_chain.h"

#include <clocale>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace PCore;

static std::vector<float> render(const Preset& p) {
    VocalChain chain(48000);
    chain.prepare(48000, 512, 1, 1);
    chain.loadPreset(p);

    std::vector<float> out, in(512), o(512);
    size_t n = 0;
    for (int b = 0; b < 400; ++b) {
        for (int i = 0; i < 512; ++i, ++n) {
            // Bursts over a low floor, so the gate and compressor have work to do.
            const float level = (n / 24000) % 2 == 0 ? 0.5f : 0.0003f;
            in[i] = level * static_cast<float>(std::sin(2.0 * 3.14159265358979 * 220.0 * n / 48000.0));
        }
        const float* ip[1] = { in.data() };
        float* op[1] = { o.data() };
        chain.process(ip, op, 512);
        out.insert(out.end(), o.begin(), o.end());
    }
    return out;
}

static double rms(const std::vector<float>& a) {
    double s = 0;
    for (float v : a) s += v * v;
    return std::sqrt(s / a.size());
}

static double difference(const std::vector<float>& a, const std::vector<float>& b) {
    double s = 0;
    for (size_t i = 0; i < a.size(); ++i) s += (a[i] - b[i]) * (a[i] - b[i]);
    return std::sqrt(s / a.size()) / rms(a);
}

static bool sane(const std::vector<float>& a) {
    for (float v : a)
        if (!std::isfinite(v)) return false;
    return rms(a) > 1e-4;
}

static int failures = 0;

static void check(bool ok, const std::string& what) {
    std::printf("%s  %s\n", ok ? "ok" : "FAIL", what.c_str());
    if (!ok) ++failures;
}

int main() {
    const Preset mix{ "All Seven", {
        { "comp.on", 1 }, { "comp.threshold", -24 }, { "comp.ratio", 6 },
        { "voice.on", 1 }, { "voice.type", Voice::Grunge },
        { "eq.on", 1 }, { "eq.peak_db", 9 },
        { "gate.on", 1 }, { "gate.threshold", -40 },
        { "fx.on", 1 }, { "fx.type", VocalChain::FxTremolo }, { "fx.rate", 7 }, { "fx.depth", 0.9f },
        { "delay.on", 1 }, { "delay.time_ms", 250 }, { "delay.feedback", 0.4f }, { "delay.mix", 0.35f },
        { "reverb.on", 1 }, { "reverb.mix", 0.3f },
    } };

    const auto all = render(mix);
    check(sane(all), "all seven blocks: finite and audible");
    check(difference(all, render(mix)) == 0.0, "rendering is repeatable");

    for (const char* block : { "comp", "voice", "eq", "gate", "fx", "delay", "reverb" }) {
        Preset without = mix;
        without.values[std::string(block) + ".on"] = 0;
        check(difference(all, render(without)) > 0.005, std::string(block) + " changes the sound of the mix");
    }

    for (int t = 0; t < VocalChain::FxTypeCount; ++t) {
        Preset p = mix;
        p.values.erase("fx.rate");
        p.values.erase("fx.depth");
        p.values["fx.type"] = static_cast<float>(t);
        check(sane(render(p)), std::string("the mix works with ") + VocalChain::fxName(t));
    }

    std::stringstream file;
    PresetBank::write(file, { mix });
    std::vector<Preset> parsed;
    check(PresetBank::parse(file, parsed) && parsed.size() == 1, "the preset's text form parses");
    check(!parsed.empty() && difference(all, render(parsed[0])) < 0.001, "a saved preset renders the same");

    const auto gated = [](float release) {
        return render(Preset{ "Gate", { { "gate.on", 1 }, { "gate.threshold", -40 }, { "gate.release", release } } });
    };
    check(difference(gated(5), gated(1000)) > 0.0001, "the gate's RELEASE is heard");

    for (int t = 0; t < Reverb::TypeCount; ++t) {
        Preset p{ "Reverb", { { "reverb.on", 1 }, { "reverb.type", static_cast<float>(t) },
                              { "reverb.decay", 0.99f }, { "reverb.mix", 1 } } };
        const auto wet = render(p);
        Preset other = p;
        other.values["reverb.type"] = static_cast<float>((t + 1) % Reverb::TypeCount);
        float peak = 0;
        for (float v : wet) peak = std::max(peak, std::fabs(v));
        check(sane(wet) && peak < 2.0f && difference(wet, render(other)) > 0.05,
              std::string(Reverb::typeName(t)) + " reverb: stable at full decay, and its own sound");
    }

    // With no shift the pitch shifter must be a wire, or a Whammy at the heel warbles
    const auto dry = render(Preset{ "Dry", {} });
    const auto heel = render(Preset{ "Heel", { { "fx.on", 1 }, { "fx.type", VocalChain::FxWhammy }, { "fx.pedal", 0 } } });
    check(difference(dry, heel) < 0.001, "Whammy with the pedal down leaves the voice alone");

    // Where the decimal separator is a comma, presets must still read "0.35"
    bool comma = false;
    for (const char* name : { "pt_BR.UTF-8", "pt_BR.utf8", "de_DE.UTF-8", "fr_FR.UTF-8", "Portuguese_Brazil" })
        if (!comma && std::setlocale(LC_ALL, name)) comma = *std::localeconv()->decimal_point == ',';
    std::stringstream text;
    PresetBank::write(text, PresetBank::factory());
    std::vector<Preset> back;
    std::string why;
    bool same = PresetBank::parse(text, back, &why) && back.size() == PresetBank::factory().size();
    for (size_t i = 0; same && i < back.size(); ++i) same = back[i].values == PresetBank::factory()[i].values;
    check(same, std::string("presets come back exactly, ") + (comma ? "with a decimal comma " : "(no such language here) ") + why);
    std::setlocale(LC_ALL, "C");

    // The expression pedal moves what the preset assigned, and only while it plays
    {
        VocalChain chain(48000);
        chain.prepare(48000, 512, 1, 1);
        std::vector<float> in(512, 0.25f), out(512);
        const auto level = [&] {
            const float* ip[1] = { in.data() };
            float* op[1] = { out.data() };
            chain.process(ip, op, 512);
            return out.back();
        };
        chain.loadPreset(Preset{ "Pedal", {} });
        check(level() == 0.25f, "a loaded preset starts at full volume");
        const auto before = chain.snapshot("x").values;
        chain.setPedal(0);
        check(level() == 0.0f, "the pedal is a volume pedal out of the box");
        check(chain.snapshot("x").values == before,
              "moving it does not change the preset");
        chain.set("expr.p1", 2);   // Input Gain, -24 .. 24 dB
        check(level() == 0.25f, "a reassigned slot gives the volume back");
        chain.set("expr.min1", 0.5f);
        chain.setPedal(0);
        check(std::fabs(level() - 0.25f) < 1e-4f, "MIN is where the heel ends: 0 dB");
        chain.setPedal(1);
        check(level() > 3.0f, "MAX is where the toe ends: +24 dB");
        chain.loadPreset(Preset{ "Pedal", {} });
        check(level() == 0.25f, "another preset starts clean");
    }

#if !defined(_WIN32)
    // User presets live in the documents folder; ones saved by older versions still load
    {
        namespace fs = std::filesystem;
        const fs::path home = fs::absolute("mix_check_home");
        fs::remove_all(home);
        for (const char* name : { "PITCHSHIFTER_DATA", "XDG_CONFIG_HOME", "XDG_DATA_HOME" }) unsetenv(name);
        setenv("HOME", home.c_str(), 1);
        check(PresetBank::userFile() == (home / "Documents/pitchshifter/presets/presets.txt").string(),
              "user presets go to the documents folder");
#if defined(__APPLE__)
        const fs::path old = home / "Library/Application Support/PitchShifter";
#else
        const fs::path old = home / ".local/share/pitchshifter";
        fs::create_directories(home / ".config");
        std::ofstream(home / ".config/user-dirs.dirs") << "# comment\nXDG_DOCUMENTS_DIR=\"$HOME/Documentos\"\n";
        check(PresetBank::userFile() == (home / "Documentos/pitchshifter/presets/presets.txt").string(),
              "whatever its name is in the user's language");
#endif
        fs::create_directories(old);
        std::ofstream(old / "presets.txt") << "[Old]\ndelay.on=1\n";
        PresetBank bank, again;
        check(bank.loadUser() && bank.user().size() == 1 && bank.user()[0].name == "Old", "presets from older versions load");
        check(bank.store(Preset{ "New", {} }) && bank.saveUser() && fs::exists(PresetBank::userFile())
              && again.loadUser() && again.user().size() == 2, "and are saved to the new folder");
        fs::remove_all(home);
    }
#endif

    std::printf(failures ? "mix check FAILED (%d)\n" : "mix check OK\n", failures);
    return failures != 0;
}
