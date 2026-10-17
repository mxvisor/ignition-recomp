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

/* What the DOS runtime of SR-SDK (runtime/dos) leaves to this game: its
 * extender's own DOS and DPMI services, VBE and the banked video memory, the
 * PSP and the environment, the start-up records of its C library, the
 * animation decoder and the frame limiter.
 *
 * The game expects to run beside its data (disc root == installed directory):
 * LEVELS\, CARS\, GENERAL\, BALTAZAR\, FONTS\, ... Writes go to IGN_WRITE_ROOT,
 * else the game directory, so there is normally one copy of each file. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#endif

#include <SDL.h>

#include "Game_memory.h"
#include "Game_vars.h"
#include "Game_thread.h"
#include "display.h"
#include "Game_cdrom.h"
#include "Game_music.h"
#include "IGN-sb.h"
#include "Game_sound.h"
#include "IGN-runtime.h"
#include "Game_dosmem.h"
#include "Game_dosint.h"
#include "Game_doscd.h"
#include "Game_doskbd.h"
#include "Game_dosrt.h"
#include "llasm_cpu.h"

#undef eax
#undef ebx
#undef ecx
#undef edx
#undef esi
#undef edi
#undef ebp
#undef esp
#undef eflags

#ifdef __cplusplus
extern "C" {
#endif

#define IGN_LOWMEM_BASE 0x10000u
#define IGN_LOWMEM_SIZE 0x80000u
#define IGN_ENV_OFFSET  0x100u
/* The environment block gets its own paragraph (PSP+1) and one more for the
 * empty block, so the first DOS allocation must start after both. */
#define IGN_ARENA_START (IGN_ENV_OFFSET + 0x100u)
#define IGN_VGA_BASE 0x000a0000u
#define IGN_VGA_WINDOW 0x10000u
#define IGN_VIDEO_MEMORY 0x100000u

extern _cpu *x86_initialize_cpu(void);
/* The handler every vector starts with (Game-llasm.llasm): it returns at once
 * (Game_DosIntInit). */
extern void CCALL c_ign_null_isr(CPU);

static int runtime_argc;
static char **runtime_argv;
static uint8_t *framebuffer;

/* IGN_TRACE_INT: the start-up records run, and the real-mode interrupts
 * nothing serves (the rest of the interrupts: Game_dosint.c) */
static int trace_int(void)
{
    static int enabled = -1;
    if (enabled < 0) enabled = getenv("IGN_TRACE_INT") != NULL;
    return enabled;
}

/* The C start-up code normally walks a table of initialiser records (a flag
 * byte, a priority byte, a 32-bit procedure address) before main, and the port
 * enters at main directly, so llasm hands the table over and this runs it in
 * priority order. The last record is the environment set-up, which reads the
 * DOS environment segment; the port's own `environ` replaces it. */
uint32_t ign_init_table;

/* The video code looks at its mode-info block (a pointer the VBE set-up fills
 * in later) before that exists. Under DOS the pointer is zero and the reads
 * land in the interrupt vector table, whose bytes are 0xC3 here; a host without
 * a mappable page zero needs a real block of the same content instead. */
static uint8_t mode_info_stand_in[256];
uint32_t ign_mode_info_stand_in;

#define IGN_INIT_RECORDS 8
#define IGN_INIT_SKIP_LAST 1

void IGN_RunCrtInit(void)
{
    memset(mode_info_stand_in, 0xC3, sizeof(mode_info_stand_in));
    ign_mode_info_stand_in = GAME_PTR_TO_GUEST32(mode_info_stand_in);
    const uint8_t *table = (const uint8_t *)GAME_GUEST32_TO_PTR(ign_init_table);
    unsigned int done[IGN_INIT_RECORDS] = {0};
    unsigned int count;

    for (count = 0; count < IGN_INIT_RECORDS - IGN_INIT_SKIP_LAST; count++) {
        unsigned int best = IGN_INIT_RECORDS;
        unsigned int index;
        uint32_t target;

        for (index = 0; index < IGN_INIT_RECORDS - IGN_INIT_SKIP_LAST; index++) {
            if (done[index]) continue;
            if (best == IGN_INIT_RECORDS || table[index * 6 + 1] < table[best * 6 + 1]) best = index;
        }
        done[best] = 1;
        memcpy(&target, table + best * 6 + 2, sizeof(target));
        if (trace_int()) fprintf(stderr, "crt init %08x pri %u\n", target, table[best * 6 + 1]);
        Game_DosCallGuestIsr(target);
    }
}

