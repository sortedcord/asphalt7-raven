#!/bin/sh
# Build and run the x64 WinRT services fixture against the current Raven build.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
raven=${RAVEN_DIR:-$root/raven}
cmake --build "$raven/build" -j6 --target xaml_component raven
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT HUP INT TERM
export RAVEN_PREFIX="${RAVEN_PREFIX:-$root/prefix}"
for fixture in services_test network_popups_test settings_test; do
    "${CC_MINGW64:-x86_64-w64-mingw32-gcc}" -std=gnu17 -Wall -Wno-unused-parameter -Wno-unused-const-variable \
        -O2 -nostdlib -ffreestanding -fno-builtin -Wl,--entry,raven_entry,--no-insert-timestamp \
        -o "$scratch/$fixture.exe" "$root/tests/services/$fixture.c" \
        "$raven/native/guest/raven-dwrite/crt.c" -lruntimeobject -lole32 -lkernel32 -lgcc
    fixture_prefix=$RAVEN_PREFIX
    phases=single
    if [ "$fixture" = settings_test ]; then
        fixture_prefix="$scratch/settings-prefix"
        phases='w r c'
    fi
    for phase in $phases; do
        if ! RAVEN_PREFIX="$fixture_prefix" "$raven/build/native/raven" --run-process --execution=native --timeout-ms=30000 \
            "$scratch/$fixture.exe" -- "$phase" > "$scratch/run.log" 2>&1 || ! grep -q 'Native entry returned 0 ' "$scratch/run.log"; then
            grep -a '^' "$scratch/run.log" >&2
            printf '%s (%s) failed; a nonzero native entry value identifies the assertion line.\n' "$fixture" "$phase" >&2
            exit 1
        fi
        printf '%s (%s): ' "$fixture" "$phase"
        grep 'Native entry returned 0 ' "$scratch/run.log"
    done
done
