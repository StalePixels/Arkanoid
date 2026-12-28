-- Runs one of the original's sounds in a 48K Spectrum and writes when its speaker
-- goes on and off. test/next/sound.py starts it.
--   ARKANOID_TAP, ARKANOID_LOG   the tape, and the file to write
--   ARKANOID_SOUND               "effect ADDRESS"
local out = assert(io.open(os.getenv("ARKANOID_LOG"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local f = assert(io.open(os.getenv("ARKANOID_TAP"), "rb"))
local tape = f:read("a"); f:close()
local kind, address = os.getenv("ARKANOID_SOUND"):match("(%a+) (%d+)")
address = tonumber(address)
local function put(a, ...) for i, v in ipairs { ... } do mem:write_u8(a + i - 1, v) end end
local frames, level = 0, -1
TICKS = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if frames ~= 100 then return end
    for _, b in ipairs { { 8983, 0x88B8, 8000 }, { 17001, 0xA7E4, 20080 }, { 37115, 0x61D7, 9000 }, { 46119, 0x84FF, 961 } } do
        for i = 0, b[3] - 1 do mem:write_u8(b[2] + i, tape:byte(b[1] + 1 + i)) end
    end
    if kind == "tune" then
        put(0x9dd4, 0xf3, 0xcd, address & 255, address >> 8, 0xf3, 0xdb, 0x5f, 0x18, 0xfe)
    else        -- the sound of a frame, again and again
        put(0x9dd4, 0xf3, 0x21, address & 255, address >> 8, 0x22, 0x90, 0x95, 0xcd, 0x8f, 0x84, 0x18, 0xfb)
    end
    PORT = ports:install_write_tap(0, 0xffff, "speaker", function(a, v)
        if a & 1 == 0 and v >> 4 & 1 ~= level then
            level = v >> 4 & 1
            out:write(string.format("%d %.8f\n", level, m.time:as_double()))
        end
    end)
    DONE = ports:install_read_tap(0, 0xffff, "done", function(a) if a & 0xff == 0x5f then out:write(string.format("END %.8f\n", m.time:as_double())); out:close(); m:exit() end end)
    out:write(string.format("START %.8f\n", m.time:as_double()))
    cpu.state["SP"].value = 0xfde7
    cpu.state["IY"].value = 0x5c3a
    cpu.state["PC"].value = 0x9dd4
end)
STOP = emu.add_machine_stop_notifier(function() pcall(function() out:close() end) end)
