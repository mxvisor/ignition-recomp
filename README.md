# Ignition — a native port by static recompilation

A native port of *Ignition* to Linux, Windows and Android. The game's CD has three
programs, and this repository ports all three, for one game directory:

- **3dfx**, the main one: the 3D on Glide, here on OpenGL, at a higher resolution and with
  antialiasing if you like;
- **Windows**: the software renderer on DirectDraw;
- **DOS**: the software renderer on VESA video and the Sound Blaster.

Each is statically recompiled with [SR](https://github.com/M-HT/SR): every instruction of
the game becomes native code, and the game runs its own logic. What DOS, Windows, DirectX
and Glide gave it comes from the port's runtime, [SR-SDK](https://github.com/mxvisor/SR-SDK), on SDL2 and OpenGL.

No game data is included. The build and the game need your own copy of the game's CD.

![A race of the 3dfx program, the 3D at 1024x768 with antialiasing](docs/race.jpg)

## The original

| | |
|---|---|
| Game | *Ignition*, a top-down arcade racing game with small cars on tracks full of traps |
| Developer | Unique Development Studios (UDS) |
| Publisher | Virgin Interactive |
| Year | 1997 |
| Platform | Windows 95 and MS-DOS, CD-ROM |
| Music | the CD's audio tracks |

The three programs:

| Program | Original | What it is | Port |
|---|---|---|---|
| **3dfx** (main) | `ign_3dfx.exe` | PE32, Microsoft Visual C++; 3D through Glide 2 (`glide2x.dll`, 3dfx Voodoo), DirectSound, DirectInput, DirectPlay. The executable of the "x64 fix" patch (old-games.ru) | `ignition`, in `game/` |
| Windows | `IGN_WIN.EXE` | PE32, Microsoft Visual C++; software renderer on DirectDraw, DirectSound, DirectInput, DirectPlay | `ignition-win`, in `game-win/` |
| DOS | `MAINDOS.EXE` | 32-bit LE, Watcom C/C++32, the DOS/4GW extender; VESA (VBE) banked video, software renderer, Sound Blaster | `ignition-dos`, in `game-dos/` |

## How the port works

- **Recompilation.** SR translates each program into llasm, an intermediate language (SRW
  for the two Windows programs, SR for the DOS one). SR-SDK lowers it to LLVM IR, and
  LLVM compiles it for x86-64 and arm64.
- **Win32 runtime** (SR-SDK `runtime/win32`), for `ignition` and `ignition-win`: the
  windows and messages, the files, the registry, DirectDraw, DirectSound, DirectInput.
- **Glide** (SR-SDK `runtime/core/glide`), for `ignition`: the game's triangles, textures
  and frame-buffer writes, drawn with OpenGL (OpenGL ES 3 on Android).
- **DOS runtime** (SR-SDK `runtime/dos`), for `ignition-dos`: the DOS services, the timer,
  the keyboard, the CD drive, and an emulated Sound Blaster 2.0 for the game's own
  sound driver. What is the game's own is in `game-dos/IGN-runtime.c`: its extender's DOS
  and DPMI services, VBE and the banked video memory, the frame limiter (70 frames a second,
  mode 13h's refresh, at the start of each frame of the main loop; the original has no pace
  of its own and scales every movement by the measured time). The driver's handlers of the
  Sound Blaster's IRQ are code in the game's data, which SR does not translate: the port
  puts its own in their place (`game-dos/llasm/SR-asm-calls.llasm`), so the sound effects
  play.
- The animation decoder, which the original keeps as machine code in its data, is
  written out once for the three programs: `game/IGN-cdp.h`.
- The CD's audio tracks come from a disc image or, in a copy of the disc, from files.

## What works

- All three programs play: the language screen, the movies, the menus, the races, sound
  and CD music.
- Linux (x86-64, arm64), Windows (x86-64; it also runs under Wine); Android (arm64) builds,
  with on-screen buttons laid out as phone racing games have them.
- The port's panel (F12): the size of the picture, the window or the full screen, the
  frame rate, the gamepad, and the port's settings, saved at once in the program's cfg
  file (`ignition.cfg`, `ignition-win.cfg`).
- Gamepads, through SDL's game controller support.

![The port's panel (F12) over a race](docs/panel.jpg)

![A race on an Android phone, with the port's on-screen buttons: the picture switched between 4:3 and 16:9 (the mod "Wide screen")](docs/android.gif)

## Mods

By default the port looks and plays as the original. The mods are keys of `ignition.cfg`,
of the 3dfx program alone, off by default:

| Key | What it does |
|---|---|
| `Display_3D_Resolution` | the Glide picture drawn at a higher resolution (`WxH`; the game opens 640×400), kept 4:3 (16:9 with `Display_Widescreen`); also the panel's item "3D resolution" (off, 640x480 … 1920x1440), changed at once |
| `Display_Antialiasing` | the edges of the 3D smoothed (multisampling: 2, 4, 8, 16) |
| `Display_Widescreen` | the mod "Wide screen", from the next start (the panel's item "Widescreen (restart)"): "3D resolution" has the 16:9 sizes too (854x480 … 2560x1440). A 16:9 size makes the screen 854×400 instead of 640×400, at once, during a race too: the race shows more of the track at the sides, its panels keep to the edges; the menus keep their 640 in the middle |

## Building

Requirements: Python 3, SCons, GCC or Clang, LLVM's `opt` and `llc`, SDL2 and SDL2_mixer;
MinGW-w64 for Windows; the Android SDK and NDK for Android (see
[SR-SDK's README](https://github.com/mxvisor/SR-SDK#requirements)).

The recompiler reads the programs from the CD, so the image is needed for the build as
well. Put it, and the patch, where [`game/distrib.cfg`](game/distrib.cfg) points, beside
the repository: `image=../iso/IGNITION.nrg` and `patch=../iso/Ignition_x64_Fix.rar` (it
gives `ign_3dfx.exe` and the `.TFX` files of the 3dfx version). The build checks each
executable against the SHA-256 in `game*/recomp/`.

```sh
git clone --recursive https://github.com/mxvisor/ignition-recomp.git
cd ignition-recomp
make linux              # all three: build/bin/x64-linux/ignition-x64, ignition-win-x64, ignition-dos-x64
make windows            # MinGW-w64 cross build, with the SDL DLLs
make apk                # Android, arm64: the 3dfx program
make apk TARGET=win     # ... or the Windows one (TARGET=dos: the DOS one)
make distrib            # the archive with the game directory, in build/distrib/ (your own copy: it holds the game's files)
make release            # the programs alone, without the game's files, for your own installed game: build/distrib/ignition-x64-port.zip
scons target=dos        # one program alone (target=win: the Windows one)
```

## Running

```sh
./run-sdl.sh [--target=win|dos]        # the Linux build
./run-sdl-wine.sh [--target=win|dos]   # the Windows build under Wine
./run-orig-wine.sh                     # the original ign_3dfx.exe under Wine
./run-orig-wine-win.sh                 # the original IGN_WIN.EXE under Wine
./run-orig-dosbox.sh                   # the original MAINDOS.EXE under DOSBox
```

The launchers run the game on `build/distrib/data`: one game directory for all three
programs, as the Windows installer makes it with the 3dfx patch over it and the DOS
version's files beside it, with the CD's audio tracks as files. `make distrib-data` makes
it from the image. The port writes into `build/run`.

## License

The code of this repository is under the MIT license: see [`LICENSE`](LICENSE). SR-SDK
and SR are under the MIT license as well: see `SR-SDK/LICENSE` and `SR-SDK/NOTICE.md`.
SR is by Roman Pauer; this port stands on it.

*Ignition* itself, its executables and its data belong to their owners and are not part of
this repository.
