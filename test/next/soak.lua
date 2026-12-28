-- The harness's probe of soak.py: probe.lua, and the time of each pass and picture
-- that comes late.
--   ARKANOID_OUT   the file to write
PINESY = ...
assert(loadfile(os.getenv("ARKANOID_PROBE_PATH")))(PINESY)
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local out = assert(io.open(os.getenv("ARKANOID_OUT"), "w"))
local passes, last, longest, rounds = 0, 0, 0, {}
SOAK = {}
SOAK.start = emu.add_machine_frame_notifier(function()
    local now = m.time:as_double()
    if SOAK.on then
        -- the longest scene with no pass is the title and the story
        if last > 0 and now - last > longest then longest = now - last end
        return
    end
    if now < 9 then return end
    SOAK.on = true
    SOAK.pass = mem:install_write_tap(AT.elapsed, AT.elapsed, "pass", function()
        passes, last = passes + 1, m.time:as_double()
        rounds[mem:read_u8(AT.round_no)] = true
        if mem:read_u8(AT.lives) < 3 then mem:write_u8(AT.lives, 5) end      -- the game goes on
    end)
end)
SOAK.stop = emu.add_machine_stop_notifier(function()
    local t = {}
    for r = 1, 33 do if rounds[r] then t[#t + 1] = r end end
    out:write(string.format("%d %.2f %s\n", passes, longest, table.concat(t, ",")))
    out:close()
end)
