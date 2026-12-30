# Wii and 3DS releases

## Wii Homebrew Channel

Extract Aposnake-Wii.zip to the root of the SD card (or FAT-formatted USB drive).
The resulting folder must be `apps/Aposnake`, containing `boot.dol`, `meta.xml`
and `icon.png`. Launch **Aposnake** through the Homebrew Channel. This is a native
PowerPC executable; no WBFS, Wii disc image, forwarder or channel installation
is needed.

Use player one's Wii Remote, held sideways, or attach a Classic Controller.

| Action | Wii Remote | Classic Controller |
| --- | --- | --- |
| Navigate / steer | Sideways D-pad | D-pad / left stick |
| Confirm | 2 | A |
| Back | 1 | B |
| Pause / resume | Plus | Plus |
| Restart in play / results | A | X |
| Hold boost | B | ZR |
| Reset colors | Minus | Y |
| RGB minus / plus | A / B | L / R |
| Coarse RGB modifier | Plus | ZL |
| Exit to Homebrew Channel | HOME / main menu Quit | HOME / main menu Quit |

Settings > Controls allows primary and alternate bindings. The default primary
bindings are for the sideways Remote; alternate bindings are for Classic.
HOME remains reserved for exiting. To recover a forgotten mapping, hold
Plus + Minus + 1 + 2 on the Remote, or Plus + Minus + L + R on Classic, for two
seconds. This resets controls, without resetting colors or scores.

The UI uses 640×480 logical coordinates for 4:3, or 854×480 for 16:9, according
to the Wii system setting. GX scales the same portable menu renderer to the
selected TV mode. Settings are stored in `sd:/apps/Aposnake/settings.cfg`, or
`usb:/apps/Aposnake/settings.cfg` when SD is unavailable. A writable FAT device
is needed to retain settings; the game can run without one. Nunchuk and GameCube
controllers are not supported by this adapter.

## Nintendo 3DS / New Nintendo 3DS

Aposnake-3DS.zip contains two launch choices:
- `Aposnake.cia`: install with your existing CIA installer, such as FBI, on a 3DS
  already configured to run homebrew CIAs. This is not Nintendo-signed software.
- `3ds/Aposnake/Aposnake.3dsx`: extract to the SD root and run through the
  Homebrew Launcher, without installing the CIA.

The installable title ID is `000400000F205700`; the product code is `CTR-P-APSN`.
The app icon follows the supplied outlined-tile snake. The top-screen Home Menu
banner reads APOSNAKE in original pixel lettering inspired by the reference text.
During play, the top screen runs the game and the bottom screen shows controls.
The CIA includes the full game, icon, banner, and launch logo. To play from the
HOME Menu, install `Aposnake.cia` by itself. The installed game stores settings and
scores in its own 3DS save archive. On first launch it imports an existing
`sdmc:/3ds/Snake/settings.cfg` if present. The 3DSX continues to use that SD file, and subsequent changes are saved independently by each launch option.

## UI style and graphics preview

Redesigned is the default on fresh installs and when loading an older save.
Use **Settings → Video → UI Style** to return to Classic. Aposnake keeps
the chosen style, palette, and controls in the same save.

In the Redesigned Graphics and Colors screens, hold **Select** on 3DS.
On Wii, hold **Plus + B** on the sideways Remote or **ZL + ZR** on the Classic
Controller. On desktop, hold **L** on the keyboard or click and hold the right
stick on a controller. The game shows a frozen board and scoreboard until you
release the input.

## Rebuild

Install devkitPro with the corresponding Wii/3DS libraries and host tools.
From the repository root:

```sh
make test
make -f Makefile.wii
make -f Makefile.3ds
# Optional: tools/setup-cia-tools.sh builds the pinned host utilities.
BANNERTOOL=/path/to/bannertool MAKEROM=/path/to/makerom tools/build-cia.sh
python3 tools/verify-consoles.py
python3 tools/package-consoles.py
```

Committed PNG/WAV assets allow normal builds without Pillow. To regenerate the
artwork, install Pillow and run `python3 tools/branding.py` first.

Verified SDK container images:
- Wii: `devkitpro/devkitppc@sha256:d50f8a886f2ce1d3c22685a774afb0845379876b47d9b41a9b729f4f63a54813`
- 3DS: `devkitpro/devkitarm@sha256:116afba8df8453961de2936ffab20dd441edf4d682856c1ec8b0e53d7ed0bbf5`

CIA host utilities were built from the exact revisions in
`packaging/THIRD_PARTY.md`: clone Project_CTR and run `make -C makerom`; clone
bannertool with its pinned submodule (`git submodule update --init`) and run
`make VERSION_MAJOR=1 VERSION_MINOR=2 VERSION_MICRO=0`.

Both console builds compile successfully. CIA hashes/embedded metadata and Wii
DOL sections/entry point were checked. The shared tests exercise controller
bindings, save migration and both TV aspect layouts. Actual installation,
controller hardware, TV output, sleep/resume and return to the loader still
need testing on hardware or an emulator. These packages are initial console
builds, not hardware-validated releases.
