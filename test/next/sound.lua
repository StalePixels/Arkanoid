-- The harness's probe of sound.py: writes every sample of an effect, in order, and
-- each change of the speaker in a tune, with its time. It makes no sound.
--   ARKANOID_OUT the file    ARKANOID_EFFECT "TIME ADDRESS"
PINESY = ...
assert(loadfile(os.getenv("ARKANOID_PROBE_PATH")))(PINESY)
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local out = assert(io.open(os.getenv("ARKANOID_OUT"), "w"))
local at, effect = (os.getenv("ARKANOID_EFFECT") or "999 0"):match("([%d.]+) (%d+)")
at, effect = tonumber(at), tonumber(effect)
SOUND = {}
SOUND.start = emu.add_machine_frame_notifier(function()
    if SOUND.on or m.time:as_double() < 9 then return end
    SOUND.on = true
    SOUND.wave = mem:install_write_tap(AT.wave, AT.wave + 1023, "wave", function(_, v) out:write(v, "\n") end)
    -- tune_play writes note_time before each note
    local level = 0
    SOUND.note = mem:install_write_tap(AT.note_time, AT.note_time, "note", function(_, v)
        out:write(string.format("NOTE %.8f %d %d\n", m.time:as_double(), mem:read_u8(AT.note_a), mem:read_u8(AT.note_b)))
    end)
    SOUND.speaker = m.devices[":maincpu"].spaces["io"]:install_write_tap(0, 0xffff, "speaker", function(a, v)
        if a & 1 == 0 and v >> 4 & 1 ~= level then
            level = v >> 4 & 1
            out:write(string.format("S %d %.8f\n", level, m.time:as_double()))
        end
    end)
    SOUND.given = mem:install_write_tap(AT.elapsed, AT.elapsed, "given", function()
        if m.time:as_double() >= at and not SOUND.done then
            SOUND.done = true
            mem:write_u8(AT.sound_at, effect & 255); mem:write_u8(AT.sound_at + 1, effect >> 8)
            out:write("EFFECT\n")
        end
    end)
end)
SOUND.stop = emu.add_machine_stop_notifier(function() out:close() end)
