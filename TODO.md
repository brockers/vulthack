# To do

## Finish the rename to Vulthack

The game is titled Vulthack on its title screen, in the desktop menu, in
its man page and in the README.  The names a user types and the places
files live still say Vulture's Eye.  Changing them moves where saved games
and scores are kept, so it needs a migration step and is best done in one
release.

- The command: `vultureseye` and `vultureseye-recover` (set by
  `override GAME=vultureseye` in `nethack/sys/unix/hints/linux-vultures`).
  Keep `vultureseye` as a symlink for a release or two.
- Install paths in the RPM: `/usr/games/vultureseye` (game data) and
  `/var/games/vultureseye` (saves, bones, scores).  The spec's `%pre` or
  `%post` has to move an existing `/var/games/vultureseye` across, keeping
  owner and group.
- `/var/log/vultures/vultures_log.txt`, the logrotate entry, and the
  `vultures` group the game is setgid to.
- A player's own options in `~/.vultures/vultures.conf`: read the new
  place first and fall back to the old one.
- `make home` installs into `~/vultures`.
- The desktop file and icon are still `vultureseye.desktop` and
  `vultureseye.png`; the man page `vultureseye.6` is an alias for
  `vulthack.6`.
- The window port is `windowtype:vultures`, and the sources are
  `vultures/vultures_*.c` with `vultures_` on every function.  These are
  not shown to players; renaming them is optional and makes it harder to
  compare with the original project.
- The RPM still `Provides` and `Obsoletes` `nethack-vultures`; that should
  stay, so that upgrades from Fedora's old package keep working.

## Unit testing the interface

`make test` runs unit tests for the parts of the interface that are plain
logic.  They live in `vultures/tests/` and need only a C compiler.  So far
they cover three files that were split off for the purpose and that use
neither SDL nor the game:

| File | What it holds |
|---|---|
| `vultures_optparse.c` | option defaults, reading `vultures.conf`, range checks |
| `vultures_wintree.c` | window ids, the window tree, the window under a point, the event stack |
| `vultures_util.c` | map square to pixel and back, rectangle overlap, menu letters |

That is about 600 of the interface's 13,900 lines.  The two steps below
would bring the logic that matters most under test.

### Step 2: separate deciding from drawing in the map code

About 2,000 lines do two jobs at once: they work out what belongs on a
square and they draw it.  Most are in `vultures_map.c`, `vultures_win.c`,
`vultures_init.c` and `vultures_sdl.c`.  Split each so that one function
returns the decision as data and another draws it.

- Start with `vultures_print_glyph` in `vultures_map.c`: it picks the tiles
  for a square's layers (floor, object, monster, effects) and also works
  out the screen rectangles to redraw.  Have it fill in a small struct of
  tile numbers and flags, and let a separate function turn a changed
  square into rectangles.
- Do the same for `vultures_draw_level` and `vultures_draw_minimap`, which
  recompute wall and floor-edge choices while they draw.
- Event handlers in `vultures_win_event.c` (about 1,800 lines) take an
  `SDL_Event`.  Translate the event into a plain struct (kind, position,
  button, key) at the top of the dispatcher, so that what a click or a key
  does can be tested without SDL.
- Menu and dialog layout calls SDL_ttf for text widths.  Pass the measuring
  function in, so that a test can supply fixed widths.
- The state these functions share is in file-level globals (the map layer
  arrays, `vultures_view_x`/`_y`, the invalid-rectangle list).  Give each
  group a reset function for the tests, as `vultures_wintree_destroy` does
  for the window table.

This is the riskiest step, because it rewrites drawing code that only a
person looking at the screen can check.  Do it one function at a time and
play the game after each.

### Step 3: test the logic that needs the game

About 1,500 lines have no SDL in them but read NetHack's data directly:
the level, the hero, monsters, objects.  They can only be tested with the
game linked in.

- Build a harness that links the NetHack core with no window port (or a
  stub one whose `print_glyph` records what it is given) and sets up a
  small level.  NetHack's own tests in `nethack/test/*.lua` show how to
  build levels with `des.*` and move the hero from a script.
- With that, test in `vultures_map.c`: the tile chosen for a glyph
  (`vultures_monster_to_tile`, `vultures_object_to_tile`, the dungeon
  feature table), wall and floor-edge selection, and the action a click on
  a square leads to (`vultures_get_map_action`,
  `vultures_perform_map_action`).  The three click bugs fixed in December
  2026 (travel, "What's this", "Name monster") were all in that last pair.
- Test the tile configuration in `vultures_tileconfig.c` here too.  Name
  lookup and redirects are plain logic, but they are driven by the game's
  tables of object and monster names and by a parser that bison generates,
  so they did not fit in step 1.  Worth checking: every object, monster and
  map symbol in the game resolves to a tile, and a redirect to the first
  tile of a type is not taken for "no entry".
- These tests need the build container (SDL headers, bison, flex), unlike
  `make test`, so give them their own target.

### Smaller things left over from step 1

- `vultures_read_sound_config` in `vultures_opt.c` is plain parsing, but it
  fills a table that `vultures_sound.c` owns.  Move the table's definition
  next to the parser and it can join `vultures_optparse.c`.
- `vultures_write_userconfig` could be tested by writing a file and reading
  it back, once it takes the directory as an argument.
- The message-history ring in `vultures_win.c` (`vultures_messages_add`,
  `vultures_messages_get`) is pure but reads the game's turn counter;
  passing the turn in would free it.
- `vultures_translate_key` and `vultures_make_filename` are small pure
  functions in files that otherwise need SDL or the game.

### The scripted run (`make smoke`)

`make smoke` plays the game from scripts under a virtual display; see
`vultures/tests/smoke/README`.  Things it does not do yet:

- It cannot use NetHack's own fuzz tester (`#debugfuzzer`), which plays
  random keys and would be a good crash finder.  The fuzzer feeds keys to
  the game's core, but the interface's own menus and dialogs wait for a
  real key, so it stops at the first one, usually the extended-command
  menu.  The menu, text-entry and yes/no code in `vultures_main.c` would
  have to pick an answer themselves while `iflags.debug_fuzzer` is set.
- It does not compare pictures.  Screenshots are kept for a person to look
  at, but a wrong tile or a misplaced window passes.
- It does not cover dying (the tombstone), shops, Sokoban, the Mines, the
  quest, or sound.
- Making the window larger is left out, because under Xvfb that corrupts
  memory inside the system's SDL and Mesa libraries when the program exits
  (a ten-line SDL 1.2 program does the same).  It would be worth knowing
  whether the same happens on a real display.
