Ignition for Windows (x64)
Development version

Original DOS Ignition CD version is required for playing:
the installed game and an image of its CD, or a copy of the CD's files,
which runs without installing (see "Without installing").

This is a static recompilation of the game's MAINDOS.EXE; it replaces
MAINDOS.EXE and DOS4GW.EXE, which are not needed to run it.

NOTE: this port is a skeleton.  The DOS/DPMI/VGA runtime, the Miles AIL
sound and the game data tables are not implemented yet (see "Status"), so
the game does not get past its start yet.

Libraries
---------

The libraries the game needs are in this archive: SDL2.dll (sdl2-compat,
which runs on SDL3.dll), SDL3.dll and SDL2_mixer.dll. Keep them beside
ignition.exe.


Installation
------------

Put files from this archive into the installed game's directory
(the directory with MAINDOS.EXE and DOS4GW.EXE).

Simple instructions:
1) install Ignition on your PC (or copy installed game from another computer)
2) copy the files from this archive into the game's directory
3) put an image of the CD into the directory CD in the game's directory
   (see "The CD")
4) run the game using Ignition.cmd or ignition.exe

Example (Detailed instructions):
1) install Ignition on your PC
    - create directory C:\Games
    - install Ignition using DOSBox
      - in dosbox: mount C:\Games as C:
      - in dosbox: install Ignition into C:\IGNITION

2) copy the files from this archive into the game's directory
    - copy the content of this archive into C:\Games\IGNITION

3) put an image of the CD into the directory CD in the game's directory
    - create directory C:\Games\IGNITION\CD
    - copy an image of the CD (e.g. IGNITION.cue and IGNITION.img) into it

4) run the game using Ignition.cmd or ignition.exe
    - run Ignition.cmd in the game's directory: C:\Games\IGNITION\Ignition.cmd


Without installing
------------------

The game also runs from a copy of the CD's files, without the DOS installer:
1) copy the CD's files (MAINDOS.EXE, DOS4GW.EXE, LEVELS, CARS, GENERAL,
   BALTAZAR, FONTS, ...) into a new directory, e.g. C:\Games\IGNITION
2) for the music, put the CD's audio tracks, as files of their own (ogg,
   flac, wav or mp3), and a cue sheet listing them into the directory AUDIO
   in it (see "Music")
3) copy the files from this archive into that directory
4) run the game using Ignition.cmd


The CD
------

The game reads its CD for the CD check, the movies and the music.  The CD is
one of:
1) an image of the CD: a cue sheet and its image file, as DOSBox's IMGMOUNT
   takes it, in the directory CD in the game's directory; the environment
   variable IGN_CD_IMAGE (the cue sheet) takes it from elsewhere
2) with no image, the game's directory itself, when it is a copy of the CD's
   files (the disc root and the installed directory have the same shape)


Music
-----

The game's music is the CD's audio tracks.  They are played from the image,
or, for a copy of the CD's files, from the directory AUDIO: a cue sheet
(e.g. IGNITION.cue) and the files it lists, one per track, e.g.

FILE "track02.ogg" OGG
  TRACK 02 AUDIO
    INDEX 01 00:00:00
FILE "track03.ogg" OGG
  TRACK 03 AUDIO
    INDEX 01 00:00:00
...

Without AUDIO there is no music.  A data-only copy of the disc is not
enough: the soundtrack is the CD's audio tracks, not files on the ISO.


Saved games
-----------

The game writes its files (screenshots IGN%d.TGA, the demo/replay
ign_dos.btz, ailists.txt and its options) into the game's directory, as the
DOS version does, so the two share them.  The environment variable
IGN_WRITE_ROOT (an absolute path) puts them elsewhere; the game then reads
its own files from there first.


Configuration
-------------

The port has no configuration file of its own.  The environment variables
(they can be set in Ignition.cmd, e.g. set IGN_NOMUSIC=1) are:
IGN_CD_IMAGE    the CD's cue sheet (see "The CD")
IGN_DATA_DIR    the game's directory, when the game is not started from it
IGN_WRITE_ROOT  where the files the game writes go (see "Saved games")
IGN_NOSOUND=1   no digital sound
IGN_NOMUSIC=1   no music


Misc
----

The game's messages, and the port's, go into ignition.log in the game's
directory, or in IGN_WRITE_ROOT (see "Saved games"). When the game stops
with an error, a message box shows the end of it.

The Windows version has so far been tested under Wine only.

SDL3, sdl2-compat and SDL2_mixer use the zlib license (LICENSE-*.txt).


Status
------

This is a skeleton port.  The recompiled code, the SDL frontends and the
file/CD/music layer are in place, but the DOS/DPMI/VGA runtime, the native
Miles AIL sound and the game's own data tables are still stubs, so the game
does not run yet.  See the project's STATUS.md.

The game is recompiled with SR, the static recompiler: https://github.com/M-HT/SR
