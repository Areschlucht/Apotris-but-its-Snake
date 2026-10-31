# Architecture and porting

`src/core/` is deterministic, allocation-free C11. It knows cells, rules, turns
and ticks, with no SDL or Nintendo dependencies. Food uses reservoir sampling
across actual unoccupied cells, including when Zen overlaps itself.

`src/app/app.c` owns navigation, rules, scoring, time, and validated settings/stats
persistence. `ui.c` owns declarative menu pages, measured layout, rendering and the
separate menu-snake simulation. `visuals.c` owns color presets and the shared snake
segment renderer. The menu snake and playable snake use that exact same renderer;
changing head/body/stripe colors or style cannot diverge between the two views.

## Viewport contract

A platform supplies only its rectangle callback, context, **width and height** in
Canvas, then calls `app_draw`. There are no device-specific menu positions. Sizes
are actual render-target pixels, including high-DPI desktop output. The 3DS
adapter supplies its native 400×240 framebuffer dimensions.

`ui_page` provides labels, values, item kinds, navigation/option keys and help text.
`ui_layout` derives margins, font size, row height and capacity from the viewport
and user scale. Narrow layouts stack values below labels; long lists scroll with
selection. The Colors preset is pinned when two or more rows fit. Titles and
labels truncate rather than drawing outside the available space; help and control
text wrap. A shared clip wrapper prevents out-of-viewport rectangle callbacks.

UI scale changes glyph size and row metrics rather than magnifying a fixed image.
The bitmap font supports intermediate sizes through per-pixel rasterization.
A five-pixel glyph-height minimum preserves readability on small viewports, so
some nearby scale settings can look identical at extremely small resolutions.
The checked range is 160×120 through 2560×1080, including portrait layouts.

Gameplay derives board cells and HUD position from the viewport as well. In
portrait, the HUD moves beneath the board. Integer game scaling on desktop chooses
an integer multiple of a 400×240 game viewport when space permits; **menus always
use the full viewport** and their own measured layout.

## Preview and colors

The menu snake has its own RNG, timer, connected 18-segment body and route state.
It enters from a randomly chosen edge, occasionally turns by 90 degrees, exits,
and respawns after the tail leaves. Its grid adapts to the aspect ratio so it can
cross every edge even in portrait. Resizing to a different grid restarts its route;
drawing multiple frames without elapsed time never advances it. It does not
change gameplay state, score or statistics. Appearance pages also show current
frame, grid and food colors behind protected text.

Four editable base colors are the source of every visual role: Background, Snake,
Food/Accent and Text. Twelve internal renderer roles remain for modular drawing,
but they are calculated automatically from these four colors. Head/text and
stripe/food/selection share bases; pattern, grid, frame, muted text and shadow
use derived shades. Manual RGB adjustment changes one base channel and rebuilds
all renderer roles immediately.
Platforms map digits/coarse adjustments to shared APIs. The reset shortcut calls
`app_reset_colors`, so even an all-black custom palette is recoverable.

Saves retain SNAKE1/SNAKE2 data and the SNAKE3 extension, with SNAKE4 holding the
exact four-color palette. A v3 save migrates its background, body, food and text
colors; previously independent head/frame/selection overrides become automatic
shades/shared colors. Earlier versions derive their four colors from the chosen
preset. Invalid/incomplete extensions do not partially overwrite valid settings. Saves use a temporary file and replacement (MoveFileEx on
Windows). One writer per save directory is assumed.

## Adding a device

1. Initialize graphics, storage and an App. Map buttons to Action values.
2. Pass elapsed milliseconds to `app_tick` and held boost to `app_boost`.
3. Call `app_draw` with your render-target dimensions and rectangle callback.
4. Present the frame. Save when dirty, and show save failures.
5. Optionally map numeric input, coarse RGB adjustment and color reset shortcuts.
6. Reuse the shared tests, then validate input, suspend and persistence on hardware.

Desktop owns SDL lifecycle, controller connections, fullscreen, clock and per-user
save paths. The 3DS adapter owns libctru lifecycle, rotated BGR framebuffer access,
keys, SD paths and VBlank. Future audio decoding/output should stay behind a
separate platform interface; it should not enter the game engine.

## Mode setup

Saved Mode identifiers are stable even though the menu order is now Marathon,
Custom, Sprint, Zen. Menu items carry mode keys; display order does not reassign
saved records. Opening Play always highlights Marathon. Custom opens its own
setup state and only its Play action calls the game initializer; Back preserves
rules and returns focus to Custom without incrementing run statistics.

