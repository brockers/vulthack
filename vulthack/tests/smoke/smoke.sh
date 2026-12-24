#!/bin/sh
# Scripted test run of the whole game under a virtual display.
#
#   smoke.sh [scenario ...]      run the named scenarios (default: all)
#
# Builds a copy of the tree with the sanitizers on, installs it under
# build/, and plays each scenarios/*.smoke against it with Xvfb and xdotool.
# A scenario fails if a check in it fails, if the game crashes, hangs or
# exits with the wrong status, or if a sanitizer or the game reports a bug.
#
# Environment:
#   SMOKE_DIR        where to build and run (default: build/ beside this file)
#   SMOKE_SANITIZE   0 to build without the sanitizers
#   SMOKE_NOBUILD    1 to reuse what the last run built
#   SMOKE_BUILDONLY  1 to build and install the copy and stop there (the
#                    tests in ../game use it)
#   SMOKE_DISPLAY    X display number to use (default: 97)
#   SMOKE_SHOW       1 to watch: the display is a window on your desktop
#                    (Xephyr) instead of an invisible one (Xvfb).  Keep
#                    your own pointer out of that window while it runs.
#
# See README beside this file.

here=$(cd "$(dirname "$0")" && pwd)
top=$(cd "$here/../../.." && pwd)
work=${SMOKE_DIR:-$here/build}
disp=${SMOKE_DISPLAY:-97}

die() { echo "smoke: $*" >&2; exit 2; }

