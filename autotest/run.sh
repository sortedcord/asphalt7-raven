#!/bin/sh
# Plays an autoplay script (race.txt by default) and reports the frame rate, audio underruns and crashes.
# Usage: autotest/run.sh [SCRIPT] [LOG]
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
script=${1:-$here/race.txt}
log=${2:-$here/last.log}
. "$here/../scripts/common.sh"
RAVEN_BACKTRACE=1 RAVEN_TRACE_AUDIO=1 RAVEN_TRACE_DWRITE=1 timeout 300 "$ROOT/scripts/play.sh" --autoplay "$script" > "$log" 2>&1
echo "frames per second (last 6 reports): $(grep -a 'frames per second' "$log" | tail -6 | awk '{print $NF}' | tr '\n' ' ')"
echo "audio underruns: $(grep -a -c 'audio: underflow' "$log")"
grep -a -m1 "unhandled exception" "$log" || echo "no crash"
for shot in "$GAME_DIR"/*.bmp; do
	[ -f "$shot" ] && mv "$shot" "$here/"
done
exit 0
