-- Level NZS_LEVEL, with the player at the block NZS_X, NZS_Y when they are given,
-- and the sticks of NZS_STICK for NZS_WAIT frames.
local kit = ...
local n = tonumber(os.getenv("NZS_LEVEL") or 0)
kit.game(n)
kit.wait(40)
local x, y = tonumber(os.getenv("NZS_X") or ""), tonumber(os.getenv("NZS_Y") or "")
if x then
    local w, h = kit.memory:read_u8(0x6E00), kit.memory:read_u8(0x6E01)
    local function word(name, o, v) kit.put(name, v & 255, o); kit.put(name, v >> 8, o + 1) end
    word("things", 0, x * 8 + 4); word("things", 2, y * 16)
    local tx, ty = math.max(0, math.min(x - 8, w - 16)), math.max(0, math.min(y - 5, h - 9))
    kit.put("g", tx, 0); kit.put("g", ty, 1); word("g", kit.CAM_X, tx * 16); word("g", kit.CAM_Y, ty * 16)
    kit.put("g", 2, 6); kit.put("g", 2, 7)
end
kit.stick(tonumber(os.getenv("NZS_STICK") or "0"))
kit.wait(tonumber(os.getenv("NZS_WAIT") or 60))
kit.snap("a")
kit.stick(0)
kit.wait(25)
kit.snap("b")
kit.say("level %d state %d x %d y %d lives %d late %d", kit.get("g", kit.LEVEL), kit.get("g", kit.STATE), kit.word("things"), kit.word("things", 2), kit.get("g", kit.LIVES), kit.word("late"))
