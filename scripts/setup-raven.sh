#!/bin/sh
# Downloads Raven at the commit the patch was made for, applies the patch, provisions the components the game needs and builds it.
set -eu
. "$(dirname -- "$0")/common.sh"
"$ROOT/scripts/check-dependencies.sh" >/dev/null || fail "dependencies are missing, run scripts/check-dependencies.sh"
mkdir -p "$WORK_DIR/tmp"
# The provisioners unpack large archives; a work directory of the project's own avoids filling a small /tmp.
export TMPDIR="$WORK_DIR/tmp"

if [ ! -d "$RAVEN_DIR/.git" ]; then
	say "Downloading Raven"
	git clone "$RAVEN_REPOSITORY" "$RAVEN_DIR"
fi
cd "$RAVEN_DIR"
if ! git diff --quiet || [ -n "$(git status --porcelain)" ]; then
	say "Raven already has changes, keeping them"
else
	git checkout -q "$RAVEN_COMMIT"
	say "Applying the patch"
	git apply --whitespace=nowarn "$ROOT/patches/raven.patch"
fi

say "Provisioning components (this downloads and builds several libraries)"
python3 scripts/provision-rtl.py --output components/rtl
python3 scripts/provision-controls.py --output components/controls
python3 scripts/provision-installer.py --output components/installer
python3 scripts/provision-graphics.py --destination components/graphics

say "Building Raven"
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo \
	-DRAVEN_RTL_COMPONENT_PATH="$RAVEN_DIR/components/rtl/raven-rtl.dll" \
	-DRAVEN_CONTROLS_COMPONENT_DIR="$RAVEN_DIR/components/controls" \
	-DRAVEN_INSTALLER_COMPONENT_DIR="$RAVEN_DIR/components/installer" \
	-DRAVEN_DXVK_PE64_DIR="$RAVEN_DIR/components/graphics/dxvk/pe64" \
	-DRAVEN_DXVK_PE32_DIR="$RAVEN_DIR/components/graphics/dxvk/pe32" \
	-DRAVEN_VKD3D_PE64_DIR="$RAVEN_DIR/components/graphics/vkd3d-proton/pe64"
cmake --build build -j"$(nproc)"
say "Raven is built in $RAVEN_DIR/build"
