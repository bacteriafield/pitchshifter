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

#include "user_folder.h"
#include "filesystem.h"

#include <cstdlib>
#include <fstream>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#endif

namespace fs = std::filesystem;

namespace PCore {

    std::string environment(const char* name) {
        const char* v = std::getenv(name);
        return v ? v : "";
    }

    static fs::path documentsFolder() {
#if defined(_WIN32)
        // Asked of the system, because OneDrive moves it out of the profile
        wchar_t found[MAX_PATH];
        if (SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, SHGFP_TYPE_CURRENT, found) == S_OK) return found;
        return environment("USERPROFILE");
#else
        const fs::path home = environment("HOME");
#if !defined(__APPLE__)
        // The desktop translates the folder's name and writes it down here, as
        // XDG_DOCUMENTS_DIR="$HOME/Documentos" or with an absolute path
        const std::string config = environment("XDG_CONFIG_HOME");
        std::ifstream dirs((config.empty() ? home / ".config" : fs::path(config)) / "user-dirs.dirs");
        const std::string key = "XDG_DOCUMENTS_DIR=\"";
        for (std::string line; std::getline(dirs, line);) {
            const size_t end = line.rfind('"');
            if (line.compare(0, key.size(), key) != 0 || end < key.size()) continue;
            const std::string value = line.substr(key.size(), end - key.size());
            if (value.compare(0, 6, "$HOME/") == 0 && value.size() > 6) return home / value.substr(6);
            if (!value.empty() && value[0] == '/') return value;
        }
#endif
        return home / "Documents";
#endif
    }

    fs::path userFolder() {
        if (const std::string chosen = environment("PITCHSHIFTER_DATA"); !chosen.empty()) return chosen;
        return documentsFolder() / USER_FOLDER;
    }
}
