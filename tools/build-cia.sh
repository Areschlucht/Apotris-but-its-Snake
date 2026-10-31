#!/bin/sh
set -eu
# Run after make -f Makefile.3ds. Override with absolute executable paths if needed.
: "${BANNERTOOL:=bannertool}"
: "${MAKEROM:=makerom}"
"$BANNERTOOL" makebanner -i assets/branding/banner.png -a assets/branding/banner.wav -o build/3ds/Aposnake.bnr
"$MAKEROM" -f cia -o build/3ds/Aposnake.cia -elf build/3ds/Aposnake.elf -rsf packaging/aposnake.rsf -icon build/3ds/Aposnake.smdh -banner build/3ds/Aposnake.bnr -target t
