.DEFAULT_GOAL := all
CC ?= cc
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Wpedantic
CPPFLAGS += -Isrc/core -Isrc/app
SDL_CFLAGS ?= $(shell sdl2-config --cflags)
SDL_LIBS ?= $(shell sdl2-config --libs)
COMMON = src/core/snake.c src/app/app.c src/app/ui.c src/app/visuals.c src/app/controls.c
ifeq ($(OS),Windows_NT)
WINDRES ?= windres
DESKTOP_RESOURCE = build/aposnake-icon.o
build/aposnake-icon.o: packaging/desktop.rc assets/branding/Aposnake.ico | build
	$(WINDRES) -I. -i $< -o $@
endif
.PHONY: all test clean desktop
all: desktop
desktop: build/snake
build:
	mkdir -p build
build/snake: $(DESKTOP_RESOURCE) assets/branding/desktop-icon.h $(COMMON) src/platform/desktop.c src/core/snake.h src/app/app.h src/app/ui.h assets/branding/wordmark-mask.h src/app/visuals.h src/app/controls.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SDL_CFLAGS) $(COMMON) src/platform/desktop.c $(DESKTOP_RESOURCE) $(SDL_LIBS) -o $@
build/tests: $(COMMON) tests/test.c src/core/snake.h src/app/app.h src/app/ui.h assets/branding/wordmark-mask.h src/app/visuals.h src/app/controls.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(COMMON) tests/test.c -o $@
test: build/tests
	./build/tests
clean:
	rm -rf build
