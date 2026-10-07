SHELL := /bin/sh
TOP := $(abspath .)

.PHONY: all host input recomp gen obj bin dist clean distclean help test build-sr regen-llasm

# Default target
all: bin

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

bin:
	scons stage=bin

dist:
	scons stage=dist

# Aliases
build-sr: host
regen-llasm: gen

# Clean
clean:
	@echo "==> Cleaning build/ run/ and artifacts"
	rm -rf $(TOP)/build $(TOP)/run
	rm -f $(TOP)/.sconsign.dblite $(TOP)/*.EXE $(TOP)/*.exe
	rm -rf $(TOP)/tools/shots $(TOP)/tools/shots-sdl $(TOP)/tools/shots-wine $(TOP)/tools/dosbox-overlay
	rm -f $(TOP)/tools/*.iso $(TOP)/tools/dosbox-ign.conf

distclean: clean
	rm -rf $(TOP)/.sconsign.dblite*

# Quick test
test:
	@echo "==> Test: clean + build + verify"
	$(MAKE) clean >/dev/null
	$(MAKE) all >/dev/null
	@test -f build/bin/pc64-linux/ignition && echo "OK: binary exists"

help:
	@echo "Targets:"
	@echo "  all (default)  build bin"
	@echo "  host           build host tools (SR.exe + llasm)"
	@echo "  input          stage 0"
	@echo "  recomp         stage 2"
	@echo "  gen            stage 3"
	@echo "  obj            stage 4"
	@echo "  bin            stage 5"
	@echo "  dist           stage 6 (if implemented)"
	@echo "  build-sr       alias for host"
	@echo "  regen-llasm    alias for gen"
	@echo "  clean          remove build/, run/, artifacts"
	@echo "  distclean      clean + caches"
	@echo "  test           quick integrity check"
