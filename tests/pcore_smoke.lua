--
-- End-to-end check of the pcore Lua module: parameters, presets, save and load.
-- ctest runs it (see src/gui/CMakeLists.txt); by hand:
--
--   PITCHSHIFTER_DATA=. lua tests/pcore_smoke.lua build/lib --scratch     (from an empty directory)
--
-- It opens the audio device when there is one, and passes without it.
-- It saves presets.txt in the current directory, so it refuses to run where
-- one already exists unless --scratch says that directory is disposable.
--

local moddir = assert(arg[1], "usage: lua pcore_smoke.lua <directory with pcore.so> [--scratch]")
package.cpath = moddir .. "/?.so;" .. moddir .. "/?.dll;" .. package.cpath

assert(os.getenv("PITCHSHIFTER_DATA") == ".", "run with PITCHSHIFTER_DATA=. or this would write to your own presets")
if arg[2] == "--scratch" then
    os.remove("presets.txt")
elseif io.open("presets.txt") then
    error("presets.txt exists here and this test would overwrite it; run it from an empty directory")
end

local p = require "pcore"

local function check(cond, msg)
    if not cond then error("FAIL: " .. msg, 2) end
    print("ok  " .. msg)
end

check(not pcall(p.set, "comp.on", 1), "set before open is an error")
check(#p.voices() == 12 and p.voices()[5] == "Monster", "12 voices, #5 = Monster")
check(#p.effects() == 12 and p.effects()[12] == "Whammy", "12 effects, #12 = Whammy")
check(#p.delays() == 2 and p.delays()[2] == "Analog", "2 delay types")
check(#p.reverbs() == 8 and p.reverbs()[2] == "Plate", "8 reverb types")
check(p.pedal_targets()[1] == "Off" and p.pedal_targets()[2] == "Volume", "pedal targets")

local audioOk, audioErr = p.open{ rate = 48000, block = 512, inputs = 1, outputs = 2 }
print("    audio: " .. (audioOk and "running" or ("not available (" .. tostring(audioErr) .. ")")))
check(not pcall(p.open, {}), "second open is an error")

check(p.set("delay.time_ms", 275) == true, "set a known path")
check(p.get("delay.time_ms") == 275, "get returns what was set")
check(p.set("bogus.x", 1) == false, "unknown path rejected")
check(p.get("reverb.mix") == nil, "never-set path is nil")

local list = p.presets()
check(#list == 11 and list[1].name == "Vocal Delay" and list[1].user == false, "11 factory presets listed")
check(p.load(4) == true, "load preset 4")
local v = p.values()
check(v["voice.on"] == 1 and v["voice.type"] == 2, "Grunge Vocal: voice on, type Grunge")
check(v["delay.time_ms"] == 350, "load resets delay.time_ms to its default")
check(p.load(99) == false and p.load(0) == false, "out-of-range load rejected")

local saved, saveErr, index = p.save("Smoke Test")
check(saved == true and index == 12, "save goes to user slot 12 (" .. tostring(saveErr) .. ")")
local after = p.presets()
check(#after == 12 and after[12].user and after[12].name == "Smoke Test", "saved preset listed as user")
local fh = assert(io.open("presets.txt"))
local body = fh:read("a")
fh:close()
check(body:find("[Smoke Test]", 1, true) ~= nil, "presets.txt written")
check(p.load(12) and p.get("voice.type") == 2, "user preset loads back")

local devices, input, output = p.devices()
check(type(devices) == "table" and (not audioOk or (input and output)), #devices .. " audio devices listed")
for _, d in ipairs(devices) do
    assert(d.id and d.name and d.api and d.inputs and d.outputs, "a device is missing a field")
end
local picked, pickErr, running = p.select(9999, -1)
check(picked == false and #pickErr > 0, "a device that doesn't exist is refused (" .. tostring(pickErr) .. ")")
check(running == audioOk, "and the audio carries on as it was")

local formats = p.formats()
check(#formats == 5 and formats[1] == "WAV 24-bit", "5 recording formats, #1 = WAV 24-bit")
check(p.recording() == nil and not pcall(p.stop_recording), "nothing to stop when not recording")
check(not pcall(p.record, 99), "unknown format is an error")
local path, recErr = p.record(1)
if audioOk then
    check(path and p.recording(), "recording starts (" .. tostring(recErr) .. ")")
    check(p.select(input, output), "changing devices keeps the recording going")
    local saved, stopErr = p.stop_recording()
    check(saved == path and not stopErr and p.recording() == nil, "recording stops")
    os.remove(path)
else
    check(path == nil and #recErr > 0, "no recording without audio (" .. recErr .. ")")
end

check(p.set("voice.type", 4) and p.get("voice.drive") == 10, "picking a voice shows that voice's drive")
check(p.pedal(0.5) and p.get("out.level") == 0, "the pedal moves without touching the preset")

p.close()
check(not pcall(p.get, "comp.on"), "calls after close are errors")

os.remove("presets.txt")
print("pcore smoke OK")
