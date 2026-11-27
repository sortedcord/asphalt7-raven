# Shared settings of the scripts. Paths can be changed in local.conf at the top of the project (see docs/building.md).
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
[ -f "$ROOT/local.conf" ] && . "$ROOT/local.conf"
RAVEN_DIR=${RAVEN_DIR:-$ROOT/raven}
GAME_DIR=${GAME_DIR:-$ROOT/game}
PREFIX_DIR=${PREFIX_DIR:-$ROOT/prefix}
WORK_DIR=${WORK_DIR:-$ROOT/work}
# The game's frame rate limit: off, original (40) or a number (see scripts/set-fps-limit.sh).
FPS_LIMIT=${FPS_LIMIT:-off}
# The Raven commit the patch applies to.
RAVEN_REPOSITORY=https://github.com/mirkobrombin/raven
RAVEN_COMMIT=b672366d9df58765c86f7ca10c7253fa062b7755

say() { printf '\n==> %s\n' "$*"; }
fail() { printf 'error: %s\n' "$*" >&2; exit 1; }
