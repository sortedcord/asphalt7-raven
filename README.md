<p align="center">
  <img src="media/logo.png" alt="Asphalt 7 on Raven" width="180">
</p>

<h1 align="center">Asphalt 7 on Linux with Raven</h1>

<p align="center">Run <b>Asphalt 7: Heat</b> for Windows 8 natively on Linux, with no virtual machine.</p>

<p align="center">
  <a href="media/demo.mp4"><img src="media/demo.jpg" alt="Launching Asphalt 7 and starting a race (click to watch)" width="720"></a>
  <br>
  <a href="media/demo.mp4">Watch the demo: launching the game and starting a race</a>
</p>

Asphalt 7 was a Windows 8 Store app. It was pulled from the Store years ago, and the only copies left are the archived app packages kept by the
community. On Windows it now takes a manual sideloading procedure to install. This project runs the same package on Linux instead, using
[Raven](https://github.com/mirkobrombin/raven), a runtime that runs Windows programs directly on the CPU in a sandbox.

Raven runs desktop Windows programs but did not support Windows 8 Store apps, which are built on the Windows Runtime and its XAML
framework. This project adds that support to Raven, as a patch, and provides scripts to set up the game.

## Status

The game is playable: it starts, reaches the menus and runs races with sound.

| Area | Status |
|---|---|
| Startup, loading and splash screens | Works |
| Menus, car selection and sponsors | Works |
| Racing (keyboard and mouse) | Works |
| Game controllers | Works, with rumble; tested with an Xbox Wireless Controller over Bluetooth |
| Sound and music | Works |
| Saving progress and settings | Works |
| Full version (no trial limits) | Reported as licensed, not tested in depth |
| Online features (Xbox Live, leaderboards, multiplayer, ads) | Not available, the services are offline |
| Live tiles and notifications | Silently ignored |
| Stability | About 1 in 6 test sessions crashes at a random point |

See [docs/compatibility.md](docs/compatibility.md) for the details.

## Performance

Tested on a laptop with an Intel Core Ultra 5 225H, its integrated Intel Arc graphics, 16 GB of RAM and a 60 Hz screen, running Arch
Linux with Mesa 26 and a Wayland desktop, with the game fullscreen at 1920x1200:

| Scene | Frame rate |
|---|---|
| Racing | 55 to 62 fps without a limit, about 57 with a limit of 60 |
| Menus | About 64 fps with the setup's limit of 67 |
| Loading screens | Short dips during loading |

The game limits itself to 40 fps on Windows PCs. The setup raises that limit to 67; `scripts/set-fps-limit.sh` sets another number,
`off` or `original` (40). Sound played without dropouts. More numbers and how they were measured are in
[docs/performance.md](docs/performance.md).

## What you need

- A 64-bit Linux system with a Wayland desktop and a Vulkan driver
- About 16 GB of free disk space and 30 to 60 minutes for the first build (most of it is Raven's build tree)
- The Asphalt 7 package for x64:
  `GAMELOFTSA.Asphalt7HeatByGameloft_1.0.2.3_x64__0pp20fcewvvtj.Appx`

This project does not include or download the game. You have to get the package yourself.

## Setup

```sh
git clone https://github.com/sortedcord/asphalt7-raven
cd asphalt7-raven

# 1. Install the build tools (the script prints the packages for your distribution)
./scripts/check-dependencies.sh

# 2. Download Raven, apply the patch and build it
./scripts/setup-raven.sh

# 3. Unpack the game package
./scripts/prepare-game.sh /path/to/GAMELOFTSA.Asphalt7HeatByGameloft_1.0.2.3_x64__0pp20fcewvvtj.Appx

# 4. Play
./scripts/play.sh
```

If a step fails, [docs/building.md](docs/building.md) has the same steps done by hand.

## Controls

The game accelerates by itself. Steer with the Left and Right arrow keys, or A and D. The in-game tutorial shows the other keys. Menus
work with the mouse.

A game controller works too: connect it before or while the game runs. Your user needs read access to the controller's device in
`/dev/input`, which most desktops give to the logged-in user.

For fullscreen, use your desktop's fullscreen shortcut on the game window.

## Documentation

- [How it works](docs/how-it-works.md)
- [What was added to Raven](docs/raven-changes.md)
- [Compatibility details](docs/compatibility.md)
- [Performance](docs/performance.md)
- [Building by hand](docs/building.md)
- [Automated testing](docs/testing.md)
- [Troubleshooting](docs/troubleshooting.md)

## Credits

- **Gameloft** made Asphalt 7: Heat.
- **Mirko Brombin** created [Raven](https://github.com/mirkobrombin/raven), which this project builds on.
- **The Asphalt 7 Resurrect project** archived the Windows 8 packages and wrote the original Windows install guide.
- **[DXVK](https://github.com/doitsujin/dxvk)** (Philip Rebohle and contributors) translates the game's Direct3D 11 to Vulkan.
- **[windows-rs](https://github.com/microsoft/windows-rs)** (Microsoft) publishes the Windows Runtime metadata that the interface tables
  were generated from.
- **[dnfile](https://github.com/malwarefrank/dnfile)** reads that metadata.
- **[MinGW-w64](https://www.mingw-w64.org/)** compiles the Windows side of the code.
- The Windows Runtime support was written with the help of AI coding assistants (Claude and GPT).

## License

The scripts, documentation and the patch to Raven are released under the MIT license, the same license as Raven. See
[LICENSE](LICENSE). Asphalt 7 is the property of Gameloft and is not part of this project.
