# Aposnake

A small, original Snake game inspired by Apotris's emphasis on customization.
Shared C11 gameplay and UI run on SDL2 desktops, Nintendo 3DS and Wii.
The game has its own portable engine and does not modify the Apotris executables.

Wii Homebrew Channel and installable 3DS CIA builds: see [console instructions](docs/console-builds.md).

Also, btw, this game is made using AI cuz I don't know how to code at all, but I hope that isn't an issue.

## Play and customize

- Keyboard: arrows or WASD to steer; Enter/Space to select; Escape to go back or pause; P to pause; R to restart during play. Close the window to exit.
- Desktop controller: D-pad, A, B, Start. Connect a controller at any time.
- 3DS defaults: D-pad/Circle Pad, A, B, Start. Choose Quit in the main menu to exit.
  Select is available for rebinding.
- Main menu: Play, Settings, Stats, Quit. Menus use compact lists, breadcrumbs and
  selection markers, with no slogans or catchphrases. A wandering snake crosses
  the menu, using the same head/body/stripe drawing code as gameplay.
- **Marathon** is the first highlighted mode; **Custom** sits directly beneath it.
- **Custom:** opens a setup page before starting. Choose speed (1–20 steps/second), width/height (6–30), wrapping,
  self-overlap (cross your own body), and acceleration, then select **Play** at the bottom. **Back** returns to the Play
  menu without starting a run. Play and Back remain visible while the rules scroll.
  Self Overlap and Wall Wrap are independent. Your choices are remembered. Acceleration adds one step/second per five food, capped at 25.
- **Marathon:** 24×20 board, walls and self-collisions, 150-food goal; speed starts
  at seven and increases by one every ten food.
- **Sprint 40:** 24×20 board, seven steps/second; collect 40 food as quickly as possible.
- **Zen:** 24×20 board, wall wrapping and self-overlap allowed, fixed speed.
  Growth caps at 900 segments, with food always placed on an unoccupied cell.
- Hold **Shift** (desktop), **RB** (controller), or **R** (3DS) to double speed.
  Boost can be disabled under Settings > Gameplay.
- Optional combos: food collected within 3.3 seconds of the previous food builds
  a multiplier (up to 99). Food gives 100 × level × combo points; Marathon's level
  increases every ten food. Pausing freezes both the timer and combo window.
- **Graphics:** three snake styles, grid visibility, and three background styles.
  Graphics and Colors show the current snake, grid, frame and food as a live preview.
  Dots use a contrasting shade derived from the existing palette and remain visible
  over the appearance-preview grid.
- **Colors:** six presets at the top, or just **four** RGB colors (0–255):
  **Background**, **Snake**, **Food/Accent**, and **Text**. These four colors drive
  both the game and UI. Grid, frame, muted text and pattern shades are derived
  automatically; head/text and stripes/food share colors. All changes apply live.
  A preset replaces the four customized colors.
- **Save Palette** and **View Palettes** sit above Back on the Colors page. Save
  opens five slots: select a slot to store/replace its four colors, then go Back.
  Saving stays on the slot page and shows the new swatches, without activating it.
  View Palettes shows occupied slots as four color squares (no RGB codes), with
  a check mark on the active slot. Empty slots have no swatches.
- To enable a saved palette, cycle **Preset** left/right. The six built-in presets
  are followed by occupied slots in slot order; empty slots are skipped. Viewing
  slots does not apply them. Changing RGB values detaches the active slot while
  leaving the saved copy intact. Slots store colors only, not style/UI scale.
- On PC, open a color role and type each channel value; Enter commits a typed
  number. Move-left/right bindings adjust by one; the RGB Coarse modifier changes
  that to 16 (Shift on PC, left trigger on controller, X on 3DS by default).
  RGB Minus/Plus directly adjust by 16 (Page Down/Up, LB/RB, or L/R by default).
  F5 (PC) or Y (3DS) restores the
  Mint preset if you make the interface unreadable.
- **Video:** UI scale at 50%, 75%, 100%, 125% or 150% on both platforms. Both also offer
  an FPS counter with Top Left, Top Right, Bottom Left and Bottom Right placement.
  Its compact text is about two-thirds of menu size, following UI scale with a
  seven-pixel height minimum for small screens. The layout reserves space to keep
  it clear of menu/HUD text. Desktop additionally has fullscreen and integer game scaling.
  The UI measures available space, stacks values if needed, and scrolls long
  lists to keep the selected row visible. Colors keeps its preset row at the top
  while scrolling when space permits. The PC window minimum is 160×120.
  Gameplay and its HUD also adapt to portrait and landscape viewports.
