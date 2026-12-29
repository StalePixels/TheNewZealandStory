-- How long the program takes: pictures, frames with no new one, and the passes of
-- the rules, in the level NZS_LEVEL with a player who runs, jumps and shoots.
local kit = ...
if os.getenv("NZS_60") then             -- NextReg 5 bit 2, before the program looks
    kit.wait(400)
    kit.ports:write_u8(0x243b, 5)
    kit.ports:write_u8(0x253b, kit.ports:read_u8(0x253b) | 4)
end
kit.game(tonumber(os.getenv("NZS_LEVEL") or 0))
kit.wait(60)
local passes = 0
tap_pass = kit.memory:install_write_tap(kit.at.rules_end, kit.at.rules_end, "pass", function() passes = passes + 1 end)
local most = 0
for part = 1, 6 do
    local f, l, p = kit.get("frames"), kit.word("late"), passes
    for i = 1, 200 do
        kit.stick((i // 50) % 2 == 0 and 2 or 1 | ((i // 25) % 3 == 0 and 8 or 0) | (i % 10 < 5 and 16 or 0))
        kit.wait(1)
    end
    kit.say("%d passes in 200 frames, %d frames late, x %d, state %d, lives %d", passes - p, kit.word("late") - l, kit.word("things"), kit.get("g", kit.STATE), kit.get("g", kit.LIVES))
end
kit.snap("end")
