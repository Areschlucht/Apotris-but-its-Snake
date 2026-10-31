# Aposnake launcher artwork

The outlined square-tile snake recreates the user's supplied black-and-white
icon design. The inline attachment was not available as a raw image file in
this workspace, so tools/branding.py traces its tile arrangement. Native 24px
and 48px variants keep a full-pixel outline rather than losing it to reduction.
The 364px reference rendition and native icons are included for review.

The original APOSNAKE pixel lettering uses a white face, pale blue edge and dark
shadow inspired by the text in the supplied Apotris reference. No Apotris logo,
Tetris pieces, music, graphics or executable data are included. The Home Menu
banner is static, and its audio is silence. The Wii launcher combines the same
snake design and title.

Regenerate with Python 3 and Pillow: `python3 tools/branding.py`.

The same generator creates Aposnake.ico with seven sizes (16–256px) for Windows
Explorer, and desktop-icon.h for the SDL window/taskbar. Both are embedded, so
launching from another working directory does not lose the icon.
