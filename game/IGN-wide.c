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

/* The mod "Wide screen": with Display_Widescreen=on (the item "Widescreen (restart)" of the
 * port's panel; off by default) the list of "3D resolution" (Display_3D_Resolution) has the
 * 16:9 sizes too, from the next start.  A 16:9 size makes the screen 854 x 400, a 4:3 one
 * 640 x 400, at once: in the menus (their 640 in the middle) and during a race.
 *
 * The game keeps the width of its screen in [loc_48FBC8] and [loc_53A22C]: the menus
 * set 640 (loc_4122D7, loc_4128A0, loc_4132A1), the start of a race (loc_43D340) 640
 * too, from a register (loc_43D356), and every one of them then calls loc_4554D0.  The
 * race draws for any width: the camera's centre, the clip window and the frustum are
 * from it, and its HUD keeps to the edges.  So the start of a race takes the width of
 * Glide_WideWidth here, and loc_4554D0 gives Glide the width of the screen (Glide_SetWidth).
 *
 * Two places assumed 640:
 * - loc_4599A0 puts the 8-bit layer of the 2D (the texts, the lap counter) into the
 *   LFB in pieces of 160 pixels; a width not of 160s took a copy of the bytes, every
 *   other row, over the left half.  ign_blit8 does it for any width, as the pieces did.
 * - loc_437600, the iris of the start and the end of a race, looks the columns up in
 *   rows of 800 from the centre: the columns past them are the last ones. */

#include <stdint.h>
#include <string.h>

#include "Game_hooks.h"
#include "Game_memory.h"
#include "Glide2x.h"
#include "llasm_cpu.h"

/* global_aliases.sci */
extern "C" uint32_t ign_screen_width;     /* [loc_48FBC8] */
extern "C" uint32_t ign_layer_width;      /* [loc_53A22C]: the width of the 8-bit layer of the race and the main menu */
extern "C" uint16_t ign_palette16[256];   /* [loc_621860]: the 2D layer's colours, RGB565 */
extern "C" uint8_t ign_layer8[];         /* [loc_54AFE0]: the race's 8-bit layer (room for 854 x 400 up to loc_5C2224) */
/* what loc_455690 (the 8-bit layer set up, loc_455530) keeps of its width and the stride of its rows */
extern "C" uint32_t ign_surface_width, ign_surface_width2;
extern "C" uint32_t ign_surface_stride, ign_surface_stride2, ign_surface_stride3;
extern "C" uint32_t ign_surface_stride256, ign_surface_stride256_2;
extern "C" uint32_t ign_front_camera;     /* [loc_493808]: the front end's camera (+0x9C the x of its centre) */

/* the front end: its 2D is drawn for 640 (its table, its 8-bit layers), in the middle of a wider screen */
static int front_end;

/* loc_405DBD, loc_405DD9, loc_40EE7D, loc_409C13: the width of the front end's
 * screen, its camera and its clip window (its table, loc_46F7D8, and so its 8-bit layers,
 * keep 640) */
extern "C" uint32_t ign_front_width(void)
{
    front_end = 1;
    return Glide_WideWidth(640);
}

/* loc_409DAF, loc_409DD6, loc_409DE2: the left edge of the front end's background.  It is
 * not drawn from the world: loc_409D30 takes a frame of a recorded fly-by (loc_449DD0), and
 * loc_450EC0 plays its polygons, already on a screen of 640 x 400; past it there are none.
 * So it is put in the middle, and clipped to its 640. */
extern "C" uint32_t ign_front_left(void)
{
    return (front_end && ign_screen_width > 640) ? (ign_screen_width - 640) / 2 : 0;
}

/* loc_409DAF, loc_409C3A: ign_front_left, at the start of every frame of the front end's 3D
 * (loc_409D30, loc_409BC0).  A size of "3D resolution" chosen in a menu takes its width at
 * once, as loc_405DBD and loc_405DD9 would have set it (or the cars of the car select, placed
 * for the new width, are off their screen of the old).  The sides are blackened: the menus
 * clear only their 640, and the buffers held other pictures there (the race's, the old
 * width's scaled, another menu's). */
extern "C" uint32_t ign_front_frame(void)
{
    if (front_end)
    {
        uint32_t width = Glide_WideWidth(640), left;

        if (width != ign_screen_width)
        {
            ign_screen_width = width;
            Glide_SetWidth(width);
            Glide_SetLfbOrigin(width > 640 ? (width - 640) / 2 : 0);
            if (ign_front_camera != 0)
            {
                uint32_t centre = width / 2;

                memcpy((uint8_t *)GAME_GUEST32_TO_PTR(ign_front_camera) + 0x9C, &centre, 4);
            }
        }
        left = ign_front_left();
        if (left > 0)
        {
            grClipWindow_c(0, 0, left, 400);
            grBufferClear_c(0, 0, 0xFFFF);
            grClipWindow_c(left + 640, 0, ign_screen_width, 400);
            grBufferClear_c(0, 0, 0xFFFF);
        }
    }
    return ign_front_left();
}

