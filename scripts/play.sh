#!/bin/sh
# Starts Asphalt 7 under Raven.
# Usage: scripts/play.sh [--autoplay SCRIPT]   (see docs/testing.md for autoplay scripts)
set -eu
. "$(dirname -- "$0")/common.sh"
[ -x "$RAVEN_DIR/build/native/raven" ] || fail "Raven is not built yet, run scripts/setup-raven.sh"
[ -f "$GAME_DIR/A7_W8_XAML.exe" ] || fail "the game is not prepared yet, run scripts/prepare-game.sh"
if [ "${1:-}" = --autoplay ]; then
	[ -f "${2:-}" ] || fail "no autoplay script at ${2:-}"
	cp "$2" "$GAME_DIR/autoplay.txt"
	trap 'rm -f "$GAME_DIR/autoplay.txt"' EXIT
	shift 2
else
	rm -f "$GAME_DIR/autoplay.txt"
fi
mkdir -p "$PREFIX_DIR"
export RAVEN_PREFIX="$PREFIX_DIR"
export RAVEN_D3D_DIRECTORY="$RAVEN_DIR/components/graphics/dxvk/pe64"
cd "$GAME_DIR"
"$RAVEN_DIR/build/native/raven" --run-process --execution=native --timeout-ms=86400000 --desktop=wayland A7_W8_XAML.exe "$@"
