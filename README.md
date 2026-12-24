# Vulthack

NetHack 5.0.0 with an isometric SDL 3 graphical interface.

Vulthack is based on Vulture's Eye, from the vultures project
(git://github.com/clivecrous/vultures.git, home page formerly
<http://clivecrous.lighthouseapp.com/projects/11282/home>), which was in
turn based on Falcon's Eye.  It is a separate project that continues that
work; but never supported NetHack 5 or SDL 3.

## What is in this tree

| Directory   | Contents |
|-------------|----------|
| `nethack/`  | NetHack 5.0.0, with the few changes the interface needs |
| `vulthack/` | the interface, its artwork, sounds and tile configuration |
| `dist/`     | desktop entry, and macOS and Windows packaging files that have not been built since NetHack 5.0 |

## Building and testing

### Testing Dependancies

| For                           | Packages Dependancies |
|-------------------------------|-----------------------|
| Unit tests                    | `gcc` `make` |
| Unit tests with sanitizers    | `libasan` `libubsan` |
| Scripted play (`make smoke`)  | everything above, and `xorg-x11-server-Xvfb` `xdotool` `ImageMagick` |

### Building Dependancies

`bison` `flex` `pkgconf` `SDL3-devel` `SDL3_mixer-devel` `SDL3_ttf-devel` `libpng-devel` `ncurses-devel` `groff`
The game uses SDL 3.  
The Lua that NetHack 5.0 needs is included in `nethack/lib/`.

### Build

    make home             # installs into ~/vulthack

Then run `~/vulthack/vulthack`.

### Test

    make test             # unit tests (also: make check)
    make test-build       # build the game into ./testdir

`make test` needs only the compiler.  It runs the tests in
`vulthack/tests/`, which cover the parts of the interface
that use neither SDL nor the game.  The tests are built with
AddressSanitizer and UndefinedBehaviorSanitizer when `libasan` and
`libubsan` are installed, and say "without sanitizers" when they are not.
`TODO.md` lists what it would take to test more.

`make test-build` was `make test` before version 3.0.

    make smoke                      # play the game from scripts
    make smoke SCENARIOS=20-move    # one scenario

`make smoke` builds a copy of the game with the sanitizers on and plays
it under a virtual display (Xvfb), sending keys and clicks from the scripts
in `vulthack/tests/smoke/scenarios/`: the title screen, moving by key and
by click, looking, menus, save and restore, quitting, wizard mode.  A run
fails if the game crashes or hangs, if a sanitizer reports an error, if the
game prints "Unknown command" or reports a bug of its own, or if a check in
a script fails, such as the hero not being where a click should have sent
her.  The first run builds everything and takes several minutes; after
that a run takes about two.  Output and screenshots are left in
`vulthack/tests/smoke/build/out/`.  See `vulthack/tests/smoke/README` for
how to write a scenario.

### Packaging

The build is set up by `nethack/sys/unix/hints/linux-vulthack`; see
the comments in that file for the variables a packager can set.
