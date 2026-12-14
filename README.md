# Vultures Eye / Vultures Claw

For all documentation relating to compliation
and/or installation of Vultures, see the 
vulture's home page:

http://clivecrous.lighthouseapp.com/projects/11282/home

For distribution specific build meta-data see
the dist directory.

For the latest source code clone the git repository:

git clone git://github.com/clivecrous/vultures.git


## What is in this tree

| Game           | Plays              | Interface sources      |
|----------------|--------------------|------------------------|
| Vulture's Eye  | NetHack 5.0.0      | `vultures/`            |
| Vulture's Claw | Slash'EM 0.0.7E7F3 | `slashem/win/vultures/` |

Each game has its own copy of the interface, because the two games no
longer share a window interface.  They do share the artwork, sounds and
tile configuration in `vultures/gamedata/`.

Saved games and bones files written by Vulture's Eye 2.x (NetHack 3.4.3)
cannot be loaded by Vulture's Eye 3.x.

## Building Vulture's Eye

You need a C compiler, make, bison, flex, and the development files for
SDL 1.2 (or sdl12-compat), SDL_mixer, SDL_ttf, libpng and ncurses.  The
Lua that NetHack 5.0 needs is included in `nethack/lib/`.

    make nethack-home     # installs into ~/vultures

The game is set up by `nethack/sys/unix/hints/linux-vultures`; see the
comments in that file for the variables a packager can set.

### Tests

    make check            # unit tests; needs only a C compiler

This runs the unit tests in `vultures/tests/`, which cover the parts of
the interface that use neither SDL nor the game: reading `vultures.conf`,
the bookkeeping of the interface's windows, and the arithmetic that maps
squares to the screen.  `make test`, despite its name, only builds and
installs both games into `testdir/`.  `TODO.md` lists what it would take
to test more.
