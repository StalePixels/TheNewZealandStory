-- Runs in the Next, as a probe of pinesy-harness. It runs a plan: a Lua file that
-- presses keys and reads the program's variables, by the names in the link map.
--   NZS_MAP   the link map of the NEX
--   NZS_PLAN  the plan
--   NZS_OUT   a folder for what the plan writes
-- A plan runs as a coroutine. What it can call is in `kit`.
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local screen = m.screens[":screen"] or select(2, next(m.screens))
local ram = emu.item(m.devices[":ram"].items["0/m_pointer"])
local at, bank_of = {}, {}
for l in io.lines(os.getenv("NZS_MAP")) do
    local n, a = l:match("^_(%w[%w_]*)%s+= %$(%x+)")
    if n then at[n] = tonumber(a, 16); bank_of[n] = tonumber(l:match(", BANK_(%d+),")) end
end
local held, sticks = {}, 0
local rows = { "cZXCV", "ASDFG", "QWERT", "12345", "09876", "POIUY", "eLKJH", "sSMNB" }
local kit
port_tap = ports:install_read_tap(0x00fe, 0xfffe, "keys", function(a, v)
    if a & 0xff ~= 0xfe then return end
    if kit.live then kit.keys(kit.live(m.time:as_double())) end
    local bits = 0
    for i = 0, 7 do
        if (a >> 8) & (1 << i) == 0 then bits = bits | (held[i] or 0) end
    end
    return (v | 0x1f) & ~bits
end)
stick_tap = ports:install_read_tap(0x001f, 0xff1f, "stick", function(a, v)
    if a & 0xff == 0x1f then return sticks end
end)
kit = {}
kit.live = false        -- a function of the time that gives the keys, at any point of a frame
function kit.keys(s)
    held = {}
    for c in (s or ""):gmatch(".") do
        for i, r in ipairs(rows) do
            local p = r:find(c, 1, true)
            if p then held[i - 1] = (held[i - 1] or 0) | (1 << (p - 1)) end
        end
    end
end
-- STICK_* of rules.h, as the joystick port has them
function kit.stick(n)
    sticks = (n & 8 ~= 0 and 1 or 0) | (n & 16 ~= 0 and 2 or 0) | (n & 2 ~= 0 and 4 or 0) | (n & 4 ~= 0 and 8 or 0) | (n & 1 ~= 0 and 16 or 0)
end
-- a variable of a 16K bank is read from the RAM, so the bank need not be in place
local function place(n)
    local a = at[n] or error("no variable " .. n)
    if bank_of[n] then return bank_of[n] * 0x4000 + (a & 0x3fff), true end
    return a & 0xffff, false
end
function kit.bytes(n, len, o)
    local a, far = place(n)
    a = a + (o or 0)
    if far then return pinesy.ram_read(0x40000 + a, len) end
    local t = {}
    for i = 0, len - 1 do t[#t + 1] = string.char(mem:read_u8((a + i) & 0xffff)) end
    return table.concat(t)
end
function kit.get(n, o) return kit.bytes(n, 1, o):byte() end
function kit.word(n, o) local b = kit.bytes(n, 2, o); return b:byte(1) | b:byte(2) << 8 end
function kit.put(n, v, o)
    local a, far = place(n)
    if far then ram:write(0x40000 + a + (o or 0), v) return end
    mem:write_u8(a + (o or 0), v)
end
function kit.page(p, len, o) return pinesy.ram_read(0x40000 + p * 0x2000 + (o or 0), len) end
function kit.wait(n) for _ = 1, n or 1 do coroutine.yield() end end
function kit.till(f, n, what)
    for _ = 1, n or 3000 do if f() then return true end coroutine.yield() end
    print("harness: expect " .. (what or "a condition") .. " DIFFERENT never")
    error("stop")
end
function kit.tap(s, a, b) kit.keys(s); kit.wait(a or 6); kit.keys(); kit.wait(b or 6) end
function kit.snap(name) screen:snapshot(os.getenv("NZS_OUT") .. "/" .. name .. ".png") end
function kit.write(name, s)
    local f = assert(io.open(os.getenv("NZS_OUT") .. "/" .. name, "wb"))
    f:write(s); f:close()
end
function kit.say(...) print("harness: say " .. string.format(...)) end
function kit.check(what, ok, more) print("harness: expect " .. what .. (more and " " .. more or "") .. (ok and " MATCH" or " DIFFERENT")) end
kit.time = function() return m.time:as_double() end
kit.pc = function() return cpu.state["PC"].value end
kit.reg = function(n) return cpu.state[n].value end
kit.pinesy, kit.machine, kit.memory, kit.ports, kit.at, kit.bank_of = pinesy, m, mem, ports, at, bank_of
-- the bits of g.keys: 16 fire, 8 up, 4 down, 2 right, 1 left
function kit.stick(n) sticks = n & 0x1c | (n & 2) >> 1 | (n & 1) << 1 end
-- past the start and the title to the game. level: 0 to 20
function kit.title(n)
    -- the memory can have anything before the program starts: its frames must count
    local last, good = -1, 0
    kit.till(function()
        local v, f = kit.get("step_part"), kit.get("frames")
        good = (v == 5 or v == 6) and f == (last + 1) & 255 and good + 1 or 0
        last = f
        return good == 20
    end, n or 6000, "the title")
    kit.wait(60)
end
function kit.game(level)
    kit.title()
    -- a new game starts at the first level of a world: the tap puts another one there
    if level then
        level_tap = kit.memory:install_write_tap(at.g + kit.LEVEL, at.g + kit.LEVEL, "level", function(a, v) if not kit.free then return level end end)
        kit.put("g", level, kit.LEVEL)
    end
    kit.tap("s", 10, 30)
    kit.tap("s", 10, 0)
    kit.wait(20)
    kit.free = true                     -- from here on the game changes the level itself
end
-- the places of game_t (src/rules/rules.h)
kit.STATE, kit.JUMP, kit.FLASH, kit.AIR, kit.LIVES, kit.LEVEL, kit.TIME, kit.BOSS, kit.CAM_X, kit.CAM_Y = 11, 16, 23, 30, 37, 49, 50, 54, 2, 4
local plan = coroutine.create(function() assert(loadfile(os.getenv("NZS_PLAN")))(kit) end)
frame_done = emu.add_machine_frame_notifier(function()
    if coroutine.status(plan) == "dead" then return end
    local ok, e = coroutine.resume(plan)
    if not ok then print("harness: expect plan DIFFERENT " .. tostring(e)) end
    if coroutine.status(plan) == "dead" then print("harness: say END"); m:exit() end
end)