/* loc_406703: a row of the front end's iris (loc_406620): esi the row of the screen, eax
 * the row of its mask (edx, [loc_53A2BC]; rows of 800, the 640 columns from 80), bl the
 * value to blacken, edi the LFB ([loc_4937F0]), ecx its row in pixels ([loc_493864]).  Its
 * 640 is in the middle of a wider screen; the columns past them take the mask's last ones. */
extern "C" void CCALL ign_menu_iris(_cpu *cpu)
{
    const uint8_t *mask = (const uint8_t *)GAME_GUEST32_TO_PTR(cpu->_edx) + cpu->_eax * 800;
    uint16_t *row = (uint16_t *)GAME_GUEST32_TO_PTR(cpu->_edi) + cpu->_esi * cpu->_ecx;
    int32_t left = (int32_t)ign_front_left();
    int32_t x, column;

    for (x = -left; x < 640 + left; x++)
    {
        column = x + 80;
        if (column < 0) column = 0;
        if (column > 799) column = 799;
        if (mask[column] == (uint8_t)cpu->_ebx) row[x] = 0;
    }
}

/* loc_4122D7, loc_4128A0, loc_4132A1: the width of the main menu's screen; its 8-bit
 * layer is 640 wide */
extern "C" uint32_t ign_menu_width(void)
{
    front_end = 1;
    ign_layer_width = 640;
    return Glide_WideWidth(640);
}

/* loc_4128F8: the width of the main menu's 8-bit layer, 640 (the race made it as wide as its screen) */
extern "C" uint32_t ign_menu_layer(void)
{
    ign_layer_width = 640;
    return 640;
}

/* loc_43D356: the width of the race's screen (and of its 8-bit layer) */
extern "C" uint32_t ign_race_width(void)
{
    front_end = 0;
    return Glide_WideWidth(640);
}

/* loc_41D7F7, every frame of a race (its keys): a size of "3D resolution" chosen during the
 * race takes its width at once.  The screen and the 8-bit layer are made that wide (as
 * loc_43D340 and loc_455690 do at its start, the layer cleared), and a non-zero return goes
 * to loc_41D84B: what the keys of the size of the view do, loc_43D4E0 (the views of the
 * players, the camera loc_44B610, the clip window) and loc_41A710/loc_41A770 (the panels). */
extern "C" uint32_t ign_race_sync(void)
{
    uint32_t width;

    if (front_end) return 0;
    width = Glide_WideWidth(640);
    if (width == ign_screen_width || ign_layer_width != ign_screen_width) return 0;
    ign_screen_width = width;
    ign_layer_width = width;
    Glide_SetWidth(width);
    Glide_SetLfbOrigin(0);
    ign_surface_width = ign_surface_width2 = width;
    ign_surface_stride = ign_surface_stride2 = ign_surface_stride3 = width;
    ign_surface_stride256 = ign_surface_stride256_2 = width << 8;
    memset(ign_layer8, 0, (size_t)width * 400);
    return 1;
}

/* loc_4554D0: the screen of [loc_48FBC8] is set up */
extern "C" void CCALL ign_screen_mode(_cpu *cpu)
{
    (void)cpu;
    Glide_SetWidth(ign_screen_width);
    /* the 2D of the front end, drawn for 640, in the middle */
    Glide_SetLfbOrigin((front_end && ign_screen_width > 640) ? (ign_screen_width - 640) / 2 : 0);
}

/* loc_437794: the column of the iris's row (edx, from the centre) in its rows of 800 */
extern "C" uint32_t ign_iris_column(uint32_t column, uint32_t row)
{
    int32_t x = (int32_t)column;

    if (x < -400) x = -400;
    if (x > 399) x = 399;
    return (uint32_t)x + row;
}

/* loc_459A26: the 8-bit layer (ebx, a row of ecx bytes) into the 16-bit buffer (esi,
 * a row of [ebp-4] bytes), [ebp+0x18] x [ebp+0x1c]: 0 is left, the rest through the colours */
extern "C" void CCALL ign_blit8(_cpu *cpu)
{
    const uint8_t *frame = (const uint8_t *)GAME_GUEST32_TO_PTR(cpu->_ebp);
    const uint8_t *src = (const uint8_t *)GAME_GUEST32_TO_PTR(cpu->_ebx);
    uint8_t *dst = (uint8_t *)GAME_GUEST32_TO_PTR(cpu->_esi);
    int32_t width, height, dst_stride, x, y;

    memcpy(&width, frame + 0x18, 4);
    memcpy(&height, frame + 0x1c, 4);
    memcpy(&dst_stride, frame - 4, 4);
    for (y = 0; y < height; y++)
    {
        uint16_t *d = (uint16_t *)dst;

        for (x = 0; x < width; x++)
        {
            if (src[x] != 0) d[x] = ign_palette16[src[x]];
        }
        src += cpu->_ecx;
        dst += dst_stride;
    }
}

