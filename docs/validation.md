# Validation

Verified in this cloud workspace:

- GCC desktop build with SDL 2.32.4 headers and the installed SDL2 runtime.
- Existing project tests: rule boundaries, turn buffering and reversal rejection,
  food/growth, wall and self collisions, tail vacancy, wrapping, full-board victory,
  acceleration cap, invalid rules, menu transitions, pause/resume, save roundtrip
  and corrupt-save fallback.
- Simulations across 100 deterministic seeds with board bounds, segment uniqueness,
  food exclusion and reproducibility assertions.
- AddressSanitizer and UndefinedBehaviorSanitizer passed. LeakSanitizer could not
  operate under this execution environment's tracing, so leak detection was disabled
  for the sanitizer rerun. The core/app use no dynamic allocation.
- SDL dummy-video smoke check creates a window and renderer, captures a menu,
  starts gameplay, renders eight frames, and verifies the head moved. Menu and
  gameplay captures were visually inspected.
- devkitARM/libctru build produced a 3DSX using the official devkitPro image pinned
  in CI. The initial linker-selection issue was corrected and compilation rerun.
- MinGW-w64 GCC 12 cross-build produced a Windows x64 PE executable. Import
  inspection confirms SDL2.dll plus Windows system libraries; SDL2.dll and its
  license are bundled in the Windows package.

Not verified: execution on Windows, desktop controller hardware, physical 3DS
performance/input, suspend behavior and SD persistence. The CI jobs are saved but
have not been run on GitHub. There is no CIA package or audio implementation.

The Apotris release executables are reference inputs, not dependencies. Their
assets are not included in these packages.

## Menu and modes revision

The uploaded earlier Snake project was inspected for implemented features. This
revision adds shared mode presets (Custom/Marathon/Sprint 40/Zen), optional hold
boost and combo scoring, per-mode statistics, and categorized menus based on the
user's Apotris screenshots. Catchphrases were removed from both platform UIs.

Tests additionally verify mode presets/goals, timing frozen during pause, boost
rate, combo scoring/expiry/disable, Zen wall and self-overlap including food
placement at 900 segments, desktop Video navigation, and old/new settings saves.
The SDL smoke workflow navigates the main menu, all settings categories, Stats,
and Play before starting and advancing a game. Captures were visually checked.
Windows and 3DS were rebuilt with the retained MinGW and devkitPro toolchains;
execution on Windows and physical 3DS hardware remains unverified.

## Responsive UI, colors and wandering preview revision

- Removed the falling shapes. The connected menu snake enters, turns, exits and
  respawns independently of gameplay. Tests verify connected segments, multiple
  exits/turns and equivalent motion under subdivided frame times.
- All menu pages and every selection were rendered at 8 viewport sizes and 4 UI
  scales. Checks verify selection visibility, scroll capacity, bounds and drawing.
  These include 160×120, 180×320, 320×240, 400×240 and ultrawide output.
- Desktop smoke navigation covers the separate Colors/RGB pages and an actual
  SDL window resize to 240×400 at 150% scale, followed by gameplay movement.
- Tests exercise all twelve RGB roles, exact numeric entry/Enter confirmation,
  coarse adjustments, limits, preset replacement, reset and new-save roundtrips.
  Draw checks verify that preview and game use the chosen head/body/stripe colors.
- AddressSanitizer and UndefinedBehaviorSanitizer passed with leak detection disabled
  for the execution environment's tracing limitation described above.
- Windows and 3DS builds succeeded with the new UI and visuals modules. Binary
  execution on Windows and physical 3DS input/performance remain unverified.

The animation and static preview artifacts are captures of the implemented C
renderer. No Apotris screenshots or asset images were used to synthesize them.

## Custom setup and four-color revision

- Tests verify Marathon-first ordering without changing saved mode IDs; Custom
  opens setup, both Back paths cancel without starting, and Play starts with the
  configured rules and increments the run count exactly once.
- Custom Play/Back footer actions remain visible while its rule fields scroll.
  Layout tests cover every selection on every page at 8 viewports and 5 scales,
  now including 50%. SDL smoke captures the setup and the 50% Video page.
- Color editing now exposes exactly four base colors plus presets. RGB channel
  tests, live renderer checks, save roundtrips, and migration from v3's twelve
  independent colors pass. V3 background/body/food/text values are retained;
  auxiliary shades now derive from those four colors.
- Normal tests, ASan/UBSan (with the earlier environment-specific leak detection
  limitation), and desktop smoke checks pass. Windows and 3DS builds succeed.
  Execution on Windows and physical 3DS testing remain unverified.
- Additional Apotris-inspired profiles were proposed for approval, not implemented.

## Palette slots and FPS revision

- Tests cover Save/View ordering, five slots, empty/occupied swatches, saving
  without activation, explicit overwrite, view-only behavior, active check marks,
  sparse preset cycling in both directions, RGB edit detachment and reset.
