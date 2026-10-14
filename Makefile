SHELL := /bin/sh
TOP := $(abspath .)
OUTER := $(abspath $(TOP)/..)
DIST := $(TOP)/build/dist
RELEASE := $(TOP)/game/release
PORTABLE_DATA := $(DIST)/portable
MINGW_BIN ?= /usr/x86_64-w64-mingw32/sys-root/mingw/bin

.PHONY: all host input recomp gen obj linux dist windows portable portable-data clean distclean help test build-sr regen-llasm

# Default target
all: linux windows

# Stage targets
host:
	scons stage=host

input:
	scons stage=input

recomp:
	scons stage=recomp

gen:
	scons stage=gen

obj:
	scons stage=obj

dist:
	scons stage=dist

# Native (Linux) build.
linux:
	@if [ ! -f "$(TOP)/build/bin/pc64-linux/ignition" ]; then \
		echo "==> Building ignition binary (not found, running scons)"; \
		scons stage=bin device=pc64-linux -j$$(nproc); \
	else \
		echo "==> Using pre-built ignition binary from $(TOP)/build/bin/pc64-linux/ignition"; \
	fi

# Windows cross build. Separate from `linux`: two concurrent scons
# invocations race on the shared build/ tree, so run them one at a time.
# Stages the MinGW runtime DLLs beside the exe (SDL2.dll is sdl2-compat and
# loads SDL3.dll) so build/bin/pc64-windows/ is self-contained.
windows:
	@if [ ! -f "$(TOP)/build/bin/pc64-windows/ignition.exe" ]; then \
		echo "==> Building ignition.exe binary (not found, running scons)"; \
		scons stage=bin device=pc64-windows -j$$(nproc); \
	else \
		echo "==> Using pre-built ignition.exe binary from $(TOP)/build/bin/pc64-windows/ignition.exe"; \
	fi
	@for dll in SDL2.dll SDL3.dll SDL2_mixer.dll libwinpthread-1.dll; do \
		[ -f "$(MINGW_BIN)/$$dll" ] || { echo "Missing $$dll in $(MINGW_BIN)" >&2; exit 1; }; \
		cp -p "$(MINGW_BIN)/$$dll" "$(TOP)/build/bin/pc64-windows/$$dll"; \
	done

# Aliases
build-sr: host
regen-llasm: gen

# Portable game directory: a copy of the disc without its installer + AUDIO
# with ogg tracks, as game/portable.cfg describes it.  Needs python3 + ffmpeg.
# Built once; delete build/dist/portable to rebuild it.
portable-data:
	@if [ -f "$(PORTABLE_DATA)/ign_3dfx.exe" ]; then \
		echo "==> Portable data: $(PORTABLE_DATA)"; \
	else \
		command -v python3 >/dev/null || { echo "python3 not found"; exit 1; }; \
		command -v ffmpeg >/dev/null || { echo "ffmpeg not found"; exit 1; }; \
		echo "==> Portable data: making $(PORTABLE_DATA) (game/portable.cfg)"; \
		python3 $(TOP)/SR-SDK/tools/portable_cd.py "$(PORTABLE_DATA)"; \
	fi

