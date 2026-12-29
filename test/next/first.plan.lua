-- The start, the title, the first level: does it get there, and what shows.
local kit = ...
kit.title()
kit.snap("title")
kit.tap("s", 10, 40)
kit.snap("ready")
kit.tap("s", 10, 60)
kit.snap("play1")
local x = kit.word("things")
kit.stick(2) kit.wait(120) kit.stick(0)
kit.snap("play2")
kit.say("x %d to %d, passes late %d, y %d, state %d", x, kit.word("things"), kit.word("late"), kit.word("things", 2), kit.get("g", 0))
kit.say("pc %04X %04X %04X, sp %04X, frames %d, queue %d %d, want %02X", kit.pc(), (kit.wait(1) or kit.pc()), (kit.wait(1) or kit.pc()), kit.reg("SP"), kit.get("frames"), kit.get("queue_in"), kit.get("queue_out"), kit.get("want_tune"))
