# Asset provenance

The current game draws original rectangles and a small original bitmap font in
`src/app/app.c`. It has no bundled audio or third-party graphics.

The user supplied these reference archives:
- Apotris-v4.2.0Windows-x64.zip
- Apotris-v4.2.03DS.zip

They contain built executables, WAV sound effects, tracker music, platform-specific
files and third-party library license notices. They contain no game source code or
loose sprite/font sheets. Neither included README grants a license for reuse of
the game's audio/graphics. Library notices cover those libraries, not automatically
all game assets. The uploads have been left outside this repository under
`/workspace/reference/` for inspection; this path is specific to the current cloud
session and is not a build dependency.

Do not treat the Apotris executable as a source package. Before redistributing its
assets, establish the applicable asset license and attribution requirements.

The later user upload `Apotris-but-its-snake.zip` contains an earlier Snake
implementation, including shared C gameplay and desktop/3DS adapters. It was
inspected as a feature reference: Marathon, Sprint 40, Zen, boost, combos and
additional palette styles informed this revision. Its Git metadata, binaries,
build caches and platform source files were not imported into this repository.
