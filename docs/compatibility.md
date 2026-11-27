# Compatibility

Tested with the x64 package `GAMELOFTSA.Asphalt7HeatByGameloft_1.0.2.3_x64__0pp20fcewvvtj.Appx`. Other versions (1.0.2.2, x86) have not
been tried. The x86 package would need Raven's 32-bit components and has not been set up.

## Works

- Startup, the loading screen and the splash screen
- Main menu, career, quick play, car selection, sponsor offers
- The tutorial race and quick races in Hawaii, with traffic, nitro and the race HUD
- Keyboard steering and mouse input in menus
- Music and sound effects
- Saving: the profile and settings are written to the prefix and loaded on the next start
- The full version: the store licence reports the game and all in-app products as owned
- Game controllers: XInput, with rumble. Tested with an Xbox Wireless Controller over Bluetooth; the menu cursor, buttons and steering
  work. Up to four controllers are read, connected before or while the game runs
- Fullscreen: use your desktop's fullscreen shortcut. The game redraws at the screen's size, and the window frame is removed while the
  window covers the screen

## Partly works

- **Stability.** In automated runs that go from launch to 40 seconds into a race, about 1 run in 6 crashes, at a different point each
  time. The crashes look like timing differences between the game's threads that Windows hides.
- **Key presses during loading.** On Windows a key pressed before the game finishes loading is caught by the XAML framework. Raven now
  drops such an event, but a key pressed very early can still crash the game.
- **Text input** (account and name fields). The text boxes exist so the game can find them, but they are not drawn or editable.

## Does not work

- **Online features.** Xbox Live sign-in, leaderboards, achievements, multiplayer, the in-game store and news need servers that
  have been shut down. The game treats them as offline.
- **Live tiles, toasts and background tasks.** Accepted and ignored.
- **Popups** (`MessageDialog`) use a plain message box and show stock button labels.

## Not tested

- Other tracks and long career sessions
- Resizing the window by hand to sizes other than fullscreen
- Other GPUs and drivers (only Intel integrated graphics with Mesa)
- X11 desktops (Raven's X11 backend is experimental)
