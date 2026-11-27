#!/bin/sh
# Run against the already started loopback fixture server (see README.md).
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
raven=${RAVEN_DIR:-$root/raven}
export TMPDIR=${TMPDIR:-$root/build/tmp}
mkdir -p "$TMPDIR"
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT HUP INT TERM
curl --noproxy '*' -fsS --retry 4 --retry-connrefused http://127.0.0.1:39047/ready >/dev/null
"${CC_MINGW64:-x86_64-w64-mingw32-gcc}" -std=gnu11 -O2 -Wall -Wextra -DCONST_VTABLE -nostdlib -ffreestanding \
    -Wl,--entry,raven_entry,--no-insert-timestamp -o "$scratch/fixture.exe" "$here/fixture.c" \
    -lole32 -lshlwapi -lkernel32 -lmsvcrt -lgcc
# Reserve the refusal port without listening, and use a fresh prefix so a stale system32 copy cannot mask the build.
python3 - "$raven/build/native/raven" "$scratch" <<'PY'
import os
import pathlib
import socket
import subprocess
import sys

raven, scratch = sys.argv[1:]
with socket.socket() as reserved:
    reserved.bind(('127.0.0.1', 0))
    url = f'http://127.0.0.1:{reserved.getsockname()[1]}/'
    work = pathlib.Path(scratch)
    for mode in ('default', 'network-off'):
        prefix = work / mode
        if mode == 'network-off':
            prefix.mkdir()
            (prefix / 'sandbox.conf').write_text('network off\n')
        result = subprocess.run([raven, '--run-process', '--execution=native', '--timeout-ms=30000',
                                 str(work / 'fixture.exe'), '--', url], cwd=work,
                                env={**os.environ, 'RAVEN_PREFIX': str(prefix)},
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        print(f'{mode}:')
        print(result.stdout.decode(errors='replace'), end='')
        if result.returncode != 0 or b'Native entry returned 0 ' not in result.stdout:
            sys.exit('Fixture failed; a nonzero native entry value identifies the assertion line in fixture.c.')
PY
