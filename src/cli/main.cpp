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

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "core/audio/audio_engine.h"
#include "core/audio/preset.h"
#include "core/audio/effects/voice.h"
#include "io/device_manager.h"
#include "io/port_audio_driver.h"

extern "C" {
    #include "core/logger.h"
}

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <process.h>
#include <windows.h>
#else
#include <csignal>
#include <sys/wait.h>
#include <unistd.h>
#endif

// Factory presets first, then user presets: the numbering the commands use.
static std::vector<const PCore::Preset*> allPresets(const PCore::PresetBank& bank) {
    std::vector<const PCore::Preset*> list;
    for (const PCore::Preset& p : PCore::PresetBank::factory()) list.push_back(&p);
    for (const PCore::Preset& p : bank.user()) list.push_back(&p);
    return list;
}

static void printPresets(const PCore::PresetBank& bank) {
    std::cout << "\nPresets:\n";
    const size_t factoryCount = PCore::PresetBank::factory().size();
    const auto list = allPresets(bank);
    for (size_t i = 0; i < list.size(); ++i) {
        std::cout << "  " << (i < 10 ? " " : "") << i << "  " << list[i]->name
                  << (i < factoryCount ? "" : "   (user)") << "\n";
    }
}

static void printHelp() {
    std::cout <<
        "\nCommands:\n"
        "  <n>                 load preset n\n"
        "  list                list presets\n"
        "  voices              list voice characters\n"
        "  fx                  list effect types\n"
        "  set <path> <value>  e.g. set voice.type 4, set delay.time_ms 250\n"
        "  pedal <0..1>        move the expression pedal, 0 heel, 1 toe\n"
        "  save <name>         save the current settings as a user preset\n"
        "  devices             list audio interfaces, * marks the ones in use\n"
        "  input <id>          take the input from that interface, or 'default'\n"
        "  output <id>         play through that interface, or 'default'\n"
        "  formats             list recording formats\n"
        "  record [format]     record the output to a file, e.g. record aiff\n"
        "  stop                finish the recording\n"
        "  help                this text\n"
        "  quit                stop\n\n";
}

static void printDevices(const IO::AudioDriver& drv) {
    const auto devices = drv.listDevices();
    if (devices.empty()) std::cout << "  no audio devices\n";
    for (const IO::DeviceInfo& d : devices) {
        std::cout << "  " << (d.id < 10 ? " " : "") << d.id << "  " << d.name << "  [" << d.apiName << "]";
        if (d.maxInputChannels > 0)
            std::cout << "  in: " << d.maxInputChannels << (d.id == drv.inputDeviceId() ? "*" : "");
        if (d.maxOutputChannels > 0)
            std::cout << "  out: " << d.maxOutputChannels << (d.id == drv.outputDeviceId() ? "*" : "");
        std::cout << "\n";
    }
}

// "default" is -1. False if it is neither that nor a device number.
static bool parseDevice(const std::string& s, int& id) {
    if (s == "default") { id = -1; return true; }
    if (s.empty() || s.size() > 4 || !std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c); }))
        return false;
    id = std::stoi(s);
    return true;
}

static void stopRecording(PCore::Recorder& rec) {
    std::string err;
    const bool ok = rec.stop(&err);
    if (!ok) std::cout << "recording stopped: " << err << "\n";
    std::cout << "saved " << rec.seconds() << "s to " << rec.path() << "\n";
    if (rec.droppedFrames() > 0)
        std::cout << "warning: the disk fell behind, " << rec.droppedFrames() << " frames are missing\n";
}