# Release archives in build/dist/: the port, its launchers and readmes from
# game/release/, plus the game data; per platform, like MD's dist/
portable: linux windows portable-data
	@echo "==> build/dist/ignition-3dfx-linux-x64"
	rm -rf $(DIST)/ignition-3dfx-linux-x64
	mkdir -p $(DIST)/ignition-3dfx-linux-x64
	cp $(TOP)/build/bin/pc64-linux/ignition $(DIST)/ignition-3dfx-linux-x64/ignition
	cp $(RELEASE)/linux/Ignition.sh $(DIST)/ignition-3dfx-linux-x64/
	cp $(RELEASE)/linux/Ignition.cfg $(DIST)/ignition-3dfx-linux-x64/
	cp $(RELEASE)/linux/readme-Linux.txt $(DIST)/ignition-3dfx-linux-x64/
	cp -a $(PORTABLE_DATA)/. $(DIST)/ignition-3dfx-linux-x64/
	chmod +x $(DIST)/ignition-3dfx-linux-x64/ignition $(DIST)/ignition-3dfx-linux-x64/Ignition.sh
	tar -C $(DIST) -czf $(DIST)/ignition-3dfx-linux-x64.tar.gz ignition-3dfx-linux-x64
	@echo "==> build/dist/ignition-3dfx-windows-x64"
	rm -rf $(DIST)/ignition-3dfx-windows-x64
	mkdir -p $(DIST)/ignition-3dfx-windows-x64
	cp $(TOP)/build/bin/pc64-windows/ignition.exe $(DIST)/ignition-3dfx-windows-x64/
	cp $(TOP)/build/bin/pc64-windows/*.dll $(DIST)/ignition-3dfx-windows-x64/
	cp $(MINGW_BIN)/libwinpthread-1.dll $(DIST)/ignition-3dfx-windows-x64/
	cp $(RELEASE)/windows/Ignition.cmd $(DIST)/ignition-3dfx-windows-x64/
	cp $(RELEASE)/windows/Ignition.cfg $(DIST)/ignition-3dfx-windows-x64/
	cp $(RELEASE)/windows/readme-Windows.txt $(DIST)/ignition-3dfx-windows-x64/
	cp -a $(PORTABLE_DATA)/. $(DIST)/ignition-3dfx-windows-x64/
	rm -f $(DIST)/ignition-3dfx-windows-x64.zip
	cd $(DIST) && zip -qr ignition-3dfx-windows-x64.zip ignition-3dfx-windows-x64
	@echo "OK: $(DIST)/ignition-3dfx-linux-x64.tar.gz"
	@echo "OK: $(DIST)/ignition-3dfx-windows-x64.zip"

# Android APK: SDL for arm64, libmain.so via scons, gradle; the result goes to
# build/dist/.  All generated bits (SDL, .so, game data, gradle output/cache)
# land in build/ (SR-SDK/tools/android_apk.py).
apk: portable-data
	python3 $(TOP)/SR-SDK/tools/android_apk.py --data $(PORTABLE_DATA) --out $(DIST)/ignition-3dfx-android-arm64.apk

# Clean
clean:
	@echo "==> Cleaning build/ run/ and artifacts"
	rm -rf $(TOP)/build $(TOP)/run
	rm -f $(TOP)/.sconsign.dblite $(TOP)/*.EXE $(TOP)/*.exe
	rm -rf $(TOP)/tools/shots $(TOP)/tools/shots-sdl $(TOP)/tools/shots-wine $(TOP)/tools/dosbox-overlay
	rm -f $(TOP)/tools/*.iso $(TOP)/tools/dosbox-ign.conf

# Clean everything
distclean: clean
	rm -rf $(TOP)/.sconsign.dblite* $(DIST)

# Quick test
test:
	@echo "==> Test: clean + build + verify"
	$(MAKE) clean >/dev/null
	$(MAKE) linux >/dev/null
	@test -f build/bin/pc64-linux/ignition && echo "OK: binary exists"

help:
	@echo "Targets:"
	@echo "  all (default)  build Linux + Windows binaries"
	@echo "  host           build host tools (SR.exe + llasm)"
	@echo "  input          stage 0"
	@echo "  recomp         stage 2"
	@echo "  gen            stage ogeneous"
	@echo "  obj            stage 4"
	@echo "  linux          build the native Linux binary (pc64-linux)"
	@echo "  dist           stage 6 (if implemented)"
	@echo "  windows        build the Windows cross target (pc64-windows)"
	@echo "  portable       release archives in build/dist/ (port + game data)"
	@echo "  portable-data  make build/dist/portable (disc copy + ogg tracks) if missing"
	@echo "  apk            Android APK into build/dist/ (scons arm64-android + gradle)"
	@echo "  build-sr       alias for host"
	@echo "  regen-llasm    alias for gen"
	@echo "  clean          remove build/, run/, artifacts"
	@echo "  distclean      clean + caches + dist/"
	@echo "  test           quick integrity check"