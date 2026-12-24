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
they cover six files that were split off for the purpose and that use
neither SDL nor the game:

| File | What it holds |
|---|---|
| `vh_optparse.c` | option defaults, reading `vulthack.conf` and `vulthack_sounds.conf`, range checks |
| `vh_wintree.c` | window ids, the window tree, the window under a point, the event stack |
| `vh_util.c` | map square to pixel and back, rectangle overlap, menu letters and columns, keys, the mouse wheel |
| `vh_evlogic.c` | what a key or a click means to the main screen, the dialogs, the menus and the lists of items |
| `vh_maplogic.c` | the tile of each layer of a map square, the part of the screen a changed square touches, floor and wall styles, floor edges, the tiles to draw on a square and their order |
| `vh_layout.c` | where the entries, columns, buttons and scrollbar of a menu or a dialog go, the size of a context menu |

That is about 4,100 of the interface's 15,700 lines.  The two steps below
would bring the logic that matters most under test.

### Step 2: separate deciding from drawing in the map code

About 2,000 lines do two jobs at once: they work out what belongs on a
square and they draw it.  Most are in `vh_map.c`, `vh_win.c`,
`vh_init.c` and `vh_sdl.c`.  Split each so that one function
returns the decision as data and another draws it.

- `vh_print_glyph` in `vh_map.c` is done.  It asks the game about the
  square (`vh_square_ask`), and `vh_maplogic.c` works out the tile of
  each layer (`vh_square_decide`) and the rectangle to redraw
  (`vh_square_dirty_rect`).  What `vh_square_ask` itself gets from the
  game (the tile for a monster or an object, the dungeon symbol table)
  needs the game to test (step 3).
- `vh_draw_level` is done too.  `vh_maplogic.c` picks the floor tile,
  the wall faces and the floor edges of a square and says which tiles to
  draw on it in which order (`vh_level_floor_pass`,
  `vh_level_upper_pass`); `vh_draw_level` draws them.  Left in it:
  - It redraws the whole map window every time.  The clip rectangle
    that `vh_set_map_data` collects is widened to the full window at
    the top of `vh_draw_level` (`min(vh_map_clip_tl_x, 0)`), so the
    rectangles have no effect.  Honouring them would be faster, and
    needs care: a changed floor changes the walls of its neighbours.
  - It goes over a triangle of squares that reaches well beyond the top
    right corner of the window (`vh_level_view_range`).
- `vh_init_floor_decors` is done.  It hands the game's rooms to
  `vh_level_decorate` in `vh_maplogic.c`, which numbers them and lays
  out the carpets and murals.
- `vh_draw_minimap` is done.  `vh_maplogic.c` says what a square is
  shown as (`vh_minimap_sym`) and where (`vh_minimap_pos`);
  `vh_draw_minimap` sets the pixels.
- The event handlers are done: they are in `vh_ev_main.c`,
  `vh_ev_dialog.c`, `vh_ev_menu.c` and `vh_ev_objwin.c`, and ask
  `vh_evlogic.c` what a key or a click means.  What is left in them is
  doing it: drawing, opening windows, queueing commands for the game.
  Clicks on the map still go through `vh_get_map_action` and
  `vh_perform_map_action` in `vh_map.c`, which need the game (step 3).
- Menu and dialog layout is done.  `vh_layout_menu` and
  `vh_layout_dropdown` hand the text-measuring functions, the sizes of the
  window decorations and the way to make a child window to `vh_layout.c`
  (`vh_layout_env`), and `tests/test_layout.c` supplies fixed widths.
  Not moved: `vh_layout_itemwin`, which looks up inventory objects in the
  game, and the few lines that size the text-input and "press a key"
  dialogs in `vh_get_input` and `vh_query_anykey`.
- The state these functions share has reset functions now.  The invalid
  rectangles are in `vh_util.c` (`vh_invalid_reset`).  The map's layers
  are one `vh_mapview`, made and reset in `vh_maplogic.c`
  (`vh_mapview_reset`), as is the clip rectangle (`vh_clip_reset`).
  `vh_map_reset` in `vh_map.c` resets those and what else the map
  remembers (`vh_view_x`/`_y`, the level and view drawn last, the engulf
  tile); the harness of step 3 can call it between tests.  Still not
  reset by it: the minimap's surface, the highlight under the pointer,
  and the message and window state in `vh_win.c`.