- Roundtrips preserve saved colors, occupancy, active slot and FPS position.
  A deliberately truncated SNAKE5 extension falls back safely without losing
  earlier palette settings. Earlier save versions remain supported.
- Every page/selection renders within bounds across eight viewport sizes, five
  UI scales and all four FPS corners (plus FPS off). Overlay tests check that
  font size equals the UI font and text boxes anchor to the requested corners.
- SDL smoke navigates the profile workflow and captures menu/game FPS corners,
  50/100/150% FPS examples, active-slot ticks and empty slots. Example 60 FPS
  readings in preview fixtures illustrate layout, not benchmark performance.
- Normal tests, ASan and UBSan passed; leak detection retains the previously
  documented execution-environment limitation. The builds compile for Windows
  and 3DS; execution on Windows and physical 3DS hardware remain unverified.

## Visible dots and compact FPS revision

- A final-pixel regression test compares Plain and Dots away from UI text. Across
  all six presets, with grid on/off in menus and Graphics, the pattern retains
  measurable contrast at 240×160, 256×192 and 400×240. This catches drawing dots
  underneath the preview grid as well as using an effectively invisible shade.
- FPS font size is reduced to roughly two-thirds of menu text with a seven-pixel
  floor. Corner measurements and reserved space use that actual size.
- The rendering matrix now covers ten viewports, five scales, all four corners,
  and FPS off. Dedicated checks cover GBA/DS/3DS counter bounds and the minimum
  font height. SDL smoke captures both background styles at their native sizes;
  enlarged nearest-neighbor captures were inspected for pixel readability.
- Normal tests, ASan/UBSan (with the previously documented leak-detector limit),
  desktop smoke and Windows/3DS compilation pass. Physical hardware testing and
  Windows execution remain unverified. No settings-format changes were needed.

## Pause transparency, Quit and controls revision

- A final-pixel regression check compares running and paused views outside menu
  text. Plain, Checker and Dots retain the underlying board pixels instead of
  replacing them with an opaque panel.
- Binding tests assign every allowed code to every control and both binding slots
  in all device banks, checking context conflicts and action reachability after
  swaps. They exercise every allowed libctru input, including New 3DS controls,
  touch and virtual stick directions, and reject system-reserved codes.
- Functional checks cover capture-device filtering, assignable Escape, timeout,
  simultaneous-confirm capture, remapped pause/resume, held mouse-button boost,
  rebindable RGB coarse modifiers, saved mappings and invalid-bank fallback.
  Keyboard/controller/3DS recovery chords and the main-menu Quit action pass.
- The responsive rendering matrix includes the Controls page. SDL smoke captures
  keyboard, controller, capture/remapped states and a simulated ZL assignment,
  plus the checker-background pause menu and Quit. Handheld UI captures are from
  the portable renderer, not proof of a physical New 3DS execution.
- Normal tests, ASan/UBSan (with the previously documented leak-detection limit),
  desktop smoke and Windows/3DS compilation pass. Real keyboard/controller hardware
  on Windows and physical original/New 3DS input still require device testing.

## Aposnake console packaging

- Wii devkitPPC build passed with warnings enabled; generated native PowerPC DOL.
- 3DS build passed; generated ARM ELF, SMDH, 3DSX and installable CIA.
- `python3 tools/verify-consoles.py` validates Wii DOL file/load ranges and entry,
  CIA title ID and TMD content hash, NCCH/exheader/ExeFS hashes, and exact embedded
  icon/banner identity. Independent ctrtool verification also reports GOOD for
  all content/section hashes. Custom ticket/TMD/access-descriptor signatures are
  not Nintendo retail signatures, as expected for a homebrew CIA requiring CFW.
- Shared suite passed with Wii native control names/bank, both controller mappings,
  remapping, emergency recovery, SNAKE7 save round trip and SNAKE6 migration.
- Responsive UI coverage now includes 640×480 and 854×480 (12 viewports total),
  five UI scales, every page/selection and all four FPS positions.
- Desktop SDL dummy-video smoke passed after the new shared bank and title changes.
- Actual Wii/3DS installation and boot, controller hardware, TV output, sleep and
  loader return have not been tested. CI configuration was updated but has not
  been executed on GitHub in this session.

Wii FAT persistence uses a backup/replace sequence because libfat rename rejects
an existing destination. The backup is read after an interrupted replacement.
The shared tests also pass with the Wii persistence branch enabled on the host.

## Custom self-overlap and desktop icon

- Added UI-driven tests for enabling/disabling Custom self-overlap, saved values,
  migration from files without SNAKE8, actual body crossing and independent walls.
  Marathon/Sprint/Zen retain their own collision rules. Shared tests passed.
- Windows x64 cross-build succeeded. PE resource inspection confirms seven icon
  images and the group-icon entry. SDL dummy-video smoke passes with embedded
  icon creation; there are no runtime image-file dependencies.
- Updated native Wii and 3DS/CIA builds include the Custom option. Console binary
  structure/hash checks passed. Windows Explorer appearance and console boot
  remain untested in this Linux environment.