// Runs the front panel until its window closes: the QML one, or the Lua one where
// there is no Qt. False if neither could start.
static bool openPanel(char** argv) {
#ifdef _WIN32
    (void)argv;

    // No launcher script here: a private Lua and every DLL the panel needs sit beside this exe.
    char path[MAX_PATH];
    const DWORD n = GetModuleFileNameA(nullptr, path, MAX_PATH);
    if (n == 0 || n == MAX_PATH) return false;
    std::string dir(path, n);
    dir.erase(dir.rfind('\\'));

    if (_spawnl(_P_WAIT, (dir + "\\pitchshifter-qml.exe").c_str(), "pitchshifter-qml", nullptr) == 0) return true;

    _putenv_s("LUA_CPATH", (dir + "\\?.dll").c_str());
    const std::string lua = dir + "\\pitchshifter-lua.exe";
    const std::string script = "\"" + dir + "\\..\\share\\pitchshifter\\main.lua\"";
    return _spawnl(_P_WAIT, lua.c_str(), "pitchshifter-lua", script.c_str(), nullptr) == 0;
#else
    // Beside this binary
    const std::string self(argv[0]);
    const size_t slash = self.rfind('/');
    const std::string dir = slash == std::string::npos ? "" : self.substr(0, slash + 1);

    for (const char* name : { "pitchshifter-qml", "pitchshifter-gui" }) {
        const std::string program = dir + name;
        const pid_t pid = fork();
        if (pid < 0) return false;
        if (pid == 0) {
            execvp(program.c_str(), argv);
            _exit(127);
        }

        int status = 0;
        waitpid(pid, &status, 0);
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) return true;
        // Qt aborts when there is no display; anything else that kills a panel ends the program
        if (WIFSIGNALED(status) && WTERMSIG(status) != SIGABRT) return true;
    }
    return false;
#endif
}

