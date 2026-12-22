-- The level the scripted test run plays on: one lit room that fills the
-- whole map, with the hero in the middle and a few things at known places.
-- Loaded with #wizloaddes.

des.level_flags("noflip");
des.level_init({ style = "solidfill", fg = ".", lit = true });

-- the hero, at 40,10
des.teleport_region({ region = {40,10,40,10}, region_islev = true, dir = "both" });

-- The places below are one column to the left of where the things end up:
-- without a des.map, des.monster and des.object count columns from 0.

-- something to look at, two squares east and two south of the hero (42,12)
-- paralyzed = 127 is for good (the game keeps the count modulo 127, and 0
-- never runs out).  A newt that only sleeps wakes at random, and then
-- wanders into the way of the hero.
des.monster({ id = "newt", x = 41, y = 12, peaceful = 1, asleep = 1, paralyzed = 127 });
-- something to pick up, one square west (39,10)
des.object({ id = "apple", x = 38, y = 10, buc = "uncursed" });
-- something that stands out, three squares north (40,7)
-- it opens without a key and has nothing in it, so that looting it always
-- goes the same way
des.object({ id = "chest", x = 39, y = 7, locked = false, trapped = false,
             contents = function() end });
-- something to push, two squares west and two south (38,12)
des.object({ id = "boulder", x = 37, y = 12 });