/* The VBE side of the display: the current mode's size and the bank shown in
 * the 64 KB window at A0000h.  Video memory is one flat buffer; the window
 * is a view of it. */
static uint32_t vbe_bank;

static const struct { uint16_t mode, width, height; } vbe_modes[] = {
    {0x013, 320, 200}, {0x100, 640, 400}, {0x101, 640, 480}, {0x103, 800, 600}, {0x105, 1024, 768},
    {0x153, 320, 200}, {0x154, 320, 240}, {0x155, 320, 400},
    {0x156, 360, 200}, {0x157, 360, 240}, {0x158, 360, 400},
};

static const void *vbe_find_mode(uint16_t mode, uint16_t *width, uint16_t *height)
{
    for (unsigned int index = 0; index < sizeof(vbe_modes) / sizeof(vbe_modes[0]); index++) {
        if (vbe_modes[index].mode == mode) {
            *width = vbe_modes[index].width;
            *height = vbe_modes[index].height;
            return &vbe_modes[index];
        }
    }
    return NULL;
}

/* The window is a host buffer of its own (the guest code addresses it through
 * ign_vga_window); switching the bank saves it into video memory and loads the
 * new bank.  IGN_SyncVideo() saves the shown bank before the frame is drawn. */
static uint8_t *vga_window_buffer;
uint32_t ign_vga_window;
uint32_t ign_env_block;
uint32_t ign_environ;
static uint32_t environ_array[2];

void IGN_SyncVideo(void)
{
    if (framebuffer != NULL && vga_window_buffer != NULL && (vbe_bank + 1) * IGN_VGA_WINDOW <= IGN_VIDEO_MEMORY)
        memcpy(framebuffer + vbe_bank * IGN_VGA_WINDOW, vga_window_buffer, IGN_VGA_WINDOW);
}

static void vbe_select_bank(uint32_t bank)
{
    if (bank == vbe_bank || (bank + 1) * IGN_VGA_WINDOW > IGN_VIDEO_MEMORY) return;
    IGN_SyncVideo();
    vbe_bank = bank;
    memcpy(vga_window_buffer, framebuffer + bank * IGN_VGA_WINDOW, IGN_VGA_WINDOW);
}

static void vbe_set_size(uint32_t width, uint32_t height, int clear)
{
    IGN_SyncVideo();
    if (clear && framebuffer != NULL) memset(framebuffer, 0, IGN_VIDEO_MEMORY);
    vbe_bank = 0;
    memcpy(vga_window_buffer, framebuffer, IGN_VGA_WINDOW);
    Render_Width = width;
    Render_Height = height;
}

/* The host copy of a guest access to the A0000h window, or NULL. */
uint8_t *Game_DosVideoWindow(uint32_t address, uint32_t size)
{
    if (vga_window_buffer == NULL || address < IGN_VGA_BASE || address + size > IGN_VGA_BASE + IGN_VGA_WINDOW) return NULL;
    return vga_window_buffer + (address - IGN_VGA_BASE);
}

static void psp_write_command_tail(void)
{
    unsigned int pos = 0;
    unsigned int index;

    if (Game_DosMemBase() == NULL) return;

    memset(Game_DosMemBase() + 0x80, 0, 128);

    if (runtime_argc > 1 && runtime_argv != NULL) {
        for (index = 1; index < (unsigned int)runtime_argc; index++) {
            const char *arg = runtime_argv[index] != NULL ? runtime_argv[index] : "";
            while (*arg != '\0' && pos < 126) {
                Game_DosMemBase()[0x81 + pos] = (uint8_t)*arg;
                pos++;
                arg++;
            }
            if (index + 1u < (unsigned int)runtime_argc && pos < 126) {
                Game_DosMemBase()[0x81 + pos] = ' ';
                pos++;
            }
            if (pos >= 126) break;
        }
    }

    Game_DosMemBase()[0x80] = (uint8_t)pos;
    Game_DosMemBase()[0x81 + pos] = 0x0d;
}

