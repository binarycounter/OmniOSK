#!/bin/sh
# The keyboard opens by itself when the application starts text input, and stays off the text field.
set -eu
library=$1
app=$2
python=$3
checker=$4
image=${TMPDIR:-/tmp}/omni-osk-auto-open-$$.ppm
trap 'rm -f "$image"' EXIT

# keyboard_at_bottom AUTO_OPEN TEXT_Y
keyboard_at_bottom() {
    OMNI_AUTO_OPEN=$1 SDL_VIDEODRIVER=dummy LD_PRELOAD="$library" "$app" \
        --duration-ms 300 --text-y "$2" --screenshot "$image" >/dev/null || exit $?
    "$python" "$checker" renderer "$image" lower 8 2>/dev/null
}

keyboard_at_bottom 1 10 || { echo "didn't open when text input started"; exit 1; }
if keyboard_at_bottom 0 10; then echo "opened without OMNI_AUTO_OPEN"; exit 1; fi
if keyboard_at_bottom 1 400; then echo "stayed on top of the text field"; exit 1; fi
