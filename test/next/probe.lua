-- The harness's probe of the tests: writes variables of the program at given
-- times, and saves memory.
--   HIGHWAY_MAP    the link map
--   HIGHWAY_POKES  "TIME NAME OFFSET VALUE; ..."
--   HIGHWAY_DUMPS  times, with spaces: HIGHWAY_OUT.TIME gets 768K of RAM, then
--                  the sprite patterns and the sprite attributes
local pinesy = ...
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local at, list, dumps = {}, {}, {}
for l in io.lines(os.getenv("HIGHWAY_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
for t, n, o, v in (os.getenv("HIGHWAY_POKES") or ""):gmatch("([%d.]+) ([%w_]+) (%d+) (%d+)") do
    list[#list + 1] = { tonumber(t), assert(at[n], n) + tonumber(o), tonumber(v) }
end
for t in (os.getenv("HIGHWAY_DUMPS") or ""):gmatch("[%d.]+") do dumps[#dumps + 1] = t end

local function item(dev, name)
    local i = emu.item(dev.items[name])
    return i:read_block(0, i.size * i.count)
end
local function save(t)
    local f = assert(io.open(os.getenv("HIGHWAY_OUT") .. "." .. t, "wb"))
    f:write(pinesy.ram_read(0x40000, 96 * 0x2000))
    local s = m.devices[":sprites"]
    f:write(item(s, "0/:sprites:pattern_ram"), item(s, "0/:sprites:attr_ram"))
    f:close()
end
POKES = emu.add_machine_frame_notifier(function()
    local now = m.time:as_double()
    for i = #list, 1, -1 do
        if now >= list[i][1] then mem:write_u8(list[i][2], list[i][3]); table.remove(list, i) end
    end
    -- When the first picture of a new state has gone out: g.ticks is written at
    -- the end of the rules' work, and sprites_ready goes to 0 with each picture.
    if #dumps > 0 and now > 14 and not DUMPT then
        local fresh = false
        DUMPT = mem:install_write_tap(at.g + 578, at.g + 578, "state", function() fresh = true end)
        DUMPR = mem:install_write_tap(at.sprites_ready, at.sprites_ready, "sent", function(_, v)
            if v ~= 0 or not fresh then return end
            fresh = false
            for i = #dumps, 1, -1 do
                if m.time:as_double() >= tonumber(dumps[i]) then save(dumps[i]); table.remove(dumps, i); break end
            end
        end)
    end
end)

-- For lockstep.py: HIGHWAY_KEYS a file with a byte for each pass, HIGHWAY_SEED.
-- The state goes to HIGHWAY_OUT, one line for each pass.
local keyfile = os.getenv("HIGHWAY_KEYS")
if keyfile then
    local G = { live = 0, anims = 500, seed = 520, zone = 522, order = 523, controls = 555, keys = 556, energy = 557, cells = 558, time = 559,
        message = 572, ticks = 577 }
    local f = assert(io.open(keyfile, "rb")); local keys = f:read("a"); f:close()
    local out = assert(io.open(os.getenv("HIGHWAY_OUT"), "w"))
    local g, turn, started = at.g, 0, false
    local function rd(a) return mem:read_u8(a) end
    local function word(a, v) mem:write_u8(a, v & 255); mem:write_u8(a + 1, v >> 8) end
    local function arm()
        T = {}
        T.start = mem:install_write_tap(g + G.time, g + G.time, "start", function(_, v)
            if v ~= 14 or started then return end
            started = true
            word(g + G.seed, tonumber(os.getenv("HIGHWAY_SEED")))
            local s = assert(io.open(os.getenv("HIGHWAY_OUT") .. ".start", "wb"))
            local b = { rd(g + G.seed), rd(g + G.seed + 1), rd(at.swing4_wait), rd(at.swing3_wait), rd(at.swing4_by), rd(at.swing3_by) }
            for i = 0, 31 do b[#b + 1] = rd(g + G.order + i) end
            for i = 0, 2399 do b[#b + 1] = rd(at.things + i) end
            for i, v in ipairs(b) do b[i] = string.char(v) end
            s:write(table.concat(b)); s:close()
        end)
        T.keys = mem:install_write_tap(g + G.keys, g + G.keys, "keys", function(_, v)
            if not started then return end
            if turn % 10 == 0 then mem:write_u8(g + G.energy, 21) end
            if turn % 60 == 30 then
                local y = 400 + turn // 60 * 176 % 5000
                mem:write_u8(g, 0x24); mem:write_u8(g + 10, 0x24)
                word(g + 1, y); word(g + 11, y + 12)
            end
            turn = turn + 1
            return keys:byte(turn) or 0
        end)
        T.pass = mem:install_write_tap(g + G.ticks + 1, g + G.ticks + 1, "pass", function(_, v)
            if not started then return end
            local t = { string.format("%d %04x %d %d %d %d %d %d", turn, rd(g + G.seed) | rd(g + G.seed + 1) << 8, rd(g + G.zone), rd(g + G.energy),
                rd(g + G.cells), rd(g + G.time), rd(g + G.message), rd(g + G.ticks) | v << 8) }
            local a = g
            while rd(a) ~= 0xFF do
                local gone = rd(a) == 0xFE
                local function u(o) return gone and 0 or rd(a + o) end
                t[#t + 1] = string.format("%02x%04x%02x%02x%02x%02x", rd(a), u(1) | u(2) << 8, u(3), rd(a + 4), u(5), u(6))
                a = a + 10
            end
            out:write(table.concat(t, " "), "\n"); out:flush()
        end)
    end
    -- The program is not there yet while NextZXOS starts.
    ARM = emu.add_machine_frame_notifier(function()
        if not T and m.time:as_double() > 14 then arm() end
    end)
end

-- With HIGHWAY_60 the video runs at 60 Hz: NextReg 5, bit 2.
if os.getenv("HIGHWAY_60") then
    local io_space = m.devices[":maincpu"].spaces["io"]
    local n = 0
    SIXTY = emu.add_machine_frame_notifier(function()
        n = n + 1
        if n ~= 370 then return end         -- NextZXOS is up, the program is not
        io_space:write_u8(0x243b, 5)
        io_space:write_u8(0x253b, io_space:read_u8(0x253b) | 4)
    end)
end

-- For frames.py: HIGHWAY_FRAMES "FROM TO", in seconds.
local from, to = (os.getenv("HIGHWAY_FRAMES") or ""):match("([%d.]+) ([%d.]+)")
if from then
    from, to = tonumber(from), tonumber(to)
    local frames, pictures, gap, longest, most, done = 0, 0, 0, 0, 0, false
    local function arm()
        F = {}
        F.tick = mem:install_write_tap(at.ticks, at.ticks, "tick", function()
            local now = m.time:as_double()
            if now < from or done then return end
            if now > to then
                done = true
                local f = assert(io.open(os.getenv("HIGHWAY_OUT"), "w"))
                f:write(string.format("%d %d %d %d\n", frames, pictures, longest, most)); f:close()
                return
            end
            frames, gap = frames + 1, gap + 1
            if gap > longest then longest = gap end
        end)
        F.ready = mem:install_write_tap(at.sprites_ready, at.sprites_ready, "ready", function(_, v)
            local now = m.time:as_double()
            if v ~= 1 or now < from or now > to then return end
            pictures, gap = pictures + 1, 0
            local n = 0
            for i = 0, 127 do if mem:read_u8(at.sprite_bytes + i * 5 + 3) >= 0x80 then n = n + 1 end end
            if n > most then most = n end
        end)
    end
    ARMF = emu.add_machine_frame_notifier(function()
        if not F and m.time:as_double() > 14 then arm() end
    end)
end

-- For sound.py: with HIGHWAY_SOUND each level that goes in the ring, with its time.
if os.getenv("HIGHWAY_SOUND") then
    local out = assert(io.open(os.getenv("HIGHWAY_OUT"), "w"))
    ARMS = emu.add_machine_frame_notifier(function()
        if S or m.time:as_double() < 14 then return end
        S = mem:install_write_tap(at.wave, at.wave + 1023, "wave", function(_, v)
            out:write(string.format("%.4f %d\n", m.time:as_double(), v))
        end)
    end)
end
