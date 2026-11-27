# Building by hand

The scripts in `scripts/` do these steps. This page is for when a step fails, or to put things in other places.

## Paths

The scripts keep everything inside the project folder by default:

| Path | Contents |
|---|---|
| `raven/` | Raven's source and build (about 13 GB) |
| `game/` | The unpacked game (about 1.4 GB) |
| `prefix/` | The Windows prefix: the game's saves and settings |
| `work/` | Downloads and temporary files |

To use other places, create `local.conf` in the project folder:

```sh
RAVEN_DIR=/path/to/raven
GAME_DIR=/path/to/game
PREFIX_DIR=/path/to/prefix
WORK_DIR=/path/to/work
FPS_LIMIT=67         # the game's frame rate limit: a number, off or original (40)
```

## 1. Raven

```sh
git clone https://github.com/mirkobrombin/raven raven
cd raven
git checkout b672366d9df58765c86f7ca10c7253fa062b7755
git apply --whitespace=nowarn ../patches/raven.patch

export TMPDIR=$PWD/../work/tmp     # the provisioners need several GB of temporary space
mkdir -p "$TMPDIR"
python3 scripts/provision-rtl.py --output components/rtl
python3 scripts/provision-controls.py --output components/controls
python3 scripts/provision-installer.py --output components/installer
python3 scripts/provision-graphics.py --destination components/graphics

cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo \
	-DRAVEN_RTL_COMPONENT_PATH=$PWD/components/rtl/raven-rtl.dll \
	-DRAVEN_CONTROLS_COMPONENT_DIR=$PWD/components/controls \
	-DRAVEN_INSTALLER_COMPONENT_DIR=$PWD/components/installer \
	-DRAVEN_DXVK_PE64_DIR=$PWD/components/graphics/dxvk/pe64 \
	-DRAVEN_DXVK_PE32_DIR=$PWD/components/graphics/dxvk/pe32 \
	-DRAVEN_VKD3D_PE64_DIR=$PWD/components/graphics/vkd3d-proton/pe64
cmake --build build -j$(nproc)
```

The components:

| Component | Why the game needs it |
|---|---|
| `rtl` | Raven's heap and thread pool (patched) |
| `controls` | COM and the Windows Runtime class lookup (patched) |
| `installer` | `urlmon`, which `Windows.Foundation.Uri` needs, and `msxml3` with `IXMLHTTPRequest2` (patched) |
| `graphics` | DXVK, for Direct3D 11 |

After changing a file of a component, run its provisioner again and then `cmake --build build`. `raven-xaml` and the media components are
built by CMake directly.

## 2. The game

```sh
unzip GAMELOFTSA.Asphalt7HeatByGameloft_1.0.2.3_x64__0pp20fcewvvtj.Appx -d game
```

Then do what the Windows installer and the Store would have done:

1. **Decode file names.** A package stores names URL-encoded (`%20` for a space). About 130 shader files in `WP8/` have such names.
   Without decoding them, the car selection screen crashes because its shaders are missing.
2. **Merge folders that differ only by case.** The package has both `data/SWF` and `data/Swf`. Windows treats them as one folder. The
   game looks for files in `data/SWF`, and without the merge the splash screen crashes.
3. **Add the Visual C++ 2012 runtime.** The Store installed it as the `Microsoft.VCLibs.110.00` framework package. The same DLLs
   (`msvcr110.dll`, `msvcp110.dll`, `vccorlib110.dll`) come with Microsoft's Visual C++ 2012 Update 4 redistributable for x64.
   `cabextract` gets them out of it: they are inside the cabinet `a2` of the installer, as `F_CENTRAL_*_x64`. Copy them next to
   `A7_W8_XAML.exe`.
4. **Add `xinput1_4.dll`.** Raven has no XInput of its own. `shims/xinput1_4.c` is one over the controllers the patched Raven reads
   from the host; `shims/xinput1_4.def` gives its functions Windows' ordinals, by which the game imports them:
   `x86_64-w64-mingw32-gcc -pipe -shared -O2 -nostdlib -Wl,--entry,DllMain -o game/xinput1_4.dll shims/xinput1_4.c shims/xinput1_4.def -lkernel32`
5. **Raise the frame rate limit.** `scripts/set-fps-limit.sh` sets `use_fps_limit` in the `win_*` profiles of
   `data/DeviceConfig/DeviceConfig.xml` to 67, or to the value it is given. See [performance.md](performance.md).

## 3. Run

```sh
export RAVEN_PREFIX=$PWD/prefix
export RAVEN_D3D_DIRECTORY=$PWD/raven/components/graphics/dxvk/pe64
cd game
../raven/build/native/raven --run-process --execution=native --timeout-ms=86400000 --desktop=wayland A7_W8_XAML.exe
```

`--timeout-ms` is how long Raven lets the program run before it ends it.