- Stats: best points per mode, total runs started, total food, and best Sprint time.
  Results include practice/custom settings and boost; this is not a ranked leaderboard.
- Two queued turns support fast cornering while rejecting reversals.
- Settings and stats save automatically. First-version settings files migrate without
  losing the original rule/palette settings. Invalid saves fall back to defaults.
- Custom rules live in **Play > Custom**. Settings > Gameplay keeps only the
  global Boost and Combos options. The other modes use their own rule presets.


## Configurable controls

Open **Settings > Controls**. On PC choose **Keys/Mouse** or **Controller**;
on a console the device is 3DS or Wii. Choose **Primary** or **Alternate**, select an
action, then press the new input. Capture accepts Escape/Back too; wait 15 seconds
without input to cancel. The activating press is not reused as the new binding.

Movement, Confirm, Back, Pause, Restart, Boost, Reset Colors and RGB adjustment
shortcuts are configurable. Conflicting button assignments are swapped, preserving
at least one usable input per action. Defaults retain keyboard arrows/WASD,
Enter/Space and Escape/Backspace, controller D-pad/left stick, and handheld
D-pad/Circle Pad. Menu repeat, boost-held behavior and displayed hints follow the
bindings. On RGB fields, a bound action takes precedence over numeric typing.

The 3DS bank supports A/B/X/Y, D-pad, L/R, Start/Select, Circle Pad directions,
touch, and New 3DS ZL/ZR and C-stick directions. HOME and POWER stay with the
system. PC accepts application-visible keyboard keys, mouse buttons, controller
buttons and stick/trigger directions; system Power/Guide and OS-reserved shortcuts
are not intercepted.

**Reset Defaults** restores the selected device's bindings. Emergency recovery
is also available by holding a fixed chord for two seconds:

- Keyboard: F9 + F10.
- Controller: LB + RB + Start + Back.
- 3DS: L + R + Start + Select.

Individual chord buttons remain freely bindable. Bindings save per device in the
existing settings file. Quit saves pending settings and closes the game normally.
Pause menus keep the board and background visible, with backing only behind text.

## Desktop build

Install a C11 compiler, Make, and SDL2 development headers/libraries.

Linux (Debian/Ubuntu): `apt-get install build-essential libsdl2-dev`, then:

```sh
make
./build/snake
make test
```

Windows: in the **MSYS2 UCRT64** shell:

```sh
pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2
make
./build/snake.exe
```

Keep `SDL2.dll` from the UCRT64 bin directory beside a distributed Windows EXE.
macOS: install Make, a compiler, and SDL2 (`brew install sdl2`), then `make`.
Desktop saves use SDL's per-user application data directory, not the asset folder.
On restricted Linux machines set `XDG_DATA_HOME` to a writable directory.

New console packages are `build/Aposnake-Wii.zip` and `build/Aposnake-3DS.zip`.
The current Windows package is `build/Aposnake-Windows-x64.zip`: extract it and
run `Aposnake.exe`, keeping `SDL2.dll` beside it. The window/taskbar and Windows
executable use the same outlined snake icon. Earlier packages retain their Snake filename. See [validation details](docs/validation.md) for tested and
unverified capabilities.

For a headless smoke check: `SDL_VIDEODRIVER=dummy ./build/snake --smoke`.
This navigates the menus, captures appearance and RGB settings, resizes the SDL
window into portrait at 150% UI scale, exercises sparse palette slots and FPS
placement/scaling, captures Plain/Dots at 240×160, 256×192 and 400×240, then starts
a game and verifies movement.
Run from the repository root so the build directory exists.

## Nintendo 3DS build

Install devkitPro's devkitARM, libctru, and 3DS tools (`3ds-dev` package group).
With the devkitPro environment loaded:

```sh
make -f Makefile.3ds
```

Or with the official devkitPro toolchain container:

```sh
docker run --rm -v "$PWD:/project" -w /project devkitpro/devkitarm:latest make -f Makefile.3ds
```

Copy `build/3ds/Aposnake.3dsx` to `/3ds/Aposnake/Aposnake.3dsx` on the SD card and launch
through Homebrew Launcher. Saves live in `/3ds/Snake/settings.cfg`.
For an installable CIA and Wii build, follow [console builds](docs/console-builds.md).
Real-device input, suspend/resume, and SD persistence still need hardware testing. The adapter uses a software-rendered 400×240 top
screen; the bottom screen shows controls.

## Porting and assets

See [architecture](docs/architecture.md) and [asset provenance](assets/README.md).
No external assets, services, credentials, or network connection are needed to play.
Music, sound effects, pointer-driven menu interaction, and external palette-file import are
not implemented yet. These are natural next customization modules.
