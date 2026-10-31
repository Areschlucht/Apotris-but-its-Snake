#!/bin/sh
set -eu
# Build-only dependencies remain under ignored build/.
base="$(pwd)/build/cia-tools"
mkdir -p "$base"
fetch() {
 dir="$base/$1"
 if [ ! -d "$dir/.git" ]; then git clone --no-checkout "$2" "$dir"; fi
 git -C "$dir" checkout --detach "$3"
}
fetch Project_CTR https://github.com/3DSGuy/Project_CTR.git d52c2b0e788c2d085763d7c5dcc4b2edd9ffb7d8
fetch bannertool https://github.com/diasurgical/bannertool.git 16d8c5a0ce02a5e06e64ab42275132fca57c04a2
git -C "$base/bannertool" submodule update --init --recursive
make -C "$base/Project_CTR/makerom" -j2
make -C "$base/bannertool" -j2 VERSION_MAJOR=1 VERSION_MINOR=2 VERSION_MICRO=0
printf 'CIA tools ready in %s\n' "$base"
