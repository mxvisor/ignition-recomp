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

/* argv[0] of the guest's main: the original's file name */
#define GAME_MAIN_FILENAME "IGN_WIN.EXE"


/* the game's name in the port's messages */
#define GAME_NAME "Ignition"
/* the port's environment variables: GAME_ENV("DATA_DIR") is $IGN_DATA_DIR */
#define GAME_ENV(name) "IGN_" name

/* a directory the game reads from the CD: the game directory holding it is
 * also the disc (a distrib copy) */
#define GAME_CD_MARKER "BALTAZAR"

/* files that tell the game directory */
#define GAME_DATA_MARKERS "MENUBKG.DAT"

/* the on-screen gamepad of the Android build (game/Game_touchlayout.h) */
#define GAME_WINAPI_TOUCH_GAMEPAD 1

/* Quit of the menu: the game posts itself WM_CLOSE, which DefWindowProc makes
 * DestroyWindow; its window procedure answers WM_DESTROY with PostQuitMessage */
#define GAME_WINAPI_DESTROY_MESSAGE 1

/* the mix stays 300 ms ahead of the play cursor, a constant of the engine */
#define GAME_DSOUND_CURSOR_BEHIND_MS 200

/* the display mode the game asks for: its window's rectangle for GetClientRect and GetWindowRect */
#define GAME_WINDOW_WIDTH 640
#define GAME_WINDOW_HEIGHT 480

/* the item "3D resolution" of the port's panel: Display_3D_Resolution (the
 * game opens Glide at 640x400) switched during the game */
#define GAME_GLIDE_3D_RESOLUTION_ITEM 1

/* the mod "Wide screen" (IGN-wide.c): with Display_Widescreen=on, the 16:9 sizes of "3D
 * resolution" make the screen 16:9, at once, in the menus and during a race */
#define GAME_GLIDE_WIDESCREEN 1

#endif /* _GAME_HOOKS_H_INCLUDED_ */
