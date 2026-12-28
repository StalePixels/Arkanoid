-- Runs the original in a 48K Spectrum in MAME, from the bytes of the tape, and
-- writes its state at the start of each pass. test/rules/run.py starts it.
--   ARKANOID_TAP     the tape          ARKANOID_LOG    the file to write
--   ARKANOID_LIST    what to do: lines "round N", "seed N" (of the player and of
--                    chance), "passes N", "miss N" (the player lets one ball in N
--                    go), "poke PASS ADDRESS VALUE", and "laser N": the bat gets
--                    the laser each N passes, when it has nothing and nothing falls
-- Two things of the original are different: what it reads as LD A,R comes from
-- the seed, and so do its keys. There is no menu and no music.
local out = assert(io.open(os.getenv("ARKANOID_LOG"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local f = assert(io.open(os.getenv("ARKANOID_TAP"), "rb"))
local tape = f:read("a"); f:close()
local BLOCKS = { { 2067, 0x4000, 6912 }, { 8983, 0x88B8, 8000 }, { 17001, 0xA7E4, 20080 }, { 37115, 0x61D7, 9000 }, { 46119, 0x84FF, 961 },
    { 275, 0xF916, 1770 } }
BLOCKS = { BLOCKS[6], BLOCKS[1], BLOCKS[2], BLOCKS[3], BLOCKS[4], BLOCKS[5] }

local round, seed, miss, laser, PASSES, pokes = 1, 1, 0, 0, 3000, {}
for l in io.lines(os.getenv("ARKANOID_LIST")) do
    local w, r = l:match("^(%a+)%s*(.*)")
    local a = {}
    for n in (r or ""):gmatch("%S+") do a[#a + 1] = tonumber(n) end
    if w == "round" then round = a[1]
    elseif w == "seed" then seed = a[1]
    elseif w == "miss" then miss = a[1]
    elseif w == "laser" then laser = a[1]
    elseif w == "passes" then PASSES = a[1]
    elseif w == "poke" then pokes[a[1]] = pokes[a[1]] or {}; table.insert(pokes[a[1]], { a[2], a[3] }) end
end

local function r8(a) return mem:read_u8(a) end
local function put(a, ...) for i, v in ipairs { ... } do mem:write_u8(a + i - 1, v) end end
local function hex(a, n)
    local t = {}
    for i = a, a + n - 1 do t[#t + 1] = string.format("%02x", r8(i)) end
    return table.concat(t)
end
local function rnd() seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed >> 16 end

-- run.py has the names of these
local FIELDS = { 0x94b8, 0x94ba, 0x94c0, 0x94c1, 0x94c2, 0x94c4, 0x94c5, 0x94db, 0x94dc, 0x94dd, 0x94de, 0x94ee, 0x94ef, 0x94f0, 0x94f3,
    0x955a, 0x955b, 0x955c, 0x955d, 0x955e, 0x95f2, 0x95f5, 0x95f6, 0x95f7, 0x95f8, 0x95f9, 0x9590, 0x9591, 0x9f02, 0x9f03, 0x9ede, 0x9f79,
    0x94e5, 0x94e6, 0x94e7, 0x94ed, 0x94e1, 0x94e2, 0x94df }

local pass, last_y, wander, skip = 0, 0, 0, false
local function player()
    local x, y = 0x40, -1
    for b = 0x94f6, 0x9518, 17 do
        if r8(b + 5) == 0 and r8(b + 3) > y then x, y = r8(b + 1), r8(b + 3) end
    end
    if y < 100 and last_y >= 100 then
        wander = rnd() % 25 - 12
        skip = miss > 0 and rnd() % miss == 0
    end
    last_y = y
    if r8(0x94dc) & 1 == 1 and y < 120 then x = r8(0x94ed) + 4 end
    if r8(0x94dc) & 0x80 ~= 0 and y < 120 then x = 0xf0 end
    local k = rnd() % 8 == 0 and 0x10 or 0
    local c = r8(0x94b8) + 10 + wander
    if skip then return k end
    if c > x + 3 then k = k | 2 elseif c < x - 3 then k = k | 1 end
    return k
end

local stopped = false
local function finish(why)
    if stopped then return end
    stopped = true
    out:write(why, "\n"); out:close(); m:exit()
end

local function pass_start(kind)
    if stopped then return end
    local t = { "P", tostring(pass), string.format("%.6f", m.time:as_double()), kind }
    local s = {}
    for i, a in ipairs(FIELDS) do s[i] = string.format("%02x", r8(a)) end
    t[#t + 1] = table.concat(s)
    for b = 0x94f6, 0x9518, 17 do t[#t + 1] = hex(b, 6) .. hex(b + 15, 2) end
    for a = 0x9529, 0x9549, 16 do t[#t + 1] = r8(a + 5) == 0 and "00" or hex(a, 6) .. hex(a + 11, 5) end
    s = {}
    for row = 1, 23 do s[row] = hex(0x7801 + row * 32, 22) end
    t[#t + 1] = table.concat(s)
    s = {}
    for row = 0, 14 do s[row + 1] = hex(0x7b00 + row * 16, 11) end
    t[#t + 1] = r8(0x9f02) == 0 and table.concat(s) or "-"
    out:write(table.concat(t, " "), "\n")
    for _, p in ipairs(pokes[pass] or {}) do mem:write_u8(p[1], p[2]); out:write("W ", p[1], " ", p[2], "\n") end
    if laser > 0 and pass % laser == laser - 1 and r8(0x94dc) == 0 then
        put(0x94dc, 2); put(0x94c0, 0x51)
        out:write("W 38108 2\nW 38080 81\n")
    end
    pass = pass + 1
    if pass > PASSES then finish("DONE") end
end

local function start()
    for _, b in ipairs(BLOCKS) do for i = 0, b[3] - 1 do mem:write_u8(b[2] + i, tape:byte(b[1] + 1 + i)) end end
    for i = 0, 0x190f do mem:write_u8(0x5ef0 + i, mem:read_u8(0x61f0 + i)) end
    for _, a in ipairs { 0x85d4, 0x89c5, 0x9223 } do
        assert(r8(a) == 0xed and r8(a + 1) == 0x5f, "LD A,R")
        put(a, 0xdb, 0x57)
    end
    put(0x8449, 0xdb, 0x59, 0x32, 0x95, 0x95, 0xc9)         -- the keys
    put(0x9aa2, 0, 0, 0)                                    -- no music
    put(0x9dd4, 0xdb, 0x5b, 0xc3, 0xba, 0x93)               -- a pass: a port, then what was there
    put(0x9dda, 0xdb, 0x5d, 0xc3, 0xba, 0x93)
    put(0x83df, 0xcd, 0xd4, 0x9d)
    put(0x982a, 0xcd, 0xda, 0x9d)
    put(0x9de0, 0x3e, round - 1, 0xcd, 0x2a, 0x96, 0xc3, 0xa0, 0x83)
    put(0x83b9, 0xdb, 0x5f)                                 -- the end of the game
    put(0x9d5f, 0xdb, 0x5f)
    taps = ports:install_read_tap(0, 0xffff, "taps", function(a, v)
        a = a & 0xff
        if a == 0x57 then local r = rnd() & 0x7f; out:write("R ", r, "\n"); return r
        elseif a == 0x59 then local k = player(); out:write("K ", k, "\n"); return k
        elseif a == 0x5b then pass_start("N")
        elseif a == 0x5d then pass_start("D")
        elseif a == 0x5f then finish("DONE") end
    end)
    cpu.state["SP"].value = 0xfde7
    cpu.state["IY"].value = 0x5c3a
    cpu.state["IFF1"].value = 0
    cpu.state["IFF2"].value = 0
    cpu.state["PC"].value = 0x9de0
end

local frames, last, last_frame = 0, 0, 0
ticks = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if pass ~= last then last, last_frame = pass, frames end
    if frames == 100 then start(); last_frame = frames end
    if frames > 100 and frames - last_frame > 1500 then finish("STOPPED " .. string.format("%04x", cpu.state["PC"].value)) end
end)