case "$work" in
    /*) ;;
    *) die "SMOKE_DIR must be an absolute path" ;;
esac

src=$work/src
inst=$work/inst
gamedir=$inst/games/lib/nethackdir
out=$work/out
home=$work/home
log=$gamedir/vulthack_log.txt

# ---------------------------------------------------------------- tools

missing=
tools="cc make bison flex pkg-config tar"
xserver=Xvfb
[ "${SMOKE_SHOW:-0}" = 1 ] && xserver=Xephyr
[ "${SMOKE_BUILDONLY:-0}" = 1 ] || tools="$xserver xdotool $tools"
for tool in $tools; do
    command -v $tool >/dev/null 2>&1 || missing="$missing $tool"
done
[ -z "$missing" ] || die "missing tools:$missing (see README.md)"
pkg-config --exists sdl3 sdl3-ttf sdl3-mixer ||
    die "the SDL 3 development files are not installed here (sdl3, sdl3-ttf, sdl3-mixer): run this in the build container"

# ---------------------------------------------------------------- build

build() {
    mkdir -p "$src" || die "cannot create $src"

    # copy the sources, keeping their times so that make only rebuilds
    # what has changed.  In a git checkout take the files git knows about
    # or would add, which leaves out anything built in the tree itself.
    echo "smoke: copying sources to $src"
    if (cd "$top" && git rev-parse --git-dir >/dev/null 2>&1); then
        (cd "$top" && git ls-files -co --exclude-standard -- nethack vulthack |
            while IFS= read -r f; do
                if [ -e "$f" ] || [ -L "$f" ]; then printf '%s\n' "$f"; fi
            done | tar -cf - -T -) | tar -xf - -C "$src" || die "copy failed"
    else
        (cd "$top" && tar -cf - --exclude='*.o' --exclude='tests/smoke/build' nethack vulthack) |
            tar -xf - -C "$src" || die "copy failed"
    fi

    san=
    if [ "${SMOKE_SANITIZE:-1}" != 0 ]; then
        san="USE_ASAN=1 USE_UBSAN=1"
    fi

    echo "smoke: building (log: $work/build.log)"
    (
        cd "$src/nethack" || exit 1
        if [ ! -f Makefile ] || [ sys/unix/hints/linux-vulthack -nt Makefile ]; then
            (cd sys/unix && sh setup.sh hints/linux-vulthack) || exit 1
        fi
        make $san PREFIX="$inst" install
    ) > "$work/build.log" 2>&1 || {
        tail -20 "$work/build.log"
        die "build failed"
    }
}

mkdir -p "$work" "$out" || die "cannot create $work"
if [ "${SMOKE_NOBUILD:-0}" = 1 ] && [ -x "$gamedir/vulthack" ]; then
    echo "smoke: reusing the game in $inst"
else
    build
fi
[ -x "$gamedir/vulthack" ] || die "no game in $gamedir"
[ "${SMOKE_BUILDONLY:-0}" = 1 ] && exit 0

# everybody may use wizard mode in this copy
sed -i 's/^WIZARDS=.*/WIZARDS=*/' "$gamedir/sysconf"
cp "$here"/data/*.lua "$gamedir/" || die "cannot install the test data"

# ---------------------------------------------------------------- display

game_pid=
if [ $xserver = Xephyr ]; then
    # a window on the desktop this was started from
    Xephyr :$disp -screen 1280x900 -nolisten tcp -no-host-grab \
        -title "Vulthack scripted run" >"$work/xvfb.log" 2>&1 &
else
    Xvfb :$disp -screen 0 1280x900x24 -nolisten tcp >"$work/xvfb.log" 2>&1 &
fi
xvfb_pid=$!
trap 'kill $game_pid $xvfb_pid 2>/dev/null' EXIT INT TERM
export DISPLAY=:$disp
i=0
until xdotool getdisplaygeometry >/dev/null 2>&1; do
    i=$((i + 1))
    if [ $i -ge 50 ] || ! kill -0 $xvfb_pid 2>/dev/null; then
        die "$xserver did not start on display :$disp (see $work/xvfb.log; SMOKE_DISPLAY picks another)"
    fi
    sleep 0.1
done

# ---------------------------------------------------------------- one scenario

fail() {
    echo "  FAIL $name:$lineno: $*"
    failed=1
}

game_running() {
    [ -n "$game_pid" ] && kill -0 "$game_pid" 2>/dev/null
}

# the game's window: sets wid, X, Y, WIDTH, HEIGHT
window_geometry() {
    wid=$(xdotool search --onlyvisible --name . 2>/dev/null | head -1)
    [ -n "$wid" ] || return 1
    WIDTH=
    eval "$(xdotool getwindowgeometry --shell "$wid" 2>/dev/null)"
    [ -n "$WIDTH" ]
}

# the pixel at the middle of the map square that is dx east and dy south
# of the square the view is centred on, which is where the hero stands
map_pixel() {
    window_geometry || return 1
    px=$((X + WIDTH / 2 + 56 * ($1 - $2)))
    py=$((Y + HEIGHT / 2 + 22 * ($1 + $2)))
}

# wait until the log has a new line with this text in it; $2 is how many
# seconds to wait
wait_for() {
    tries=0
    while :; do
        if [ -f "$log" ]; then
            hit=$(tail -n +$((mark + 1)) "$log" | grep -n -F -m1 -- "$1" | cut -d: -f1)
            if [ -n "$hit" ]; then
                mark=$((mark + hit))
                return 0
            fi
        fi
        tries=$((tries + 1))
        [ $tries -lt $((${2:-20} * 10)) ] || return 1
        if ! game_running; then
            # it has gone; give its last lines a moment to land, then give up
            [ $tries -gt 5 ] && return 1
        fi
        sleep 0.1
    done
}

run_scenario() {
    file=$1
    name=$(basename "$file" .smoke)
    failed=0
    lineno=0
    mark=0

    # a clean slate: no saved games or levels, no log, a home of its own
    rm -rf "${home:?}"
    rm -f "${gamedir:?}"/save/* "${log:?}" "${gamedir:?}"/[0-9]*wizard* \
        "${gamedir:?}"/[0-9]*Smoke*
    mkdir -p "$home/.config/vulthack" "$gamedir/save"
    cp "$here/data/vulthack.conf" "$home/.config/vulthack/vulthack.conf"
    cp "$here/data/nethackrc" "$home/.nethackrc"
    : > "$out/$name.stdout"
    : > "$out/$name.stderr"

    printf '== %s\n' "$name"

    while IFS= read -r line || [ -n "$line" ]; do
        lineno=$((lineno + 1))
        set -f; set -- $line; set +f
        cmd=$1
        [ $# -gt 0 ] && shift
        case "$cmd" in
            ''|'#'*) ;;
            start)
                # start [arguments for the game]
                # SDL prefers Wayland where there is a session of it, which
                # would put the window on the desktop of whoever runs this
                # and not on the virtual display
                ( cd "$gamedir" && exec env -u NETHACKOPTIONS -u XDG_CONFIG_HOME \
                    -u WAYLAND_DISPLAY HOME="$home" \
                    SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy HACKDIR="$gamedir" \
                    ASAN_OPTIONS=detect_leaks=0:abort_on_error=0 \
                    UBSAN_OPTIONS=print_stacktrace=1 \
                    ./vulthack "$@" ) >>"$out/$name.stdout" 2>>"$out/$name.stderr" &
                game_pid=$!
                i=0
                until window_geometry; do
                    i=$((i + 1))
                    if [ $i -gt 150 ] || ! game_running; then
                        fail "the game's window did not appear"
                        break
                    fi
                    sleep 0.1
                done
                # the pointer over the window, or the map scrolls
                window_geometry && xdotool mousemove $((X + WIDTH / 2)) $((Y + HEIGHT / 3))
                ;;
            begin)  # begin: leave the title screen and wait for the game to greet us
                i=0
                until wait_for "to NetHack!" 1; do
                    i=$((i + 1))
                    if [ $i -gt 40 ] || ! game_running; then
                        fail "the game did not start"
                        break
                    fi
                    xdotool key Return
                done ;;
            key)    xdotool key --delay 60 "$@" ;;
            type)   xdotool type --delay 60 "$*" ;;
            sleep)  sleep "$1" ;;
            click)  # click DX DY: left-click a map square near the hero
                map_pixel "$1" "$2" && xdotool mousemove $px $py sleep 0.2 click 1 ||
                    fail "no window to click in" ;;
            travel) # travel DX DY: the same, and wait until the hero has
                    # stopped: a key sent while she travels stops her and is lost
                if map_pixel "$1" "$2" && xdotool mousemove $px $py sleep 0.2 click 1; then
                    wait_for "travel ended" 20 || fail "the travel did not end"
                else
                    fail "no window to click in"
                fi ;;
            rclick) map_pixel "$1" "$2" && xdotool mousemove $px $py sleep 0.2 click 3 ||
                    fail "no window to click in" ;;
            point)  map_pixel "$1" "$2" && xdotool mousemove $px $py ||
                    fail "no window to point at" ;;
            clickat) # clickat X Y: left-click a pixel of the game's window
                window_geometry && xdotool mousemove $((X + $1)) $((Y + $2)) sleep 0.2 click 1 ||
                    fail "no window to click in" ;;
            rclickat) # rclickat X Y: the same with the right button
                window_geometry && xdotool mousemove $((X + $1)) $((Y + $2)) sleep 0.2 click 3 ||
                    fail "no window to click in" ;;
            resize) window_geometry && xdotool windowsize "$wid" "$1" "$2" ||
                    fail "no window to resize" ;;
            shot)   if command -v import >/dev/null 2>&1; then
                        import -window root "$out/$name-$1.png" 2>/dev/null
                    fi ;;
            level)  # level NAME: play on data/NAME.lua (wizard mode)
                xdotool key --delay 60 braceleft
                sleep 0.5
                xdotool type --delay 60 "$1"
                xdotool key --delay 60 Return
                sleep 1 ;;
            lua)    # lua NAME: run data/NAME.lua (wizard mode)
                xdotool key --delay 60 ampersand
                sleep 0.5
                xdotool type --delay 60 "$1"
                xdotool key --delay 60 Return ;;
            hero)   # hero X Y: the hero must be on this square (wizard mode)
                xdotool key --delay 60 ampersand
                sleep 0.5
                xdotool type --delay 60 vsmoke_where
                xdotool key --delay 60 Return
                if wait_for "SMOKE hero at " 10; then
                    at=$(sed -n "${mark}p" "$log" | sed 's/.*SMOKE hero at \([0-9,]*\).*/\1/')
                    [ "$at" = "$1,$2" ] || fail "the hero is at $at, not $1,$2"
                else
                    fail "could not ask where the hero is"
                fi ;;
            wait)   # wait TEXT: a new line with TEXT in it must appear in the log
                wait_for "$*" || fail "did not see: $*" ;;
            refute) # refute TEXT: TEXT must not be in the log so far
                if [ -f "$log" ] && grep -q -F -- "$*" "$log"; then
                    fail "saw: $*"
                fi ;;
            saved)  # saved: there must be a saved game
                ls "$gamedir"/save/* >/dev/null 2>&1 || fail "no saved game" ;;
            homefile)  # homefile PATH: a PNG file in the test's home directory
                if [ "$(head -c 4 "$home/$1" 2>/dev/null | tr -d '\211\r\n')" != PNG ]; then
                    fail "no picture $1 in the home directory"
                fi ;;
            exit)   # exit [STATUS]: the game must end, with this status
                i=0
                while game_running; do
                    i=$((i + 1))
                    if [ $i -gt 150 ]; then
                        fail "the game is still running"
                        kill -9 "$game_pid" 2>/dev/null
                        break
                    fi
                    sleep 0.1
                done
                wait "$game_pid" 2>/dev/null
                status=$?
                game_pid=
                [ "$status" = "${1:-0}" ] || fail "the game ended with status $status, not ${1:-0}"
                ;;
            *)  fail "unknown scenario command: $cmd" ;;
        esac
        # a check that failed ends the scenario; the checks below still run
        [ $failed = 0 ] || break
    done < "$file"

    if game_running; then
        if [ $failed = 0 ]; then
            lineno=end
            fail "the game is still running at the end of the scenario"
        fi
        command -v import >/dev/null 2>&1 && import -window root "$out/$name-failed.png" 2>/dev/null
        kill -9 "$game_pid" 2>/dev/null
        wait "$game_pid" 2>/dev/null
    fi
    game_pid=
    lineno=end

    # whatever the scenario checked: no sanitizer reports, no bug reports
    if grep -q -E 'ERROR: (Address|Leak|UndefinedBehavior)Sanitizer|runtime error:' "$out/$name.stderr"; then
        fail "sanitizer report (see $out/$name.stderr):"
        grep -E -m3 'Sanitizer|runtime error:' "$out/$name.stderr" | sed 's/^/       /'
    fi
    for bad in "Unknown command" "Program in disorder" "impossible" "panic"; do
        if grep -q -i -F -- "$bad" "$log" "$out/$name.stdout" "$out/$name.stderr" 2>/dev/null; then
            fail "the game said \"$bad\":"
            grep -h -i -F -m3 -- "$bad" "$log" "$out/$name.stdout" "$out/$name.stderr" 2>/dev/null |
                cut -c1-160 | sed 's/^/       /'
        fi
    done
    cp "$log" "$out/$name.log" 2>/dev/null

    if [ $failed = 0 ]; then
        echo "ok   $name"
    else
        echo "FAIL $name   (output in $out/$name.*)"
        failures="$failures $name"
    fi
}

# ---------------------------------------------------------------- run them

failures=
count=0
if [ $# -eq 0 ]; then
    set -- "$here"/scenarios/*.smoke
fi
for s in "$@"; do
    [ -f "$s" ] || s=$here/scenarios/$s.smoke
    [ -f "$s" ] || die "no such scenario: $s"
    run_scenario "$s"
    count=$((count + 1))
done

kill $xvfb_pid 2>/dev/null
trap - EXIT

if [ -n "$failures" ]; then
    echo "smoke: FAILED:$failures"
    exit 1
fi
echo "smoke: all $count scenarios passed"