/* INT 21h, what only this game's extender asks for; the rest is
 * Game_dosint.c's. */
static int dos_call(Game_DosRegs *regs)
{
    switch (Game_DosAH(regs)) {
    case 0x44: {
        /* Set/reset/query display mode.  The extender calls this on its way
         * into protected mode and before every mode switch, and reads the
         * carry flag and AL as the result -- with the old `default:`
         * (CF=1, AX=1) it took a failure as "mode 1" and then walked the
         * resulting garbage on.  AL holds the function: 0 is set text mode,
         * 1..7 set graphics mode, 0Fh queries the current settings, 10h
         * selects the active page, 11h returns the current mode. */
        static uint8_t mode = 3;
        static uint8_t page = 0;
        uint8_t function = Game_DosAL(regs);

        switch (function) {
            case 0x00:
            case 0x01:
            case 0x02:
            case 0x03:
            case 0x04:
            case 0x05:
            case 0x06:
            case 0x07:
                mode = function;
                page = 0;
                Game_DosSetCarry(regs, 0);
                return 1;
            case 0x08:
            case 0x0f:
                /* AH = video subsystem, AL = mode, BH = page, BL = columns,
                 * CH = rows, CL = cursor height, DH:DL = cursor row/col. */
                Game_DosSetAX(regs, mode);
                Game_DosSetBX(regs, (uint16_t)(((uint16_t)page << 8) | 80u));
                Game_DosSetCX(regs, (uint16_t)((25u << 8) | 8u));
                Game_DosSetDX(regs, 0);
                Game_DosSetCarry(regs, 0);
                return 1;
            case 0x10:
                page = (uint8_t)(Game_DosBX(regs) >> 8);
                Game_DosSetCarry(regs, 0);
                return 1;
            case 0x11:
                regs->eax = (regs->eax & 0xffff0000u) | mode;
                Game_DosSetCarry(regs, 0);
                return 1;
            case 0x12:
                Game_DosSetAX(regs, 0);
                Game_DosSetCarry(regs, 0);
                return 1;
            case 0x13:
                Game_DosSetAX(regs, 0);
                Game_DosSetCarry(regs, 0);
                return 1;
            default:
                Game_DosSetCarry(regs, 0);
                return 1;
        }
    }
    case 0x4a: {
        /* Resize memory block.  DOS4GW's start-up calls this to shrink its
         * own block and release the low memory below it.  AX carries the
         * block's segment back, not a size: the extender stores whatever
         * comes back as the block it keeps using, and the arena is one
         * contiguous block, so the segment never changes.  BX carries the
         * largest free block, which is what sizes the structures carved
         * out afterwards. */
        uint16_t block = Game_DosBX(regs);
        uint32_t available = Game_DosMemFreeParagraphs();

        Game_DosSetAX(regs, block);
        Game_DosSetBX(regs, (uint16_t)available);
        Game_DosSetCarry(regs, 0);
        return 1;
    }
    case 0x51:
    case 0x62:
        /* Get PSP segment. */
        Game_DosSetBX(regs, (uint16_t)(IGN_LOWMEM_BASE >> 4));
        Game_DosSetCarry(regs, 0);
        return 1;
    case 0x48: {
        if (Game_DosAL(regs) == 0x00u) {
            /* Get memory map: DX:BX is a buffer, and the map is a list of
             * paragraph-count/type words ended by a zero word.  The
             * extender reads this to size its arena, so the whole emulated
             * conventional window is reported as available to it. */
            uint8_t *map = Game_DosMemPtr((((uint32_t)regs->edx) << 4) | Game_DosBX(regs), 1);
            if (map == NULL) {
                Game_DosSetAX(regs, 9);
                Game_DosSetCarry(regs, 1);
                return 1;
            }
            map[0] = (uint8_t)((IGN_LOWMEM_SIZE / 16u) >> 8);
            map[1] = (uint8_t)((IGN_LOWMEM_SIZE / 16u) >> 16);
            map[2] = 3; /* available to the program */
            map[3] = 0;
            map[4] = 0;
            map[5] = 0;
            Game_DosSetAX(regs, 0);
            Game_DosSetBX(regs, (uint16_t)regs->edx);
            Game_DosSetCX(regs, Game_DosBX(regs));
            Game_DosSetCarry(regs, 0);
            return 1;
        }
        return 0;
    }
    case 0xff:
        /* DOS/4GW private service, AX=FF00h, DX=78h: the extender asks
         * whether the private interface is present.  AL decides, and AL=0
         * sends it into its legacy fallback (loc_560F0 -> loc_56132), which
         * leaves the arena top loc_D8000 unset and never asks the extender
         * to map anything.  Answer success so the modern path runs. */
        Game_DosSetAL(regs, 1);
        Game_DosSetCarry(regs, 0);
        return 1;
    case 0xf3:
        /* AX=F304h: the C library's FPU emulator, once it has set vector 7
         * (loc_6F6BF), tells the extender about it.  The result is not read;
         * this one has no emulator to tell. */
        Game_DosError(regs, 1);
        return 1;
    default:
        return 0;
    }
}

