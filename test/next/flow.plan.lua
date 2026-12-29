-- The parts around the game: the keys, the music, hurry up, a lost life, the end.
local kit = ...
kit.title()
kit.tap("M", 10, 40)
kit.check("M switches the music off", kit.get("g", 64) == 1)
kit.snap("1music")
kit.tap("K", 10, 40)
for _, k in ipairs { "Z", "Q", "A", "P", "O" } do kit.tap(k, 10, 20) end
kit.snap("2keys")
kit.wait(60)
kit.tap("M", 10, 40)
kit.tap("Z", 10, 60) kit.tap("Z", 10, 60)
local x = kit.word("things")
kit.keys("P") kit.wait(60) kit.keys()
kit.check("the new key for right", kit.word("things") > x + 10, x .. " to " .. kit.word("things"))
kit.keys("O") kit.wait(60) kit.keys()
kit.put("g", 21, kit.TIME)
local s = kit.till(function() return kit.get("g", kit.TIME) == 20 end, 200, "20 units of time")
kit.wait(12)
kit.snap("3hurry")
kit.wait(100)
for i = 1, 5 do                     -- the player goes into the ghost's way until no life is left
    if kit.get("g", kit.LIVES) == 1 then break end
    kit.put("g", 1, kit.LIVES)
end
kit.put("g", 0, kit.FLASH)
local f = 0
kit.till(function()
    f = f + 1
    if f % 20 == 0 then for k = 2, 25 do if kit.get("things", 32 * k + 12) > 2 and kit.get("things", 32 * k + 13) == 1 and kit.get("things", 32 * k + 12) < 7 then
        for i = 0, 3 do kit.put("things", kit.get("things", i), 32 * k + i) end end end end
    return kit.get("g", kit.LIVES) == 0
end, 2500, "the last life")
kit.wait(30)
kit.snap("4over")
kit.wait(400)
kit.snap("5title")
kit.say("state %d, level %d", kit.get("g", kit.STATE), kit.get("g", kit.LEVEL))
