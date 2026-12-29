-- The start with no original on the card: it downloads both, and the title comes.
-- Run it with next.py's NZS_BARE and NZS_REAL, at the speed of the machine.
local kit = ...
kit.title(9000)
kit.snap("bare")
kit.say("the title after %.0f s", kit.time())
