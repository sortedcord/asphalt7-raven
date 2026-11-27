# How it works

## The game

Asphalt 7: Heat for Windows 8 is a Windows Store app, packaged as an `.Appx` file. Inside the package is an ordinary 64-bit Windows
executable (`A7_W8_XAML.exe`) written in C++/CX and built with Visual Studio 2012, plus the game data. Unlike a desktop program, it does
not create its own window. It starts through the Windows Runtime:

1. The executable calls `Windows.UI.Xaml.Application.Start`.
2. The XAML framework creates the app's `Application` object and calls its `OnLaunched` method.
3. The app creates a `Page` from `MainPage.xaml`. That page holds a `SwapChainBackgroundPanel`, a XAML element that shows a Direct3D swap
   chain.
4. The app sets the page as the window content, activates the window and draws every frame from the `CompositionTarget.Rendering` event.
5. Input arrives through `CoreWindow` events (key and pointer events), and the app uses dozens of other Windows Runtime classes for
   storage, settings, licensing, networking, sensors and so on.

## Raven

[Raven](https://github.com/mirkobrombin/raven) runs Windows programs on Linux. The program's own code runs directly on the CPU inside a
sandbox, and every call it makes into Windows is answered by Raven, which plays the part of the Windows kernel and its system libraries.
Graphics go to Vulkan through DXVK.

Raven already runs desktop programs, and it had some Windows Runtime plumbing (class activation, strings, a composition engine), but it
had no XAML framework and no app model for Store apps, so the game stopped at its first Windows Runtime call.

## What this project adds

The patch in `patches/raven.patch` adds:

- **A XAML runtime** (`raven-xaml.dll`) with the parts a Windows 8 game needs: the application object and its lifecycle, the window
  and `CoreWindow`, the dispatcher, `CompositionTarget.Rendering`, pages and their markup, and the swap chain panel. The panel shows the
  game's swap chain in a Wayland window through Raven's existing compositor.
- **About 40 Windows Runtime system classes**: package identity, application data folders and settings, store licensing, display
  information, input devices, sockets, data readers and writers, hashing, threading, notifications, popups and more.
- **Null objects for managed components.** The package contains .NET components (Google Analytics, a notifications helper) that Raven
  cannot host. Their classes are answered with objects that accept every call and do nothing, generated from the components' metadata.
- **Fixes in Raven's core** where the game behaved differently from Windows: timers, thread pools, the heap, COM apartments, audio and
  several missing functions. See [raven-changes.md](raven-changes.md).

The game's program is not modified. The setup script unpacks the package, fixes file names the way the Windows installer would, adds
the Visual C++ 2012 runtime the Store used to install as a dependency, and turns off the game's 40 fps limit in its data (see
[performance.md](performance.md)).

## Why not Wine

Wine runs Windows desktop programs well, but it does not implement the Windows Runtime XAML framework, so the game would stop at its
first step there too. The experimental [wine-uwp](https://github.com/Rosentti/wine-uwp) fork, which adds Windows Runtime classes for
Store games, lists XAML as missing as well.

Raven was chosen because it already had the groundwork for Store apps (Windows Runtime class activation, strings and a compositor that
can show a swap chain in a window), so the missing XAML layer could be built on it. Speed was not the reason: Wine and Raven both draw
Direct3D 11 through DXVK. The XAML work could in principle be ported to Wine.
