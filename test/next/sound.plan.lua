-- What the two sound chips get, beside what the player made for them: a tune with
-- the shots of the player over it.
local kit = ...
local chip, reg, regs, writes = 1, 0, { {}, {} }, 0
out_tap = kit.ports:install_write_tap(0, 0xffff, "ay", function(a, v)
    if a == 0xfffd then
        if v >= 0xf0 then chip = v == 0xff and 1 or 2 else reg = v end
    elseif a == 0xbffd then regs[chip][reg] = v; writes = writes + 1 end
end)
kit.game(0)
kit.wait(100)
local bad, tones, effects = 0, {}, 0
writes = 0
for i = 1, 300 do
    kit.stick(i % 40 < 20 and 16 or 0)
    kit.wait(1)
    local one, two = kit.bytes("chip_1", 11), kit.bytes("chip_2", 13)
    for r = 0, 10 do if regs[1][r] ~= one:byte(r + 1) then bad = bad + 1 end end
    for r = 0, 12 do if regs[2][r] ~= two:byte(r + 1) then bad = bad + 1 end end
    tones[one:sub(1, 6)] = true
    if two:byte(9) == 16 then effects = effects + 1 end
end
local n = 0
for _ in pairs(tones) do n = n + 1 end
kit.check("the chips have what the player made", bad == 0, bad .. " differences")
kit.check("a tune plays", n > 40, n .. " different chords")
kit.check("effects play", effects > 20, effects .. " frames")
kit.say("%d writes in 300 frames", writes)