int main(int argc, char** argv) {
    // The front panel is the program; --cli, or a panel that can't start, gets the prompt.
    if (!(argc > 1 && std::string(argv[1]) == "--cli") && openPanel(argv)) return 0;

    Logger* logger = logger_create("pitchshifter.log", true, true, true);
    logger_set_bitmask(Error | Warning | Info | Debug);

    IO::StreamConfig cfg;
    cfg.sampleRate = 48000;
    cfg.framesPerBlock = 512;
    cfg.inputChannels = 1;
    cfg.outputChannels = 2;

    std::unique_ptr<IO::AudioDriver> drv = std::make_unique<IO::PortAudioDriver>();
    PCore::AudioEngine engine(cfg.sampleRate, cfg.framesPerBlock, cfg.inputChannels, cfg.outputChannels);

    std::string err;
    if (!drv->initialize(cfg, &PCore::AudioEngine::driverCallback, &engine, &err)) {
        logger_log(logger, Error, "Main", "Init", err.c_str());
        std::cerr << "audio init failed: " << err << "\n";
    } else if (!drv->start(&err)) {
        logger_log(logger, Error, "Main", "Start", err.c_str());
        std::cerr << "audio start failed: " << err << "\n";
        drv->stop();
    }
    // Not the end: another interface may work
    if (!drv->running()) std::cerr << "pick another interface with 'devices', 'input' and 'output'\n";

    PCore::PresetBank bank;
    std::string loadErr;
    if (!bank.loadUser(&loadErr)) {
        logger_log(logger, Error, "Main", "Presets", loadErr.c_str());
        std::cerr << "user presets not loaded: " << loadErr << "\n";
    }

    engine.chain().loadPreset(PCore::PresetBank::factory().front());

    char buf[160];
    snprintf(buf, sizeof(buf), "in=%.1fms out=%.1fms", drv->inputLatencySec() * 1000.0,
             drv->outputLatencySec() * 1000.0);
    if (drv->running()) std::cout << "running, round trip " << buf << "\n";
    std::cout << "preset 0: " << PCore::PresetBank::factory().front().name << "\n";
    printPresets(bank);
    printHelp();

    int inputId = cfg.inputDeviceId, outputId = cfg.outputDeviceId;
    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::string cmd;
        in >> cmd;

        if (cmd.empty()) continue;
        if (cmd == "quit" || cmd == "q") break;

        // With no audio callback nobody empties the chain's queue of changes
        if (!drv->running()) engine.chain().process(nullptr, nullptr, 0);

        if (cmd == "help") { printHelp(); continue; }
        if (cmd == "list") { printPresets(bank); continue; }

        if (cmd == "voices") {
            for (int i = 0; i < PCore::Voice::TypeCount; ++i)
                std::cout << "  " << i << "  " << PCore::Voice::typeName(i) << "\n";
            continue;
        }

        if (cmd == "fx") {
            for (int i = 0; i < PCore::VocalChain::FxTypeCount; ++i)
                std::cout << "  " << i << "  " << PCore::VocalChain::fxName(i) << "\n";
            continue;
        }

        if (cmd == "set") {
            std::string path;
            float value = 0.0f;
            if (!(in >> path >> value)) { std::cout << "usage: set <path> <value>\n"; continue; }
            if (!engine.chain().set(path, value)) {
                std::cout << "unknown parameter '" << path << "'\n";
                continue;
            }
            std::cout << path << " = " << value << "\n";
            continue;
        }

        if (cmd == "pedal") {
            float position = 0.0f;
            if (!(in >> position)) { std::cout << "usage: pedal <0..1>\n"; continue; }
            engine.chain().setPedal(position);
            continue;
        }

        if (cmd == "save") {
            std::string name;
            std::getline(in >> std::ws, name);
            if (name.empty()) { std::cout << "usage: save <name>\n"; continue; }

            std::string saveErr;
            if (bank.store(engine.chain().snapshot(name), &saveErr) && bank.saveUser(&saveErr))
                std::cout << "saved '" << name << "'\n";
            else
                std::cout << saveErr << "\n";
            continue;
        }

        if (cmd == "devices") { printDevices(*drv); continue; }

        if (cmd == "input" || cmd == "output") {
            std::string arg;
            int id = -1;
            in >> arg;
            if (!parseDevice(arg, id)) { std::cout << "usage: " << cmd << " <id>|default\n"; continue; }

            (cmd == "input" ? inputId : outputId) = id;
            std::string devErr;
            if (drv->selectDevices(inputId, outputId, &devErr)) {
                std::cout << "input " << drv->inputDeviceId() << ", output " << drv->outputDeviceId() << "\n";
                continue;
            }
            std::cout << "can't use that: " << devErr << "\n";
            // Still on the old devices? Then those are the choice again. With no audio
            // at all, keep it: the other device may be the one that has to change.
            if (drv->running()) {
                inputId = drv->inputDeviceId();
                outputId = drv->outputDeviceId();
            }
            continue;
        }

        if (cmd == "formats") {
            for (const PCore::AudioFormat& f : PCore::audioFormats())
                std::cout << "  " << f.id << "\t" << f.name << "\n";
            continue;
        }

        if (cmd == "record") {
            std::string id;
            if (!(in >> id)) id = PCore::audioFormats().front().id;
            const PCore::AudioFormat* format = PCore::findAudioFormat(id);
            if (!format) { std::cout << "unknown format '" << id << "' -- try 'formats'\n"; continue; }
            if (!drv->running()) { std::cout << "the audio is not running\n"; continue; }

            std::string recErr;
            if (engine.startRecording(*format, &recErr))
                std::cout << "recording to " << engine.recorder().path() << "\n";
            else
                std::cout << "can't record: " << recErr << "\n";
            continue;
        }

        if (cmd == "stop") {
            if (engine.recorder().recording()) stopRecording(engine.recorder());
            else std::cout << "not recording\n";
            continue;
        }

        // Otherwise: a preset number
        try {
            const size_t n = static_cast<size_t>(std::stoul(cmd));
            const auto list = allPresets(bank);
            if (n >= list.size()) { std::cout << "no preset " << n << "\n"; continue; }
            engine.chain().loadPreset(*list[n]);
            std::cout << "preset " << n << ": " << list[n]->name << "\n";
        } catch (const std::exception&) {
            std::cout << "unknown command '" << cmd << "' -- try 'help'\n";
        }
    }

    const bool ran = drv->running();
    if (engine.recorder().recording()) stopRecording(engine.recorder());
    drv->stop();
    drv->shutdown();
    logger_destroy(logger);
    return ran ? 0 : -1;
}
