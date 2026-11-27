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

## The controller does nothing

Run the game with `RAVEN_TRACE_GAMEPAD=1 ./scripts/play.sh`: Raven prints a line for each controller it opens. If none shows, check
that your user can read the controller's device: `ls -l /dev/input/event*` and `cat /proc/bus/input/devices`. Most desktops give the
logged-in user access to controllers; otherwise add the user to the `input` group. A controller is looked for again every second, so
one connected while the game runs is found. If the menu cursor moves far too fast, the frame rate limit is off: set one with
`scripts/set-fps-limit.sh`.

## A provisioner fails with "No space left on device"

The provisioners unpack large archives into the temporary folder. The scripts use `work/tmp`. When building by hand, set `TMPDIR` to a
folder with a few GB of free space.

## Nothing happens on the title screen

The title screen takes about 20 seconds to accept input after the first frame. Keys pressed while the game is still loading are
dropped.

## Starting over

The saves are in the prefix. Remove `prefix/` to start with a fresh profile.
