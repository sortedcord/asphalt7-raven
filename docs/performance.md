# Performance

## Test system

| Part | Model |
|---|---|
| Laptop CPU | Intel Core Ultra 5 225H (14 cores) |
| Graphics | Intel Arc integrated graphics (Arrow Lake), Mesa 26.2 Vulkan driver |
| Memory | 16 GB |
| System | Arch Linux, kernel 7.3, Wayland compositor, PipeWire with the PulseAudio interface |
| Screen | 1920x1200 at 60 Hz |

## Results

Fullscreen at 1920x1200:

| Scene | Limit 67 (the setup's default) | Limit 60 | No limit |
|---|---|---|---|
| Racing | Not measured | About 57 fps | 55 to 62 fps, mostly 58 to 60 |
| Menus | About 64 fps | About 57 fps | 130 to 600 fps |
| Loading screens | Dips while data loads | | |

With the limit as Gameloft shipped it (40 fps): 37 fps in every scene, in a 1280x720 window.

Audio: 0 or 1 underrun per two-minute run, which is not audible.

## The frame rate limit

The game reads a frame rate limit from its device profiles in `data/DeviceConfig/DeviceConfig.xml`. Every Windows PC profile (`win_1` to
`win_5`) sets `use_fps_limit` to 40; phones and tablets get 30. The limiter sleeps for what is left of the frame in whole milliseconds,
and the sleeps run a little long, which is why 40 shows as about 37.

`scripts/set-fps-limit.sh` changes the value in the Windows profiles:

```sh
./scripts/set-fps-limit.sh            # 67, the default of the setup (or FPS_LIMIT from local.conf)
./scripts/set-fps-limit.sh 60         # any other limit
./scripts/set-fps-limit.sh off        # no limit
./scripts/set-fps-limit.sh original   # 40 fps, as shipped
```

`FPS_LIMIT` in `local.conf` chooses the value `scripts/prepare-game.sh` sets. Measured in races (40 in a 1280x720 window, off fullscreen
at 1920x1200):

| Limit | Racing |
|---|---|
| 40 (original) | 37 fps |
| 60 | 48 to 54 fps |
| Off | 55 to 62 fps |

The limiter sleeps whole milliseconds (1000 / 67 is 14), and the sleeps run past their time, so a limit shows as a few frames per second
less: 67 holds about 64 fps.

The default is a limit rather than none because of the menus. Without a limit they are drawn hundreds of times a second, far more
often than a screen shows them, which costs power for nothing; and the controller's cursor in the menus moves a fixed step each frame,
so it becomes far too fast to use. With 67, the cursor's speed is fine. Races play at their normal speed with any of these limits.

## How it was measured

The XAML runtime reports the frames per second of `CompositionTarget.Rendering` every 5 seconds in Raven's trace. The automated test
in `autotest/` drives the game from launch into a race and collects those numbers along with audio underruns. See
[testing.md](testing.md).

## What changed the numbers

These changes were each needed to reach the game's own limit of 40 fps (37 measured):

| Change | Before | After |
|---|---|---|
| Swap chains with unspecified alpha drawn on the GPU instead of copied through the CPU | 7 fps in menus | 37 fps in menus |
| Timer-queue callbacks on pooled threads instead of a new thread each | 15 to 20 fps in races | 37 fps in races |
| `QueryPerformanceFrequency` answered in the guest | about 9 million runtime calls per 10 seconds | none |

The game's Concurrency Runtime creates and deletes a timer more than 300 times a second while racing. Starting a thread for each one
cost most of the frame time.

## Things that slow it down

- **Anything connecting to the game's local multiplayer port.** The game listens for local multiplayer on TCP port 7940 and waits for
  each connection to send a game message. A program on the same machine that connects to open ports (a port scanner, a service monitor)
  makes the game stall for seconds at a time. If the frame rate drops to below 1 fps in menus, check for such tools.
- **Raven's trace options.** `RAVEN_TRACE_FAIL` and `RAVEN_TRACE_API` print a line for many calls and lower the frame rate a lot.
- **Screen recording** with software encoding at full resolution competes with the game for the CPU.