/* INT 31h, what only this game asks for; the rest is Game_dosint.c's. */
static int dpmi_call(Game_DosRegs *regs)
{
    switch (Game_DosAX(regs)) {
    case 0x0005: {
        /* Get memory map: SI = selector, ES:DI = buffer.  Entries are
         * size/type/handle dwords; the extender only needs to know that
         * the conventional window exists and is its arena. */
        uint8_t *map = (uint8_t *)Game_DosGuestPointer(regs->edi);
        if (map == NULL) {
            Game_DosSetAX(regs, 0x8001u);
            Game_DosSetCarry(regs, 1);
            return 1;
        }
        map[0] = (uint8_t)IGN_LOWMEM_SIZE;
        map[1] = (uint8_t)(IGN_LOWMEM_SIZE >> 8);
        map[2] = (uint8_t)(IGN_LOWMEM_SIZE >> 16);
        map[3] = (uint8_t)(IGN_LOWMEM_SIZE >> 24);
        map[4] = 1; /* used: the flat model has no separate host space */
        memset(map + 5, 0, 15);
        Game_DosSetBX(regs, (uint16_t)Game_DosMemFreeParagraphs());
        Game_DosSetCX(regs, regs->edi);
        Game_DosSetCarry(regs, 0);
        return 1;
    }
    case 0x0300: {
        /* Simulate a real-mode interrupt: BL = vector, ES:EDI = the 50-byte
         * register structure (edi, esi, ebp, -, ebx, edx, ecx, eax, flags,
         * es).  MSCDEX (INT 2Fh AH=15h) tells the game a CD-ROM drive is
         * there, and VBE (INT 10h) its modes. */
        uint32_t *rm = (uint32_t *)Game_DosGuestPointer(regs->edi);
        if ((regs->ebx & 0xffu) == 0x2fu && Game_DosCdCall((Game_DosRegs *)rm, ((uint16_t *)rm)[0x22 / 2])) {
            Game_DosSetCarry(regs, 0);
            return 1;
        }
        if ((regs->ebx & 0xffu) == 0x10u && rm[7] == 0x4f00u) {
            /* VBE controller information: a 2.0 block with only the
             * standard VGA mode 13h in the mode list. */
            const uint32_t es = ((uint16_t *)rm)[0x22 / 2];
            uint8_t *block = Game_DosMemPtr((es << 4) + (rm[0] & 0xffffu), 1);
            if (block != NULL) {
                const uint32_t list = (es << 4) + (rm[0] & 0xffffu) + 0x40u;
                memset(block, 0, 0x100);
                memcpy(block, "VESA", 4);
                block[4] = 0x00; block[5] = 0x02;
                *(uint32_t *)(block + 0x0e) = ((list >> 4) << 16) | (list & 0xfu);
                block[0x12] = 0x10;                       /* 1 MB, in 64 KB units */
                ((uint16_t *)(block + 0x40))[0] = 0x13;
                ((uint16_t *)(block + 0x40))[1] = 0xffff;
                rm[7] = 0x004fu;
                Game_DosSetCarry(regs, 0);
                return 1;
            }
        }
        if ((regs->ebx & 0xffu) == 0x10u && rm[7] == 0x4f01u) {
            /* VBE mode information, banked 8-bit packed-pixel modes only. */
            const uint32_t es = ((uint16_t *)rm)[0x22 / 2];
            uint8_t *block = Game_DosMemPtr((es << 4) + (rm[0] & 0xffffu), 1);
            uint16_t width, height;
            if (block != NULL && vbe_find_mode((uint16_t)(rm[6] & 0x1ffu), &width, &height) != NULL) {
                memset(block, 0, 0x100);
                *(uint16_t *)(block + 0x00) = 0x001b;     /* supported, colour, graphics, no VGA-compatible bit */
                block[2] = 7;                             /* window A: relocatable, readable, writable */
                *(uint16_t *)(block + 0x04) = 64;         /* granularity, KB */
                *(uint16_t *)(block + 0x06) = 64;         /* window size, KB */
                *(uint16_t *)(block + 0x08) = 0xa000;
                *(uint16_t *)(block + 0x10) = width;
                *(uint16_t *)(block + 0x12) = width;
                *(uint16_t *)(block + 0x14) = height;
                block[0x16] = 8; block[0x17] = 16; block[0x18] = 1; block[0x19] = 8;
                block[0x1a] = 1; block[0x1b] = 4;
                rm[7] = 0x004fu;
            } else {
                rm[7] = 0x014fu;
            }
            Game_DosSetCarry(regs, 0);
            return 1;
        }
        if (trace_int())
            fprintf(stderr, "  rm int %02x eax=%08x ebx=%08x ecx=%08x edx=%08x es=%04x\n", (unsigned)(regs->ebx & 0xffu), rm[7], rm[4], rm[6], rm[5], (unsigned)(((uint16_t *)rm)[0x22 / 2]));
        Game_DosSetAX(regs, 0x8001);
        Game_DosSetCarry(regs, 1);
        return 1;
    }
    case 0x0500: {
        /* Free memory information, 48 bytes at ES:EDI.  The largest free
         * block in bytes, then page counts; -1 where there is nothing to
         * tell (no paging, no separate linear space), the rest reserved,
         * all ones. */
        uint8_t *structure = (uint8_t *)Game_DosGuestPointer(regs->edi);
        const uint32_t pages = Game_DosMemFreeBytes() / 4096u;
        memset(structure, 0xff, 0x30);
        structure[0x00] = (uint8_t)(Game_DosMemFreeBytes() >> 8);
        structure[0x01] = (uint8_t)(Game_DosMemFreeBytes() >> 16);
        structure[0x02] = (uint8_t)(Game_DosMemFreeBytes() >> 24);
        structure[0x04] = (uint8_t)(pages >> 8);
        structure[0x05] = (uint8_t)(pages >> 16);
        structure[0x08] = structure[0x04];
        structure[0x09] = structure[0x05];
        structure[0x10] = structure[0x04];
        structure[0x11] = structure[0x05];
        structure[0x14] = structure[0x04];
        structure[0x15] = structure[0x05];
        structure[0x18] = structure[0x04];
        structure[0x19] = structure[0x05];
        Game_DosSetCarry(regs, 0);
        return 1;
    }
    default:
        return 0;
    }
}

