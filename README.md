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

## Building and testing

### What you need

| For | Packages (Fedora names) |
|---|---|
| Unit tests | `gcc` `make` |
| Unit tests with sanitizers | `libasan` `libubsan` |
| Building the games | `bison` `flex` `SDL-devel` `SDL_mixer-devel` `SDL_image-devel` `SDL_ttf-devel` `libpng-devel` `ncurses-devel` `groff` |

On Fedora:

    sudo dnf install gcc make libasan libubsan bison flex groff \
        SDL-devel SDL_mixer-devel SDL_image-devel SDL_ttf-devel \
        libpng-devel ncurses-devel

The games use SDL 1.2; `SDL-devel` may be supplied by sdl12-compat.  The
Lua that NetHack 5.0 needs is included in `nethack/lib/`.

### Build

    make home             # both games, installed into ~/vultures
    make nethack-home     # Vulture's Eye only
    make slashem-home     # Vulture's Claw only

Then run `~/vultures/vultureseye` or `~/vultures/vulturesclaw`.

### Test

    make test             # unit tests (also: make check)
    make test-build       # build both games into ./testdir

`make test` needs only the compiler.  It runs the tests in
`vultures/tests/`, which cover the parts of the Vulture's Eye interface
that use neither SDL nor the game.  The tests are built with
AddressSanitizer and UndefinedBehaviorSanitizer when `libasan` and
`libubsan` are installed, and say "without sanitizers" when they are not.
`TODO.md` lists what it would take to test more.

`make test-build` was `make test` before version 3.0.

### Packaging

Vulture's Eye is set up by `nethack/sys/unix/hints/linux-vultures`; see
the comments in that file for the variables a packager can set.