MenuPage can declare pinned bottom actions. The shared layout reserves room for
Custom's Play/Back rows and scrolls its rules independently, including at large UI
scales on 3DS. This is a layout capability rather than platform-specific positions.
Settings > Gameplay contains only global boost/combo switches.

## Palette slots and FPS

Five PaletteSlot records store occupancy and exactly four colors. Save/View are
shared menu states. Save copies the current palette into the chosen slot and
stays on that page for visible feedback; it does not activate the slot. View is
read-only. Preset cycling builds a list of six built-ins followed by occupied
slots, so gaps never become selectable empty presets. Active slot identity is
tracked explicitly. RGB edits detach it if colors change; resets keep stored
slots. Only the explicitly selected slot gets a check mark, even if two slots
contain identical colors.

MenuItem carries swatch/checked metadata; the shared renderer measures rows,
centers four bordered color squares, and draws a scaled check mark. Empty slots
have labels only. No per-device slot layout or extra RGB strings are needed.

SNAKE5 adds FPS position, active slot identity and the five complete slot records.
The extension is validated as a whole. Older saves default to empty slots and
Top Right FPS. Invalid/truncated slot extensions preserve valid earlier settings.
A loaded active slot is accepted only when occupied and matching the current
palette. Older mode IDs and score data remain unchanged.

ui_fps_layout derives a smaller secondary-text size from the menu font (roughly
two-thirds), with a seven-native-pixel height minimum. It uses the normal UI
margins and aligns its measured text box to the chosen viewport corner. ui_layout_app reserves a top/bottom band
using the actual counter height so titles, lists, footers and the game HUD do not
overlap it. Gameplay renders in
an offset content viewport while retaining its regular menu/HUD font size. Both platform adapters
measure presented frame timing; FPS is available on 3DS as well as desktop.

## Backdrop visibility

The Dots pattern is drawn after the full-screen appearance-preview grid, before
food/frame/snake/text. Previously the grid covered the pattern, and its single
pixels used the nearly-background checker shade. Dots now use a 25% blend from
background toward text, automatically respecting the existing four-color palette.
Their spacing and size follow the viewport; no additional editable color is added.
Plain and Checker retain their existing behavior.

Rendering checks also cover GBA (240×160) and DS (256×192) resolutions. These are
viewport/legibility checks of the portable renderer, not additional platform builds.

## Input bindings and exit

controls.c is the shared input router. Settings store three independent banks
(keyboard/mouse, SDL controller, libctru handheld), each with primary/alternate
bindings for thirteen logical controls. Stable physical codes are serialized in
SNAKE6. Existing saves load defaults; malformed banks fall back individually.
The core Snake engine still receives only logical directions/ticks.

Adapters submit held-input snapshots through controls_set_state and call
controls_update. The router derives press edges, menu repeat, held boost, RGB
modifiers and capture events. Capture uses the selected bank, consumes its frame,
ignores held/repeated activating input, and times out after 15 seconds. No single
ordinary button is reserved as a capture-cancel key. The HOME/POWER/Guide exclusions
are validated both for capture and persisted data.

A context table allows harmless reuse (for example, boost in gameplay and RGB
adjustment in the editor). Conflicting assignments transpose button codes across
a bank. Empty alternate slots borrow a primary before transposition, so stealing
a confirm key cannot leave an action completely unbound. Reset gestures operate
before mapping and are suppressed as ordinary actions while held.

Menu/control labels and HUD hints are generated from current bindings. Platform
label callbacks cover additional keyboard names; native handheld labels include
New 3DS controls. The libctru SDK's hidScanInput calls irrstScanInput/irrstKeysHeld,
so its normal scanner supplies New 3DS ZL/ZR/C-stick state. Touch and Circle Pad
virtual directions are also routed. No system HOME/POWER hooks are installed.

Quit is a main-menu action setting quit_requested. Adapters save pending settings
and release graphics/input resources on exit. The old hardwired Select-to-exit
shortcut is removed so Select can be bound freely. Pause/results no longer draw
a full opaque panel: per-label protected_text backing provides readability while
leaving the existing board/background visible.

Wii adds a libogc GX rectangle backend, WPAD snapshots, TV aspect selection,
and FAT saves in `src/platform/wii.c`. The app selects a console input bank
without branching the menu renderer by platform. SNAKE6 remains exactly three
legacy banks; SNAKE7 appends Wii bindings, preserving old-file compatibility.

SNAKE8 appends the Custom self-overlap boolean. Files without it retain lethal
self-collisions for Custom. Other modes continue to derive their own rules;
Wall Wrap remains independent.