/* The privileged-register and descriptor-table shadows the translated
 * `mov cr0`/`lsl`/`smsw`/`sidt` load (instruction_replacements.sci). The
 * fake IDT behind ign_idt_base is never dispatched through. */
/* WATCOM int386x() dispatches a software interrupt by returning into a raw
 * `int N / ret` stub; loc_84230 stashes N here and returns into
 * ign_int86_thunk instead (see Game-llasm.llasm). */
uint32_t ign_int86_no;
uint32_t ign_cr0 = 0x13;
uint32_t ign_ds_limit;
/* SR emits a direct data alias for the MSW shadow used by `smsw [loc_38086]`.
 * Keep a host-side backing object for it so the generated LLASM resolves the
 * symbol without inventing a bogus guest-only layout. */
volatile uint16_t loc_38086 = 0;
static uint8_t ign_idt[2048];
uint32_t ign_idt_base;

/* The animation player's frame decoder. The original keeps it as machine code
 * in its data object, which the recompiler does not translate, so the 255-opcode
 * stream is decoded here: EAX points at the player record (packed: frame buffer
 * at +4, frame count word at +8, loop word at +0xA, frame counter word at +0x14,
 * start of the stream at +0x1A, read position at +0x1E). The frame is a delta
 * painted into the persistent buffer; the result in EAX is 0 when the clip is
 * over and does not loop, else 1, and -1 when the record is not open. */
