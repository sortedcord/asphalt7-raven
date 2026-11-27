# Automated testing

## Autoplay

The XAML runtime can play a script of input instead of a person. A script is a text file with one action per line. Each action starts
with a time in seconds, counted from the game's first frame:

```text
# comment
25 click 640 650     # left click at x 640, y 650 of the 1280x720 window
40 key 37            # press and release a key (Windows virtual key code, decimal; 37 is the Left arrow)
80 shot race1        # save the current frame as race1.bmp next to the game executable
121 quit             # end the game
```

Run a script with:

```sh
./scripts/play.sh --autoplay autotest/race.txt
```

The game reads the script from `autoplay.txt` next to its executable. `play.sh` copies it there and removes it afterwards. Without that
file nothing is automated.

## The race test

`autotest/race.txt` goes from launch to the tutorial race in Hawaii: it taps the title screen, opens quick play, accepts the tutorial,
selects the car, skips the sponsor offer, and then lets the car drive for 40 seconds, taking three screenshots. The race accelerates by
itself.

```sh
./autotest/run.sh
```

prints the frame rate, the audio underruns and the first crash, if any, and moves the screenshots into `autotest/`. The full log is in
`autotest/last.log`. A run takes about two minutes, and the game window opens during it.

The menu timings in the script assume a fresh prefix with no saved progress. With a saved profile the title screen and menus can differ.

## Component tests

`tests/services` and `tests/xmlhttp2` test the Windows Runtime classes and `IXMLHTTPRequest2` without the game, with small native
programs run under Raven. See the `run.sh` and `README.md` in each folder. They expect Raven in `raven/` (or `RAVEN_DIR`).

## Trace options

| Variable | Shows |
|---|---|
| `RAVEN_TRACE_DWRITE=1` | Messages of Raven's guest components, including `xaml:` lines: frame rate, missing methods, crashes in the game's code |
| `RAVEN_TRACE_AUDIO=1` | Audio underruns |
| `RAVEN_TRACE_GAMEPAD=1` | Each game controller found, with its button layout and whether it can rumble |
| `RAVEN_BACKTRACE=1` | A backtrace for a crash |
| `RAVEN_PROFILE=10` | Every 10 seconds, the Windows calls that took the most time |
| `RAVEN_TRACE_FAIL=1` | Every call that failed (slow) |
| `RAVEN_TRACE_API=1` | Every call (very slow) |
