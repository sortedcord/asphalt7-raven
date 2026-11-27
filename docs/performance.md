# Performance

## Test system

| Part | Model |
|---|---|
| Laptop CPU | Intel Core Ultra 5 225H (14 cores) |
| Graphics | Intel Arc integrated graphics (Arrow Lake), Mesa 26.2 Vulkan driver |
| Memory | 16 GB |
| System | Arch Linux, kernel 7.3, Wayland compositor, PipeWire with the PulseAudio interface |
| Game window | 1280x720 |

## Results

| Scene | Frame rate | Notes |
|---|---|---|
| Loading screens | 10 to 35 fps | Dips while data loads |
| Menus | 37 fps | Steady |
| Racing | 37 fps | Steady, also with traffic and effects |

Audio: 0 or 1 underrun per two-minute run, which is not audible.

Every scene holds about 37 fps, so the limit appears to be the game's own frame pacing rather than the hardware or Raven. The CPU and GPU
are not saturated while racing.

## How it was measured

The XAML runtime reports the frames per second of `CompositionTarget.Rendering` every 5 seconds in Raven's trace. The automated test
in `autotest/` drives the game from launch into a race and collects those numbers along with audio underruns. See
[testing.md](testing.md).

## What changed the numbers

These changes were each needed to reach a steady 37 fps:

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
