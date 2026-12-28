-- The harness's probe of frames.py: when each picture of play is ready, and when it
-- is drawn, in seconds from its frame interrupt.
--   ARKANOID_OUT   the file to write
--   ARKANOID_WORST 1 holds the busiest scene that the rules allow
PINESY = ...
assert(loadfile(os.getenv("ARKANOID_PROBE_PATH")))(PINESY)
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local out = assert(io.open(os.getenv("ARKANOID_OUT"), "w"))
local worst = os.getenv("ARKANOID_WORST") == "1"
local function now() return m.time:as_double() end
local tick, drawn, ready, pictures, missed, lost, play, last = 0, nil, nil, 0, 0, 0, false, 0
local function r8(name, o) return mem:read_u8(AT[name] + (o or 0)) end
local function w8(name, o, v) mem:write_u8(AT[name] + o, v) end

-- Three balls, three aliens, and a capsule or a shot
local function hold()
    local c = r8("clock_life")
    for n = 0, 2 do
        local b = n * 6
        if r8("balls", b + 5) ~= 1 or r8("balls", b + 3) > 165 then
            for o, v in ipairs { 0, 30 + 40 * n, 0, 110 + 8 * n, (c + n * 5) % 5, 1 } do w8("balls", b + o - 1, v) end
        end
        if r8("aliens", n * 12 + 4) ~= 2 then
            for o, v in ipairs { 40 + 50 * n, 0, 130, 0, 2, 0, 0, 0 } do w8("aliens", n * 12 + o - 1, v) end
        end
    end
    if r8("capsule") == 0 and r8("shot") == 0 then
        for o, v in ipairs { 1, 72, 100, c % 7 } do w8("capsule", o - 1, v) end
        w8("power", 0, 1); w8("bat_look", 0, 1)
    end
    if r8("lives") < 5 then w8("lives", 0, 5) end
end
TIME = {}
TIME.start = emu.add_machine_frame_notifier(function()
    if TIME.on or now() < 9 then return end
    TIME.on = true
    TIME.ready = mem:install_write_tap(AT.sprites_ready, AT.sprites_ready, "ready", function(_, v) if v == 1 then ready = now() end end)
    -- main.c writes elapsed after each picture
    TIME.drawn = mem:install_write_tap(AT.elapsed, AT.elapsed, "drawn", function() drawn = now(); last = now() end)
    TIME.lives = mem:install_write_tap(AT.lives, AT.lives, "lives", function(_, v) if v + 1 == r8("lives") then lost = lost + 1 end end)
    TIME.tick = mem:install_write_tap(AT.ticks, AT.ticks, "tick", function()
        local t = now()
        play = t - last < 0.045
        if play then
            if ready then
                pictures = pictures + 1
                out:write(string.format("F %.0f %.0f\n", drawn and drawn > tick and (drawn - tick) / 64e-6 or 0, (ready - tick) / 64e-6))
            else
                missed = missed + 1
                out:write(string.format("MISS %.4f drawn %.0f lights %d\n", t, drawn and (drawn - tick) / 64e-6 or -1, r8("lights_on")))
            end
            if worst and ready then hold() end
        end
        tick, ready, drawn = t, nil, nil
    end)
end)
TIME.stop = emu.add_machine_stop_notifier(function()
    out:write(string.format("END %d %d %d\n", pictures, missed, lost)); out:close()
end)
