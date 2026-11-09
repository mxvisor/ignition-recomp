Ignition for Linux (x64)
Development version

Original Windows Ignition CD version is required for playing:
the installed game and an image of its CD.

This is a static recompilation of the game's ign_3dfx.exe; it replaces it.
The port is not finished: expect bugs.

Libraries
---------

The game needs the 64-bit library SDL2 (on debian based distributions the
package libsdl2-2.0-0). SDL2_mixer is in the archive, beside the program
(libSDL2_mixer-2.0.so.0); the program takes it before the system's.

The binary needs glibc @GLIBC_MAX@ or newer.


Installation
------------

Put files from this archive into the installed game's directory
(the directory with ign_3dfx.exe).

1) install Ignition on your PC (or copy the installed game from another computer)
2) copy the files from this archive into the game's directory
3) put an image of the CD into the directory CD in the game's directory
   (see "The CD")
4) run the game: ignition-x64 in the game's directory


The CD
------

The game reads its CD as drive D: for the music. The CD is one of:
1) an image of it: a cue sheet and its image file (IGNITION.cue and its
   image), in the directory CD in the game's directory; the environment
   variable IGN_CD_IMAGE (the cue sheet) takes it from elsewhere
2) with no image, the game's directory itself (it holds BALTAZAR, as the
   installed game does), with the audio tracks as files of their own and a
   cue sheet listing them in the directory AUDIO in it


Saved games
-----------

The game writes its files into the game's directory. The environment
variable IGN_WRITE_ROOT (an absolute path) puts them elsewhere; the game
then reads its own files from there first.


Configuration
-------------

The port's settings are in ignition.cfg in the game's directory; the file
describes them. Another file can be given with --config-file=FILE. Without
the file the game plays with sound and music.

The environment variables are:
IGN_CD_IMAGE    the CD's cue sheet (see "The CD")
IGN_DATA_DIR    the game's directory, when it is not the program's own
IGN_WRITE_ROOT  where the files the game writes go (see "Saved games")
IGN_NOSOUND=1   no digital sound (=0: sound, whatever the file says)
IGN_NOMUSIC=1   no music (=0: music, whatever the file says)
IGN_3D_RESOLUTION=WxH  the 3D view at that resolution (off: the game's own)
IGN_ANTIALIASING=2/4/8/16  edge smoothing of the 3D view (0: off)


The other programs
------------------

The archive holds two more ports of the same game, each the recompilation
of another exe of the CD, for the same game directory:
ignition-win-x64  IGN_WIN.EXE, the Windows version without 3dfx (DirectDraw);
                  its settings are in ignition-win.cfg
ignition-dos-x64  MAINDOS.EXE, the DOS version
The Display_ settings and IGN_3D_RESOLUTION, IGN_ANTIALIASING are of the
3dfx program alone.

Misc
----

The window can be resized.

The game is recompiled with SR, the static recompiler: https://github.com/M-HT/SR
