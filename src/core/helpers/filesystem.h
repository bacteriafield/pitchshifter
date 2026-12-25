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

#ifndef FILESYSTEM_H
#define FILESYSTEM_H

// Dirctories
#define LOCAL_DATA_PATH             "data/"
#define CACHE                       "cache/"
#define DEMOS                       "demo_songs/"
#define DOC                         "doc/"
#define PITCHSHIFTER_KITS           "pitch_kits/"
#define PITCHSHIFTER_MAPS           "pitch_maps/"
#define I18N                        "i18n/"
#define IMG                         "img/"
#define PATTERNS                    "patterns/"
#define PLAYLISTS                   "playlists/"
//#define PLUGINS                     "plugins/"
#define REPOSITORIES                "repositories/"
#define SCRIPTS                     "scripts/"
#define SONGS                       "songs/"
#define TMP                         "pitchshifter/"
#define XSD                         "xsd/"

// Files
#define CONFIG_FILE                 "config.xml"
#define SYS_CONFIG_FILE             "pitchshifter.default.conf"
#define DEFAULT_PRESET_FILE         "default_preset.wav"

#define USER_PRESETS_FILE           "presets.txt"

#define AUTOSAVE                    "autosave"

#define UNTITLED_SONG               "untitled song"

// Audio formats a recording can be saved in (see audio/audio_file.cpp)
#define AUDIO_EXT_WAV               ".wav"
#define AUDIO_EXT_AIFF              ".aiff"

// Where recordings go, under the directory the program runs from
#define RECORDINGS_PATH             LOCAL_DATA_PATH SONGS



#endif // FILESYSTEM_H
