#!/bin/sh
set -eu
library=$1
app=$2
python=$3
checker=$4
image=${TMPDIR:-/tmp}/omni-osk-auto-open-$$.ppm
trap 'rm -f "$image"' EXIT

run() {
    auto=$1
    shift
    OMNI_AUTO_OPEN=$auto OMNI_MODE=buffered OMNI_CHARSETS=lower SDL_VIDEODRIVER=dummy LD_PRELOAD="$library" "$app" \
        --duration-ms 300 --screenshot "$image" "$@" >/dev/null
}

visible() {
    "$python" "$checker" renderer "$image" lower 8 "$1"
}

run 1 --text-y 10
visible bottom
run 1 --text-y 400
visible top
OMNI_WIDTH=0.35 run 1 --text-y 400
visible bottom
run 1 --text-y 10 --text-early
visible bottom
run 0 --text-y 400
visible none
run 0 --text-y 400 --events toggle
visible bottom
run 1 --text-y 10 --text-stop
visible none
run 1 --text-y 10 --text-repeat
visible none
run 1 --text-y 400 --text-stop --text-repeat
visible bottom
run 1 --text-y 10 --logical-size
visible bottom
run 1 --text-y 10 --letterbox
visible bottom