void CCALL ign_cdp_decode(_cpu *cpu)
{
    uint8_t *record = (uint8_t *)GAME_GUEST32_TO_PTR(cpu->_eax);
    uint32_t stream_at, buffer_at;
    const uint8_t *src;
    uint8_t *dst;
    uint32_t open;
    uint16_t frames, counter, loop;

    memcpy(&open, record + 0x16, 4);
    if (open == 0) {
        cpu->_eax = 0xffffffffu;
        return;
    }
    memcpy(&stream_at, record + 0x1e, 4);
    memcpy(&buffer_at, record + 4, 4);
    src = (const uint8_t *)GAME_GUEST32_TO_PTR(stream_at);
    dst = (uint8_t *)GAME_GUEST32_TO_PTR(buffer_at);

    for (;;) {
        const uint8_t code = *src++;

        if (code < 246) {
            *dst++ = code;
        } else if (code == 246) {
            *dst++ = *src++;
        } else if (code <= 250) {
            dst += code - 245;
        } else if (code == 251) {
            dst += *src++;
        } else if (code == 252) {
            uint16_t skip;
            memcpy(&skip, src, 2);
            src += 2;
            dst += skip;
        } else if (code == 253) {
            uint8_t count = src[0];
            const uint8_t value = src[1];
            src += 2;
            do { *dst++ = value; } while (--count != 0);
        } else if (code == 254) {
            uint16_t count;
            memcpy(&count, src, 2);
            src += 2;
            {
                const uint8_t value = *src++;
                do { *dst++ = value; } while (--count != 0);
            }
        } else {
            break;
        }
    }

    stream_at = GAME_PTR_TO_GUEST32(src);
    memcpy(record + 0x1e, &stream_at, 4);
    memcpy(&counter, record + 0x14, 2);
    counter++;
    memcpy(&frames, record + 8, 2);
    cpu->_eax = 1;
    if (frames == counter) {
        memcpy(record + 0x1e, record + 0x1a, 4);
        counter = 0;
        memcpy(&loop, record + 0xa, 2);
        if (loop != 1) cpu->_eax = 0;
    }
    memcpy(record + 0x14, &counter, 2);
}

/* Frame limiter, run at the start of the game's per-frame step. The original
 * paces itself on nothing but its own speed and scales every movement by the
 * measured frame time, so left alone the port spins at over a thousand frames a
 * second. 70 Hz is the refresh rate of VGA mode 13h; IGN_FPS overrides it. */
void IGN_FrameLimit(void)
{
    static uint64_t next;
    static uint64_t period;
    const uint64_t frequency = SDL_GetPerformanceFrequency();
    uint64_t now = SDL_GetPerformanceCounter();

    if (period == 0) {
        const char *text = getenv("IGN_FPS");
        int fps = (text != NULL) ? atoi(text) : 70;

        if (fps < 1) fps = 70;
        period = frequency / (uint64_t)fps;
        next = now;
    }
    if (now < next) {
        const uint64_t wait_ms = (next - now) * 1000u / frequency;

        if (wait_ms > 1u) SDL_Delay((uint32_t)(wait_ms - 1u));
        while ((now = SDL_GetPerformanceCounter()) < next) { }
    }
    next += period;
    /* after a stall (loading, a window drag) start over rather than catch up */
    if (now > next + 4u * period) next = now + period;
}

/* Called by every ACTION_* macro (see llasm/macros.llinc) at guest backward
 * jumps and calls. */
