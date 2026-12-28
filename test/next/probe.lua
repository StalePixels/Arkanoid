-- The harness's probe of the tests: writes variables of the program at given
-- times, and holds others.
--   ARKANOID_MAP    the link map
--   ARKANOID_POKES  "TIME NAME OFFSET VALUE; ..."
--   ARKANOID_SEE    "TIME NAME OFFSET LENGTH; ...", and ARKANOID_SEEN the file for it
--   ARKANOID_LOADING the file that gets Layer 2 when the start-up is done
PINESY = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
AT = {}
for l in io.lines(os.getenv("ARKANOID_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then AT[n] = tonumber(a, 16) end
end

-- With ARKANOID_60 the video runs at 60 Hz: NextReg 5, bit 2.
if os.getenv("ARKANOID_60") == "1" then
    local ports, n = cpu.spaces["io"], 0
    SIXTY = emu.add_machine_frame_notifier(function()
        n = n + 1
        if n ~= 370 then return end         -- NextZXOS is up, the program is not
        ports:write_u8(0x243b, 5)
        ports:write_u8(0x253b, ports:read_u8(0x253b) | 4)
    end)
end

-- A variable of a bank has the 8K page of the bank in the high digits of its address. It is then
-- in the RAM of the machine, whatever is mapped.
for l in io.lines(os.getenv("ARKANOID_MAP")) do
    local n, a = l:match("^%w+_c__([%w_]+)%s+= %$(%x+) ;")
    if n and not AT[n] then AT[n] = tonumber(a, 16) end
end
local function place(name, o)
    local a = assert(AT[name], name) + o
    if a < 0x10000 then return a end
    return nil, 0x40000 + (a >> 16) * 0x2000 + (a & 0x3fff)
end
local function read(name, o)
    local a, far = place(name, o)
    return a and mem:read_u8(a) or PINESY.ram_read(far, 1):byte()
end
local function write(name, o, v)
    local a, far = place(name, o)
    if a then return mem:write_u8(a, v) end
    -- through the window at 0xC000, for a moment
    local ports = cpu.spaces["io"]
    local page = (far - 0x40000) >> 13
    local was = ports:read_u8(0x243b)
    ports:write_u8(0x243b, 0x56)
    local old = ports:read_u8(0x253b)
    ports:write_u8(0x253b, page)
    mem:write_u8(0xc000 | far & 0x1fff, v)
    ports:write_u8(0x253b, old)
    ports:write_u8(0x243b, was)
end

local list, looks = {}, {}
for t, n, o, v in (os.getenv("ARKANOID_POKES") or ""):gmatch("([%d.]+) ([%w_]+) (%d+) (%d+)") do
    list[#list + 1] = { tonumber(t), n, tonumber(o), tonumber(v) }
end
-- ARKANOID_SEE "TIME NAME OFFSET LENGTH; ..." writes values to ARKANOID_SEEN
for t, n, o, v in (os.getenv("ARKANOID_SEE") or ""):gmatch("([%d.]+) ([%w_]+) (%d+) (%d+)") do
    looks[#looks + 1] = { tonumber(t), n, tonumber(o), tonumber(v) }
end
local seen = os.getenv("ARKANOID_SEEN") and assert(io.open(os.getenv("ARKANOID_SEEN"), "w"))
POKES = emu.add_machine_frame_notifier(function()
    local now = m.time:as_double()
    for i = #list, 1, -1 do
        if now >= list[i][1] then write(list[i][2], list[i][3], list[i][4]); table.remove(list, i) end
    end
    for i = #looks, 1, -1 do
        local l = looks[i]
        if now >= l[1] then
            local t = {}
            for o = 0, l[4] - 1 do t[#t + 1] = string.format("%02x", read(l[2], l[3] + o)) end
            seen:write(string.format("%g %s %s\n", l[1], l[2], table.concat(t))); seen:flush()
            table.remove(looks, i)
        end
    end
end)

local loading = os.getenv("ARKANOID_LOADING")
if loading and loading ~= "" then
    -- sys_start writes this after the start-up, and before the title is drawn. The
    -- C start-up clears it earlier, so the last write counts.
    LOADED = mem:install_write_tap(AT.hz60, AT.hz60, "loaded", function()
        if m.time:as_double() < 7 then return end
        local f = io.open(loading, "wb")
        f:write(PINESY.ram_read(0x40000 + 9 * 0x4000, 0xC000)); f:close()
    end)
end

local function r8(name, o) return mem:read_u8(AT[name] + (o or 0)) end

-- With ARKANOID_ROUND the game starts in that round.
local round = tonumber(os.getenv("ARKANOID_ROUND") or "")
-- With ARKANOID_PLAYER a player follows the ball and the capsules.
local player = os.getenv("ARKANOID_PLAYER")
local seed = tonumber(player or "") or 1
local function rnd() seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed >> 16 end
local wander, last_y = 0, 0
local function follow()
    local x, y = 0x40, -1
    for b = 0, 2 do
        local at = b * 6
        if r8("balls", at + 5) == 1 and r8("balls", at + 3) > y then x, y = r8("balls", at + 1), r8("balls", at + 3) end
    end
    if y < 100 and last_y >= 100 then wander = rnd() % 25 - 12 end
    last_y = y
    if r8("capsule") == 1 and y < 120 then x = r8("capsule", 1) + 4 end
    if r8("power") == 4 and y < 120 then x = 0xf0 end
    local k = rnd() % 8 == 0 and 0x10 or 0
    local c = r8("bat_x") + 10 + wander
    if c > x + 3 then k = k | 2 elseif c < x - 3 then k = k | 1 end
    return k
end
STARTED = emu.add_machine_frame_notifier(function()
    if TAPS or m.time:as_double() < 9 then return end
    TAPS = {}
    if round then
        -- game_new writes the lives, before the first round starts
        TAPS.round = mem:install_write_tap(AT.lives, AT.lives, "round", function(_, v)
            if v == 5 and not TAPS.given then
                TAPS.given = true
                mem:write_u8(AT.round_no, round - 1)
            end
        end)
    end
    if player then TAPS.keys = mem:install_write_tap(AT.keys, AT.keys, "keys", function(_, v) if v ~= 0 or r8("lives") > 0 then return follow() end end) end
end)
