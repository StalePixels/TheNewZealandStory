-- Scenes for docs/screenshots: each is the display when all is in place.
local kit = ...
kit.game(tonumber(os.getenv("NZS_LEVEL")))
kit.wait(30)
local function word(name, o, v) kit.put(name, v & 255, o); kit.put(name, v >> 8, o + 1) end
local x, y, stick = tonumber(os.getenv("NZS_X")), tonumber(os.getenv("NZS_Y")), tonumber(os.getenv("NZS_STICK") or 0)
if x then
    local w, h = kit.memory:read_u8(0x6E00), kit.memory:read_u8(0x6E01)
    word("things", 0, x * 8 + 4); word("things", 2, y * 16)
    local tx, ty = math.max(0, math.min(x - 6, w - 16)), math.max(0, math.min(y - 6, h - 9))
    kit.put("g", tx, 0); kit.put("g", ty, 1); word("g", kit.CAM_X, tx * 16); word("g", kit.CAM_Y, ty * 16)
    kit.put("g", 2, 6); kit.put("g", 2, 7)
end
for i = 1, 24 do
    for k = 1, 10 do kit.put("g", 1, kit.FLASH); kit.put("g", 0x40, kit.FLASH + 1); kit.stick(i % 6 < 3 and stick or stick & 15); kit.wait(1) end
    if i % 3 == 0 then kit.put("g", 0, kit.FLASH); kit.wait(9); kit.snap(("%02d"):format(i)) end
end
kit.say("state %d x %d y %d", kit.get("g", kit.STATE), kit.word("things") >> 3, kit.word("things", 2) >> 4)