void SR_CheckTimer(void)
{
    static uint32_t last_present;
    const uint32_t now = SDL_GetTicks();

    /* the window was closed: leave the guest code (Game_MainThread then reports 0) */
    if (Thread_Exit) Game_StopMain();

    Game_DosKbdDrain();
    if (now - last_present >= 14u) {
        Game_DosRequestPresent();
        last_present = now;
    }
}

/* This game's services, before Game_dosint.c's. */
int Game_DosInterrupt(uint8_t number, Game_DosRegs *regs)
{
    switch (number) {
    case 0x03:
        if (!Game_CallGuestInterrupt(number)) Game_DosSetCarry(regs, 0);
        return 1;
    case 0x10:
        if (Game_DosAX(regs) == 0x4f02u) {
            uint16_t width, height;
            if (vbe_find_mode((uint16_t)(regs->ebx & 0x1ffu), &width, &height) != NULL && !(regs->ebx & 0x4000u)) {
                vbe_set_size(width, height, !(regs->ebx & 0x8000u));
                Game_DosSetAX(regs, 0x004f);
            } else {
                Game_DosSetAX(regs, 0x014f);
            }
            Game_DosSetCarry(regs, 0);
            return 1;
        }
        if (Game_DosAX(regs) == 0x4f05u) {
            if (((regs->ebx >> 8) & 0xffu) == 0) vbe_select_bank(regs->edx & 0xffffu);
            else Game_DosSetDX(regs, (uint16_t)vbe_bank);
            Game_DosSetAX(regs, 0x004f);
            Game_DosSetCarry(regs, 0);
            return 1;
        }
        if (Game_DosAH(regs) == 0x00) {
            /* Real DOS: mode 13h is the base VGA startup mode. */
            if (Game_DosAL(regs) == 0x13) vbe_set_size(320, 200, 1);
            Game_DosSetAX(regs, 0x0013u);
            Game_DosSetCarry(regs, 0);
            return 1;
        }
        if (Game_DosAH(regs) == 0x0f) {
            /* Provide the basic current-video-mode result expected by BIOS callers. */
            Game_DosSetAX(regs, 0x0013u);
            Game_DosSetCarry(regs, 0);
            return 1;
        }
        return 0;
    case 0x1a:
        /* The game installs its own keyboard handler (vector 9) and reads port
         * 60h from it; it polls the BIOS clock all the time, which is where
         * waiting codes get delivered.  The clock itself is Game_dosint.c's. */
        Game_DosKbdDeliverIrq();
        return 0;
    case 0x21:
        return dos_call(regs);
    case 0x31:
        return dpmi_call(regs);
    case 0x33:
        /* DOS4GW does not raise INT 21h from protected mode: it re-enters
         * its own service interrupt with AH holding the DOS function it
         * wants (AX = 0x44xx, the low byte carrying flags, e.g. 0x3D01 for
         * an open with AL=1). AH therefore already is the INT 21h selector,
         * so the DOS services take it unchanged. 60 of these sites exist in
         * the extender and in the game's own runtime calls. */
        Game_DosDispatch(0x21, regs);
        return 1;
    case 0x49:
        /* The extender's DPMI entry, carrying the DPMI function number in
         * AX exactly as INT 31h does. */
        Game_DosDispatch(0x31, regs);
        return 1;
    default:
        return 0;
    }
}

uint32_t CCALL X86_ReadFsDword(uint32_t addr)
{
    /* TODO: FS segment */
    (void)addr;
    return 0;
}
void CCALL X86_WriteFsDword(uint32_t addr, uint32_t value)
{
    /* TODO: FS segment */
    (void)addr;
    (void)value;
}
void Game_DumpGuestMemory(void)
{
    /* TODO: obj0+obj1+obj2 for a crash report. */
}

#if defined(_WIN32)
/* A crash report for the game thread: where the host code stopped and the
 * guest registers and stack at that point. */
