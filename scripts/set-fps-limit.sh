#!/bin/sh
# Sets the game's frame rate limit.
# Usage: scripts/set-fps-limit.sh [FRAMES_PER_SECOND | off | original]
#   a number  that many frames per second at most; the default is FPS_LIMIT from local.conf, or 67
#   off       no limit: races are fastest, but menus run at hundreds of frames per second and the controller's cursor, which moves a step
#             each frame, becomes far too fast
#   original  40 fps, as Gameloft shipped the game for Windows PCs
# The limit is in the game's device profiles (data/DeviceConfig/DeviceConfig.xml), one for each class of Windows PC (win_1 to win_5).
set -eu
. "$(dirname -- "$0")/common.sh"
setting=${1:-${FPS_LIMIT:-67}}
case $setting in
	off) value=-1 ;;
	original) value=40 ;;
	*[!0-9]* | '' | 0) fail "the limit is off, original or a number of frames per second, not: $setting" ;;
	*) value=$setting ;;
esac
config="$GAME_DIR/data/DeviceConfig/DeviceConfig.xml"
[ -f "$config" ] || fail "$config is missing: prepare the game first (scripts/prepare-game.sh)"
python3 - "$config" "$value" <<'PY'
import re, sys
path, value = sys.argv[1], sys.argv[2]
text = open(path, encoding='utf-8', newline='').read()
count = 0
def device(match):
    global count
    block, found = re.subn(r'(<int\s+name="use_fps_limit"\s+value=")-?\d+(")', r'\g<1>' + value + r'\g<2>', match.group(0))
    count += found
    return block
text = re.sub(r'<device\s+name="win_\d+".*?</device>', device, text, flags=re.S)
if count == 0:
    sys.exit('error: no frame rate limit found in the Windows device profiles')
open(path, 'w', encoding='utf-8', newline='').write(text)
PY
case $value in
	-1) say "The frame rate limit is off" ;;
	*) say "The frame rate limit is $value fps" ;;
esac
