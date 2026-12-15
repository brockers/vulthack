# Vulthack

NetHack 5.0.0 with an isometric graphical interface.

Vulthack is based on Vulture's Eye, from the vultures project
(git://github.com/clivecrous/vultures.git, home page formerly
http://clivecrous.lighthouseapp.com/projects/11282/home), which was in
turn based on Falcon's Eye.  It is a separate project that continues that
work; it is not a release of Vulture's Eye.  The command, the install
directories and most file names still carry the old name (`vultureseye`,
`vultures`); see `TODO.md`.

## What is in this tree

| Directory | Contents |
|---|---|
| `nethack/` | NetHack 5.0.0, with the few changes the interface needs |
| `vultures/` | the interface, its artwork, sounds and tile configuration |
| `dist/` | packaging files from older releases; not maintained |

Saved games and bones files written by Vulture's Eye 2.x (NetHack 3.4.3)
cannot be loaded by Vulthack.

Vulture's Claw, the same interface for Slash'EM, was part of this tree up
to version 2.2.0 and has been removed.  It is still in the git history.

## Building and testing

### What you need

| For | Packages (Fedora names) |
|---|---|
| Unit tests | `gcc` `make` |
| Unit tests with sanitizers | `libasan` `libubsan` |
| Scripted play (`make smoke`) | everything below, the two above, and `xorg-x11-server-Xvfb` `xdotool` `ImageMagick` |
| Building the game | `bison` `flex` `SDL-devel` `SDL_mixer-devel` `SDL_image-devel` `SDL_ttf-devel` `libpng-devel` `ncurses-devel` `groff` |

On Fedora:

    sudo dnf install gcc make libasan libubsan bison flex groff \
        SDL-devel SDL_mixer-devel SDL_image-devel SDL_ttf-devel \
        libpng-devel ncurses-devel

The game uses SDL 1.2; `SDL-devel` may be supplied by sdl12-compat.  The
Lua that NetHack 5.0 needs is included in `nethack/lib/`.

### Build

    make home             # installs into ~/vultures

Then run `~/vultures/vultureseye`.

### Test

    make test             # unit tests (also: make check)
    make test-build       # build the game into ./testdir

`make test` needs only the compiler.  It runs the tests in
`vultures/tests/`, which cover the parts of the interface
that use neither SDL nor the game.  The tests are built with
AddressSanitizer and UndefinedBehaviorSanitizer when `libasan` and
`libubsan` are installed, and say "without sanitizers" when they are not.
`TODO.md` lists what it would take to test more.

`make test-build` was `make test` before version 3.0.

    make smoke                      # play the game from scripts
    make smoke SCENARIOS=20-move    # one scenario

`make smoke` builds a copy of the game with the sanitizers on and plays
it under a virtual display (Xvfb), sending keys and clicks from the scripts
in `vultures/tests/smoke/scenarios/`: the title screen, moving by key and
by click, looking, menus, save and restore, quitting, wizard mode.  A run
fails if the game crashes or hangs, if a sanitizer reports an error, if the
game prints "Unknown command" or reports a bug of its own, or if a check in
a script fails, such as the hero not being where a click should have sent
her.  The first run builds everything and takes several minutes; after
that a run takes about two.  Output and screenshots are left in
`vultures/tests/smoke/build/out/`.  See `vultures/tests/smoke/README` for
how to write a scenario.

### Packaging

The build is set up by `nethack/sys/unix/hints/linux-vultures`; see
the comments in that file for the variables a packager can set.
