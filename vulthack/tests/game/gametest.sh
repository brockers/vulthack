#!/bin/sh
# Tests of the interface's code that needs the game linked in.
#
#   gametest.sh [name ...]       run the named tests (default: all)
#
# Uses the copy of the tree that the scripted run builds with the
# sanitizers on (../smoke/smoke.sh), builds one program for each
# test_NAME.c beside this file there, and runs them in the installed game's
# directory.  No display is needed: the programs open no window.
#
# Environment:
#   SMOKE_DIR        where to build and run (default: ../smoke/build)
#   SMOKE_SANITIZE   0 to build without the sanitizers
#
# See README beside this file.

here=$(cd "$(dirname "$0")" && pwd)
smoke=$here/../smoke
work=${SMOKE_DIR:-$smoke/build}

die() { echo "gametest: $*" >&2; exit 2; }

src=$work/src
inst=$work/inst
gamedir=$inst/games/lib/nethackdir

# the game itself: copied, built and installed as for the scripted run
SMOKE_DIR=$work SMOKE_BUILDONLY=1 sh "$smoke/smoke.sh" || exit 2

san=
if [ "${SMOKE_SANITIZE:-1}" != 0 ]; then
    san="USE_ASAN=1 USE_UBSAN=1"
fi

echo "gametest: building the tests (log: $work/gametest-build.log)"
make -C "$src/nethack/src" $san PREFIX="$inst" gametests \
    > "$work/gametest-build.log" 2>&1 || {
    tail -30 "$work/gametest-build.log"
    die "build failed"
}

# everybody may use wizard mode in this copy
sed -i 's/^WIZARDS=.*/WIZARDS=*/' "$gamedir/sysconf"

if [ $# -eq 0 ]; then
    set -- $(cd "$here" && ls test_*.c | sed 's/^test_//; s/\.c$//')
fi

failures=
count=0
for t in "$@"; do
    prog=$src/nethack/src/vgt_$t
    [ -x "$prog" ] || die "no such test: $t"
    echo "== $t"
    # a clean slate: no level files left by a run that was killed
    rm -f "${gamedir:?}"/[0-9]*wizard*
    ( cd "$gamedir" && exec env -u NETHACKOPTIONS HACKDIR="$gamedir" \
        ASAN_OPTIONS=detect_leaks=0 \
        UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 \
        "$prog" ) || failures="$failures $t"
    count=$((count + 1))
done

if [ -n "$failures" ]; then
    echo "gametest: FAILED:$failures"
    exit 1
fi
echo "gametest: all $count test programs passed"
