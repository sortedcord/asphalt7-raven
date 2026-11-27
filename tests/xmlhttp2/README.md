# Native XHR2 fixture

From the Raven checkout (`raven/` in this project), provision the installer component and build Raven:

```sh
mkdir -p ../../work/tmp
export TMPDIR=$PWD/../../work/tmp
python3 scripts/provision-installer.py --output components/installer
cmake --build build -j6
```

Start the loopback server in another terminal with `python3 tests/xmlhttp2/server.py 39047`, run `tests/xmlhttp2/run.sh`, then stop the server.

The fixture uses a fresh Raven prefix and reserves a second loopback port without listening on it. It verifies the actual `CoCreateInstanceFromApp` activation, both MSXML 6 HTTP classes, COM identity, worker-thread callback ordering, relative redirects, headers, cookie round trip and transmission, upload and custom response streams, DNS and refused-connection HRESULTs, and abort from a callback. A failed assertion is returned as the corresponding line in `fixture.c`.