This is the riskiest step, because it rewrites drawing code that only a
person looking at the screen can check.  Do it one function at a time and
play the game after each.

### Step 3: test the logic that needs the game

About 1,500 lines have no SDL in them but read NetHack's data directly:
the level, the hero, monsters, objects.  They can only be tested with the
game linked in.

- Done: the harness.  `make gametest` builds one program for each
  `vulthack/tests/game/test_NAME.c` in the sanitizer build that
  `make smoke` uses, and runs them without a display.  `vgame.c` there
  starts a new game in place of `main()`, with a window port that shows
  nothing, records the glyphs the core prints and hands them to
  `vh_print_glyph`; a test puts its level in place with `vgame_level()`
  (des-file Lua, as for `#wizloaddes`).  See the `README` there.
  `test_harness.c` tests the harness itself.  A test can let the game's
  loop go round (`vgame_step`, `vgame_key`), and the dice are the same in
  every run.
- Done: `test_map.c`.  The tile chosen for monsters, objects (statues,
  unidentified bags), furniture, doors and traps; the wall faces that
  `vh_draw_level` sets; `vh_get_map_action` and `vh_get_map_cursor` on a
  level with things on it; and `vh_perform_map_action`: the keys, what is
  queued for travel, "What's this" and "Name monster", and, by giving the
  game what was produced, that the hero steps, travels, picks up and opens
  a door where the click was.  Not covered: the context menu
  (`vh_get_map_contextmenu`, which opens a window), "What's this" and
  "Name monster" carried through the game (the harness's port does not
  hand queued positions to the core as `vh_nh_poskey` does), the Rogue
  level's letters, priests, blindness and hallucination.
- `vh_get_map_action` answers "travel" for every square next to the hero
  that has no monster and no boulder on it.  It means to do so only where
  an object lies and to step otherwise, but tests the object layer
  against zero, and an empty layer holds `V_TILE_NONE`.  Travel to the
  next square moves there by the normal rules, so play is nearly the
  same; `test_map.c` records what it does now.  Decide which is wanted.
- `vh_get_map_action` and `vh_get_map_cursor` decide from the hero's
  position and the tiles of one square: they could move to
  `vh_evlogic.c` and be unit-tested without the game.
- Test the tile configuration in `vh_tileconfig.c` here too.  Name
  lookup and redirects are plain logic, but they are driven by the game's
  tables of object and monster names and by a parser that bison generates,
  so they did not fit in step 1.  Worth checking: every object, monster and
  map symbol in the game resolves to a tile, and a redirect to the first
  tile of a type is not taken for "no entry".
- `#wizloaddes` with a file that does not load makes the core read outside
  the map (`get_level_extends` in `mkmaze.c`, index 80 of 80, reported by
  UBSan): it finishes a level that has nothing on it.  Wizard mode only;
  the harness steps around it.

### Unbounded string calls and unchecked allocations

About 60 calls of `sprintf`, `strcpy` and `strcat` write into buffers
without saying how large they are, and of about 95 calls of `malloc` and
`realloc` one checks for NULL.  The overflow in the sound configuration
(fixed in December 2026) was of this kind.

- Replace `sprintf` with `snprintf`, and `strcpy`/`strcat` with copies
  that know the size of the destination, one file at a time.  Start with
  what handles text the player controls: `vh_opt.c` (19 calls: option
  values, macros, the interface options menu) and `vh_win.c` (22: menu
  and status texts that come from the game, which include names the
  player gave to things).  Then `vh_main.c` and `vh_gen.c` (5 each: file
  names built from `$HOME` and the like), and the rest (11 in six files).
- `vh_get_input` writes into a buffer of the caller's whose size it is
  not told; the text field keeps to 256, and callers pass 256 or 512.
  Give it a size argument.
- Have one allocator that ends the game with a message when there is no
  memory (`vh_oom` is there for it and has one caller), and use it in
  place of the bare `malloc` calls.

### Smaller things left over from step 1

- `vh_read_sound_config` in `vh_opt.c` still fills the table that
  `vh_sound.c` owns; taking a line apart is in `vh_optparse.c` now and
  tested.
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
