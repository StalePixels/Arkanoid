-- The harness's probe of lockstep.py: gives the program on the Next the keys and
-- the chance of a log, and writes the state of the rules at each pass.
--   ARKANOID_LOG   the log of test/rules/run.py     ARKANOID_OUT  the file to write
PINESY = ...
assert(loadfile(os.getenv("ARKANOID_PROBE_PATH")))(PINESY)
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local keys, chances = {}, {}
for l in io.lines(os.getenv("ARKANOID_LOG")) do
    local c = l:sub(1, 1)
    if c == "K" then keys[#keys + 1] = tonumber(l:sub(3))
    elseif c == "R" then chances[#chances + 1] = tonumber(l:sub(3)) end
end
local out = assert(io.open(os.getenv("ARKANOID_OUT"), "w"))
-- name, first byte, bytes. test/rules/host.c has the same list in show().
local STATE = { { "bat_x", 0, 1 }, { "bat_wide", 0, 1 }, { "power", 0, 1 }, { "speed", 0, 1 }, { "clock_life", 0, 2 }, { "lives", 0, 1 },
    { "blocks_left", 0, 1 }, { "score", 0, 5 }, { "balls", 0, 18 }, { "aliens", 0, 8 }, { "aliens", 12, 8 }, { "aliens", 24, 8 }, { "capsule", 0, 4 },
    { "shot", 0, 3 }, { "grid", 0, 165 } }
local n, nchance, armed = 0, 0, false
STEP = {}
STEP.start = emu.add_machine_frame_notifier(function()
    if STEP.on or m.time:as_double() < 9 then return end
    STEP.on = true
    -- main.c sets elapsed before each pass, and a pass starts with the keys
    STEP.ready = mem:install_write_tap(AT.elapsed, AT.elapsed, "ready", function() armed = true end)
    STEP.keys = mem:install_write_tap(AT.keys, AT.keys, "keys", function()
        if not armed then return end
        armed = false
        local t = {}
        for i, s in ipairs(STATE) do
            for o = s[2], s[2] + s[3] - 1 do t[#t + 1] = string.format("%02x", mem:read_u8(AT[s[1]] + o)) end
        end
        out:write(string.format("N %d %.6f %s\n", n, m.time:as_double(), table.concat(t)))
        n = n + 1
        return #keys > 0 and keys[(n - 1) % #keys + 1] or 0
    end)
    STEP.chance = mem:install_write_tap(AT.refresh, AT.refresh, "chance", function()
        nchance = nchance + 1
        return #chances > 0 and chances[(nchance - 1) % #chances + 1] or 0
    end)
end)
STEP.stop = emu.add_machine_stop_notifier(function() out:close() end)
