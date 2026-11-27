# Troubleshooting

## The game crashes

Run it with backtraces and component messages:

```sh
RAVEN_BACKTRACE=1 RAVEN_TRACE_DWRITE=1 ./scripts/play.sh 2> crash.log
```

The line `raven: unhandled exception ... at ...` names the module and offset. Crashes at a random point during play are a known issue
(see [compatibility.md](compatibility.md)). Starting the game again usually works.

## The game is very slow

- Check that nothing connects to the game's local multiplayer port (TCP 7940): port scanners and service monitors make it stall. See
  [performance.md](performance.md).
- Make sure no `RAVEN_TRACE_*` variables are set except `RAVEN_TRACE_DWRITE`.
- Check that Vulkan works: `vulkaninfo --summary` should list your GPU and not only `llvmpipe`.

## `raven: missing PE module: ...`

A DLL is missing. `msvcr110.dll`, `msvcp110.dll`, `vccorlib110.dll` and `xinput1_4.dll` must be next to `A7_W8_XAML.exe`. Run
`scripts/prepare-game.sh` again on a fresh `game/` folder.

## A provisioner fails with "No space left on device"

The provisioners unpack large archives into the temporary folder. The scripts use `work/tmp`. When building by hand, set `TMPDIR` to a
folder with a few GB of free space.

## Nothing happens on the title screen

The title screen takes about 20 seconds to accept input after the first frame. Keys pressed while the game is still loading are
dropped.

## Starting over

The saves are in the prefix. Remove `prefix/` to start with a fresh profile.
