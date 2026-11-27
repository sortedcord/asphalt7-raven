#!/bin/sh
# Unpacks the Asphalt 7 package and adds what Windows would provide around it.
# Usage: scripts/prepare-game.sh GAMELOFTSA.Asphalt7HeatByGameloft_1.0.2.3_x64__0pp20fcewvvtj.Appx
set -eu
. "$(dirname -- "$0")/common.sh"
package=${1:-}
[ -f "$package" ] || fail "give the path of the .Appx package"
[ -e "$GAME_DIR" ] && fail "$GAME_DIR already exists, remove it first"
mkdir -p "$WORK_DIR"

say "Unpacking the package"
unzip -q "$package" -d "$GAME_DIR"
grep -q 'Name="GAMELOFTSA.Asphalt7HeatByGameloft"' "$GAME_DIR/AppxManifest.xml" || fail "this is not the Asphalt 7 package"
grep -q 'ProcessorArchitecture="x64"' "$GAME_DIR/AppxManifest.xml" || fail "the x64 package is needed"

say "Fixing file names"
# A package stores its file names URL-encoded and Windows decodes them when it installs the package; unzip does not. Windows also
# ignores the case of names, so folders whose names differ only by case are one folder there.
python3 - "$GAME_DIR" <<'PY'
import os, shutil, sys, urllib.parse
root = sys.argv[1]
for top, folders, files in os.walk(root, topdown=False):
    for name in folders + files:
        if '%' in name and urllib.parse.unquote(name) != name:
            os.rename(os.path.join(top, name), os.path.join(top, urllib.parse.unquote(name)))
def merge(top):
    seen = {}
    for name in sorted(os.listdir(top)):
        path = os.path.join(top, name)
        if not os.path.isdir(path):
            continue
        key = name.lower()
        if key in seen:
            for item in os.listdir(path):
                target = os.path.join(seen[key], item)
                if not os.path.exists(target):
                    shutil.move(os.path.join(path, item), target)
            shutil.rmtree(path)
        else:
            seen[key] = path
    for name in os.listdir(top):
        if os.path.isdir(os.path.join(top, name)):
            merge(os.path.join(top, name))
merge(root)
PY

say "Adding the Visual C++ 2012 runtime"
# The Store installed it as the Microsoft.VCLibs.110.00 framework package; the same DLLs come with Microsoft's redistributable.
redist="$WORK_DIR/vcredist_x64.exe"
[ -f "$redist" ] || curl -fL -o "$redist" \
	https://download.microsoft.com/download/1/6/B/16B06F60-3B20-4FF2-B699-5E9B7962F9AE/VSU_4/vcredist_x64.exe
echo "681be3e5ba9fd3da02c09d7e565adfa078640ed66a0d58583efad2c1e3cc4064  $redist" | sha256sum -c --quiet
rm -rf "$WORK_DIR/vcredist" && mkdir -p "$WORK_DIR/vcredist"
cabextract -q -d "$WORK_DIR/vcredist" "$redist"
cabextract -q -d "$WORK_DIR/vcredist" "$WORK_DIR/vcredist/a2"
for name in msvcr110 msvcp110 vccorlib110; do
	cp "$WORK_DIR/vcredist/F_CENTRAL_${name}_x64" "$GAME_DIR/$name.dll"
done

say "Adding XInput"
# Game controllers: XInput 1.4 over the controllers Raven reads from the host (see shims/xinput1_4.c).
x86_64-w64-mingw32-gcc -pipe -shared -O2 -nostdlib -Wl,--entry,DllMain -o "$GAME_DIR/xinput1_4.dll" \
	"$ROOT/shims/xinput1_4.c" "$ROOT/shims/xinput1_4.def" -lkernel32

# The game limits itself to 40 fps on Windows PCs; the setup sets FPS_LIMIT from local.conf, 67 by default (see scripts/set-fps-limit.sh).
"$ROOT/scripts/set-fps-limit.sh"

say "The game is ready in $GAME_DIR. Start it with scripts/play.sh"