static LONG WINAPI crash_report(EXCEPTION_POINTERS *info)
{
    _cpu *cpu = x86_initialize_cpu();
    const uint32_t *stack = (const uint32_t *)(uintptr_t)(pointer_offset + cpu->_esp);
    unsigned int index;

    fprintf(stderr, "crash %08lx at %p, address %p\n", (unsigned long)info->ExceptionRecord->ExceptionCode,
            info->ExceptionRecord->ExceptionAddress,
            info->ExceptionRecord->NumberParameters > 1 ? (void *)info->ExceptionRecord->ExceptionInformation[1] : NULL);
    fprintf(stderr, "eax=%08x ecx=%08x edx=%08x ebx=%08x esp=%08x ebp=%08x esi=%08x edi=%08x\n",
            cpu->_eax, cpu->_ecx, cpu->_edx, cpu->_ebx, cpu->_esp, cpu->_ebp, cpu->_esi, cpu->_edi);
    for (index = 0; index < 16; index++) fprintf(stderr, "%08x ", stack[index]);
    fprintf(stderr, "\n");
    fflush(stderr);
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

int IGN_RuntimeInit(void)
{
#if defined(_WIN32)
    SetUnhandledExceptionFilter(crash_report);
#endif
    uint16_t psp_top;
    uint16_t env_segment;

    ign_idt_base = GAME_PTR_TO_GUEST32(ign_idt);
    ign_ds_limit = 0x00ffffffu;
    Game_FrameBuffer = (uint8_t *)x86_malloc(IGN_VIDEO_MEMORY);
    if (Game_FrameBuffer == NULL) {
        fprintf(stderr, "Ignition: video memory allocation failed (%u bytes)\n", IGN_VIDEO_MEMORY);
        return -1;
    }
    memset(Game_FrameBuffer, 0, IGN_VIDEO_MEMORY);
    framebuffer = (uint8_t *)Game_FrameBuffer;
    vga_window_buffer = (uint8_t *)x86_malloc(IGN_VGA_WINDOW);
    if (vga_window_buffer == NULL) {
        fprintf(stderr, "Ignition: VGA window allocation failed (%u bytes)\n", IGN_VGA_WINDOW);
        return -1;
    }
    memset(vga_window_buffer, 0, IGN_VGA_WINDOW);
    ign_vga_window = GAME_PTR_TO_GUEST32(vga_window_buffer);

    if (Game_DosRuntimeInit(IGN_LOWMEM_BASE, IGN_LOWMEM_SIZE, IGN_ARENA_START,
                            GAME_PTR_TO_GUEST32(c_ign_null_isr)) != 0) return -1;
    ign_env_block = GAME_PTR_TO_GUEST32(Game_DosMemBase() + IGN_ENV_OFFSET);
    environ_array[0] = ign_env_block;
    environ_array[1] = 0;
    ign_environ = GAME_PTR_TO_GUEST32(environ_array);

    psp_top = (uint16_t)((IGN_LOWMEM_BASE + IGN_LOWMEM_SIZE) >> 4);
    memcpy(Game_DosMemBase() + 0x5c, &psp_top, sizeof(psp_top));
    env_segment = (uint16_t)((IGN_LOWMEM_BASE + IGN_ENV_OFFSET) >> 4);
    memcpy(Game_DosMemBase() + 0x2c, &env_segment, sizeof(env_segment));
    /* DOS environment block: the card the game's sound driver looks for in
     * BLASTER, then the terminating NUL. */
    memcpy(Game_DosMemBase() + IGN_ENV_OFFSET, IGN_SB_BLASTER, sizeof(IGN_SB_BLASTER));
    /* DOS command tail at PSP:80h (filled from main args when available). */
    psp_write_command_tail();

    if (Game_CdInit(Game_DataRoot()) != 0) {
        fprintf(stderr, "Ignition: no usable CD image or disc directory in %s; set IGN_CD_IMAGE or IGN_DATA_DIR\n",
                Game_DataRoot());
        return -1;
    }

    Game_MusicInit();

    Game_ScreenWindow = Game_FrameBuffer;
    Game_ScreenWindowNum = 0;
    return 0;
}

void IGN_RuntimeDeinit(void)
{
    Game_MusicDeinit();
    Game_CdDeinit();
    IGN_SbShutdown();
    Game_DosRuntimeDeinit();
}

void IGN_RuntimeSetMainArgs(int argc, char *argv[])
{
    runtime_argc = argc;
    runtime_argv = argv;
    psp_write_command_tail();
}

#ifdef __cplusplus
}
#endif
