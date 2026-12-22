# To do

## After the rename to Vulthack

The command, the install paths, the configuration files, the window port
(`windowtype:vulthack`), the sources (`vulthack/vh_*.c`) and their
functions (`vh_`) all carry the new name.  Nothing is installed under the
old one, and nothing is read from the old places.

- A player who used Vulture's Eye has to move `~/.vultures/vultures.conf`
  to `~/.config/vulthack/vulthack.conf` by hand, and scores in
  `/var/games/vultureseye` are not carried over.  Say so in the release
  notes.
- The RPM still `Provides` and `Obsoletes` `nethack-vultures`; that should
  stay, so that upgrades from Fedora's old package keep working.
- `dist/macosx`, `dist/win32` and `mingw-make-nethack.bat` were renamed
  with everything else but have not been built since the move to NetHack
  5.0.

## Unit testing the interface

`make test` runs unit tests for the parts of the interface that are plain
logic.  They live in `vulthack/tests/` and need only a C compiler.  So far
they cover three files that were split off for the purpose and that use
neither SDL nor the game:

| File | What it holds |
|---|---|
| `vh_optparse.c` | option defaults, reading `vulthack.conf`, range checks |
| `vh_wintree.c` | window ids, the window tree, the window under a point, the event stack |
| `vh_util.c` | map square to pixel and back, rectangle overlap, menu letters |

That is about 600 of the interface's 13,900 lines.  The two steps below
would bring the logic that matters most under test.

### Step 2: separate deciding from drawing in the map code

About 2,000 lines do two jobs at once: they work out what belongs on a
square and they draw it.  Most are in `vh_map.c`, `vh_win.c`,
`vh_init.c` and `vh_sdl.c`.  Split each so that one function
returns the decision as data and another draws it.

- Start with `vh_print_glyph` in `vh_map.c`: it picks the tiles
  for a square's layers (floor, object, monster, effects) and also works
  out the screen rectangles to redraw.  Have it fill in a small struct of
  tile numbers and flags, and let a separate function turn a changed
  square into rectangles.
- Do the same for `vh_draw_level` and `vh_draw_minimap`, which
  recompute wall and floor-edge choices while they draw.
- Event handlers in `vh_win_event.c` (about 1,800 lines) now take the
  interface's own `vh_input` (`vh_input.h`) and no SDL event, so what a
  click or a key does can be tested without SDL once the handlers' other
  dependencies (drawing, the game) are separated out.
- Menu and dialog layout calls SDL_ttf for text widths.  Pass the measuring
  function in, so that a test can supply fixed widths.
- The state these functions share is in file-level globals (the map layer
  arrays, `vh_view_x`/`_y`, the invalid-rectangle list).  Give each
  group a reset function for the tests, as `vh_wintree_destroy` does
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
- With that, test in `vh_map.c`: the tile chosen for a glyph
  (`vh_monster_to_tile`, `vh_object_to_tile`, the dungeon
  feature table), wall and floor-edge selection, and the action a click on
  a square leads to (`vh_get_map_action`,
  `vh_perform_map_action`).  The three click bugs fixed in December
  2026 (travel, "What's this", "Name monster") were all in that last pair.
- Test the tile configuration in `vh_tileconfig.c` here too.  Name
  lookup and redirects are plain logic, but they are driven by the game's
  tables of object and monster names and by a parser that bison generates,
  so they did not fit in step 1.  Worth checking: every object, monster and
  map symbol in the game resolves to a tile, and a redirect to the first
  tile of a type is not taken for "no entry".
- These tests need the build container (SDL headers, bison, flex), unlike
  `make test`, so give them their own target.

### Smaller things left over from step 1

- `vh_read_sound_config` in `vh_opt.c` is plain parsing, but it
  fills a table that `vh_sound.c` owns.  Move the table's definition
  next to the parser and it can join `vh_optparse.c`.
- `vh_write_userconfig` could be tested by writing a file and reading
  it back, once it takes the directory as an argument.
- The message-history ring in `vh_win.c` (`vh_messages_add`,
  `vh_messages_get`) is pure but reads the game's turn counter;
  passing the turn in would free it.
- `vh_translate_key` and `vh_make_filename` are small pure
  functions in files that otherwise need SDL or the game.

### The scripted run (`make smoke`)

`make smoke` plays the game from scripts under a virtual display; see
`vulthack/tests/smoke/README`.  Things it does not do yet:

- It cannot use NetHack's own fuzz tester (`#debugfuzzer`), which plays
  random keys and would be a good crash finder.  The fuzzer feeds keys to
  the game's core, but the interface's own menus and dialogs wait for a
  real key, so it stops at the first one, usually the extended-command
  menu.  The menu, text-entry and yes/no code in `vh_main.c` would
  have to pick an answer themselves while `iflags.debug_fuzzer` is set.
- It does not compare pictures.  Screenshots are kept for a person to look
  at, but a wrong tile or a misplaced window passes.
- It does not cover dying (the tombstone), shops, Sokoban, the Mines, the
  quest, or sound.
