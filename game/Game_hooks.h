/**
 *
 *  Copyright (C) 2026 mxvisor
 *
 *  Permission is hereby granted, free of charge, to any person obtaining a copy of
 *  this software and associated documentation files (the "Software"), to deal in
 *  the Software without restriction, including without limitation the rights to
 *  use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
 *  of the Software, and to permit persons to whom the Software is furnished to do
 *  so, subject to the following conditions:
 *
 *  The above copyright notice and this permission notice shall be included in all
 *  copies or substantial portions of the Software.
 *
 *  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *  SOFTWARE.
 *
 */

/* What SR-SDK's runtime asks of this game. */

#ifndef _GAME_HOOKS_H_INCLUDED_
#define _GAME_HOOKS_H_INCLUDED_

/* argv[0] as DOS/4GW passes it to main_: the original's file name */
#define GAME_MAIN_FILENAME "MAINDOS.EXE"

/* the game's name in the port's messages */
#define GAME_NAME "Ignition"
/* the port's environment variables: GAME_ENV("CD_IMAGE") is $IGN_CD_IMAGE */
#define GAME_ENV(name) "IGN_" name
/* the directory on the game's CD that tells a copy of the disc from an
 * installed game (Game_cdrom.c) */
#define GAME_CD_MARKER "BALTAZAR"
/* the game directory (Game_gamedir.c): a copy of the disc */
#define GAME_DATA_MARKERS "MENUBKG.DAT", "IGN_DOS.BAT"
/* The game runs from the disc: a path without a drive is looked up on the CD
 * first (Game_gamedir.c), then in the game directory. */
#define GAME_CD_CURRENT_DRIVE

/* run in the flip thread before each frame is shown */
#include "IGN-runtime.h"
#define GAME_FLIP_HOOK() IGN_SyncVideo()

/* the Sound Blaster's ports (IGN-sb.c), before the shared ones (Game_dosrt.c) */
#include "IGN-sb.h"
#define GAME_DOS_PORT_IN(port, value) IGN_SbInPort(port, value)
#define GAME_DOS_PORT_OUT(port, value) IGN_SbOutPort(port, value)

/* the DOS frame of the port (Game_dosmain.c) */
#define GAME_LOG_FILE "ignition.log"
#define GAME_RUNTIME_INIT() IGN_RuntimeInit()
#define GAME_RUNTIME_DEINIT() IGN_RuntimeDeinit()

/* the DOS runtime (Game_dosint.c, Game_dosrt.c) */
#define GAME_DOS_INTERRUPT(number, regs) IGN_DosInterrupt(number, regs)
#define GAME_DOS_VIDEO_WINDOW(address, size) IGN_DosVideoWindow(address, size)

/* the port starts at the game's C main (the alias main_), not at the Watcom
 * startup code */
#define GAME_ENTRY c_main_

#endif /* _GAME_HOOKS_H_INCLUDED_ */
