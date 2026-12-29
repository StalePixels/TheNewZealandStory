-- The last level: the player goes to the cage, the boss comes and loses, and the
-- last picture shows. Then the title again.
local kit = ...
kit.game(20)
kit.wait(60)
local function word(name, o, v) kit.put(name, v & 255, o); kit.put(name, v >> 8, o + 1) end
word("things", 0, 11 * 8 + 4); word("things", 2, 12 * 16)
kit.put("g", 3, 0); kit.put("g", 7, 1); word("g", kit.CAM_X, 48); word("g", kit.CAM_Y, 112)
kit.put("g", 2, 6); kit.put("g", 2, 7)
kit.till(function() return kit.get("g", kit.BOSS) == 4 end, 300, "the boss")
kit.wait(12)                        -- the camera jumps: the whole map is drawn anew
local late = kit.word("late")
for i = 1, 260 do kit.put("g", 4, kit.FLASH); kit.put("g", 0x40, kit.FLASH + 1); kit.wait(1) end
kit.check("no late frame with the boss", kit.word("late") == late, kit.word("late") - late)
for i = 1, 4 do kit.put("g", 0, kit.FLASH); kit.put("g", 0, kit.FLASH + 1); kit.wait(9); kit.snap("boss" .. i) end
kit.put("things", 0, kit.get("g", 56) * 32 + 16)
kit.till(function()
    for k = 2, 25 do
        if kit.get("things", 32 * k + 12) == 22 then
            for i = 0, 3 do kit.put("things", kit.get("things", 32 * k + i), i) end
        end
    end
    return kit.get("g", kit.LEVEL) == 21
end, 1500, "the end")
kit.wait(200)
kit.snap("end")
kit.tap("s", 10, 60)
kit.snap("title")
kit.say("level %d", kit.get("g", kit.LEVEL))
