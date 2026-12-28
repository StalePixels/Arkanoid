-- The harness's probe of view.py: probe.lua, and then the state, sprite memory and
-- Layer 2 of some pictures of play.
--   ARKANOID_LOOK   the folder for them     ARKANOID_EVERY  pictures between two
PINESY = ...
assert(loadfile(os.getenv("ARKANOID_PROBE_PATH")))(PINESY)
local mem = manager.machine.devices[":maincpu"].spaces["program"]
local folder, every = os.getenv("ARKANOID_LOOK"), tonumber(os.getenv("ARKANOID_EVERY"))
local STATE = { { "balls", 18 }, { "aliens", 36 }, { "grid", 165 }, { "light", 165 }, { "score", 6 }, { "best", 6 }, { "level", 7 },
    { "bat_x", 1 }, { "bat_wide", 1 }, { "bat_look", 1 }, { "power", 1 }, { "shot", 4 }, { "capsule", 4 }, { "lives", 1 },
    { "round_no", 1 }, { "door", 1 }, { "door_open", 1 }, { "doh", 1 }, { "doh_mouth", 1 }, { "clock_life", 2 } }
local function hex(a, n)
    local t = {}
    for i = 0, n - 1 do t[#t + 1] = string.format("%02x", mem:read_u8(a + i)) end
    return table.concat(t)
end
local function item(name) return emu.item(manager.machine.devices[":sprites"].items["0/:sprites:" .. name]) end
local saved, taken, wait = nil, 0, 0
LOOK = {}
LOOK.start = emu.add_machine_frame_notifier(function()
    if LOOK.on or manager.machine.time:as_double() < 9 then return end
    LOOK.on = true
    -- A pass of play writes elapsed after each picture. view_bat, for a bat alone,
    -- does not.
    LOOK.pass = mem:install_write_tap(AT.elapsed, AT.elapsed, "pass", function() LOOK.play = true end)
    LOOK.ready = mem:install_write_tap(AT.sprites_ready, AT.sprites_ready, "ready", function(_, v)
        if v ~= 1 then return end
        if saved and saved.sprites then
            local f = io.open(string.format("%s/%03d.txt", folder, taken), "w")
            f:write(saved.state, "\n", saved.sprites, "\n"); f:close()
            f = io.open(string.format("%s/%03d.bin", folder, taken), "wb")
            for _, b in ipairs { 9, 12 } do f:write(PINESY.ram_read(0x40000 + b * 0x4000, 0xC000)) end
            f:close()
            taken, saved, wait = taken + 1, nil, 0
        end
        wait = wait + 1
        if not saved and wait > every and mem:read_u8(AT.elapsed) == 0 and mem:read_u8(AT.balls + 5) == 1 and LOOK.play then
            local t = {}
            for i, s in ipairs(STATE) do t[i] = hex(AT[s[1]], s[2]) end
            saved = { state = table.concat(t, " ") }
        end
        LOOK.play = false
    end)
    LOOK.tick = mem:install_write_tap(AT.ticks, AT.ticks, "tick", function()
        if not saved or saved.sprites then return end
        local a, p, t = item("attr_ram"), item("pattern_ram"), {}
        for i = 0, a.count - 1 do t[#t + 1] = string.format("%02x", a:read(i)) end
        t[#t + 1] = " "
        for i = 0, p.count - 1 do t[#t + 1] = string.format("%02x", p:read(i)) end
        saved.sprites = table.concat(t)
    end)
end)
