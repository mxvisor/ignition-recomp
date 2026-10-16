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

/* Real behaviour for the Win32 imports Ignition needs beyond what the
 * inherited Win32 runtime (WinApi-kernel32.c, WinApi-user32.c, WinApi-gdi32.c,
 * ...) and the DirectX helpers provide.  The generated WinApi-game.c holds weak
 * stubs for every import; every strong definition here overrides its stub.
 * Functions are added as runtime testing demands.
 *
 * Guest pointers: the recompiled code stores 32-bit addresses (host value
 * minus pointer_offset).  Arguments arrive as raw uint32_t, so convert with
 * GUEST_PTR / GUEST_VAL. */

#include "WinApi-game.h"
#include "WinApi-guest.h"
#include "WinApi.h"
#include "Game_memory.h"
#include "CLIB.h"
#include "llasm_cpu.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(PTROFS_64BIT)
/* pointer_offset: Game_memory.h */
#define GUEST_MEM(a) ((void *)(uintptr_t)((a) ? ((uint64_t)(a) + pointer_offset) : 0))
#define GUEST_ADDR(p) ((uint32_t)((p) ? ((uintptr_t)(p) - pointer_offset) : 0))
#else
#define GUEST_MEM(a) ((void *)(uintptr_t)(a))
#define GUEST_ADDR(p) ((uint32_t)(uintptr_t)(p))
#endif

/* ----------------------------------------------------------- animation */

/* The animation player's frame decoder.  The original keeps it as machine code
 * in its data section, which the recompiler does not translate, so the
 * 255-opcode stream is decoded here: EAX points at the player record (packed:
 * frame buffer at +4, frame count word at +8, loop word at +0xA, frame counter
 * word at +0x14, start of the stream at +0x1A, read position at +0x1E).  The
 * frame is a delta painted into the persistent buffer; the result in EAX is 0
 * when the clip is over and does not loop, else 1. */
extern "C" void CCALL ign_cdp_decode(_cpu *cpu)
{
    uint8_t *record = (uint8_t *)GUEST_MEM(cpu->_eax);
    uint32_t stream_at, buffer_at;
    const uint8_t *src;
    uint8_t *dst;
    uint16_t frames, counter, loop;

    memcpy(&stream_at, record + 0x1e, 4);
    memcpy(&buffer_at, record + 4, 4);
    src = (const uint8_t *)GUEST_MEM(stream_at);
    dst = (uint8_t *)GUEST_MEM(buffer_at);

    for (;;)
    {
        const uint8_t code = *src++;

        if (code < 246)
            *dst++ = code;
        else if (code == 246)
            *dst++ = *src++;
        else if (code <= 250)
            dst += code - 245;
        else if (code == 251)
            dst += *src++;
        else if (code == 252)
        {
            uint16_t skip;
            memcpy(&skip, src, 2);
            src += 2;
            dst += skip;
        }
        else if (code == 253)
        {
            uint8_t count = src[0];
            const uint8_t value = src[1];
            src += 2;
            do { *dst++ = value; } while (--count != 0);
        }
        else if (code == 254)
        {
            uint16_t count;
            uint8_t value;
            memcpy(&count, src, 2);
            value = src[2];
            src += 3;
            do { *dst++ = value; } while (--count != 0);
        }
        else
            break;
    }

    stream_at = GUEST_ADDR(src);
    memcpy(record + 0x1e, &stream_at, 4);
    memcpy(&counter, record + 0x14, 2);
    counter++;
    memcpy(&frames, record + 8, 2);
    cpu->_eax = 1;
    if (frames == counter)
    {
        memcpy(record + 0x1e, record + 0x1a, 4);
        counter = 0;
        memcpy(&loop, record + 0xa, 2);
        if (loop != 1) cpu->_eax = 0;
    }
    memcpy(record + 0x14, &counter, 2);
}

/* --------------------------------------------------------------- registry */

/* Ignition reads its configuration from files in the game directory, not from
 * the registry, and its imports include no registry function at all: every key
 * is simply absent. */
extern "C" uint32_t CCALL RegOpenKeyExA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4;
    return 2; /* ERROR_FILE_NOT_FOUND */
}

extern "C" uint32_t CCALL RegQueryValueExA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return 2; /* ERROR_FILE_NOT_FOUND */
}

extern "C" uint32_t CCALL RegCloseKey_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* Ignition does not spawn helper programs; ERROR_FILE_NOT_FOUND is what
 * Windows returns for a command it cannot start. */
extern "C" uint32_t CCALL WinExec_c(uint32_t a0, uint32_t a1)
{
    (void)a1;
    fprintf(stderr, "WinExec: not started: %s\n", (a0 != 0) ? (const char *)GUEST_MEM(a0) : "");
    return 2; /* ERROR_FILE_NOT_FOUND */
}

/* Ignition's audio is CD tracks through MCI plus wave sound effects; it opens
 * no MIDI stream.  Fail the way a machine with no MIDI device would. */
extern "C" uint32_t CCALL midiStreamOpen_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    if (a0 != 0) *(uint32_t *)GUEST_MEM(a0) = 0;
    return 6; /* MMSYSERR_NODRIVER */
}

#ifdef __cplusplus
}
#endif

/* DirectX stubs (minimal) */
#ifdef __cplusplus
extern "C"
#endif
uint32_t Winapi_DirectDrawEnumerate(uint32_t callback, uint32_t context);  /* WinApi-ddraw.c */

extern "C" uint32_t CCALL DirectDrawEnumerateA_c(uint32_t a0, uint32_t a1)
{
    return Winapi_DirectDrawEnumerate(a0, a1);
}

extern "C" uint32_t CCALL GetWindowLongA_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

extern "C" uint32_t CCALL SetWindowLongA_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
    return 0;
}

extern "C" uint32_t CCALL GetClientRect_c(uint32_t a0, uint32_t a1)
{
    /* Ignition's window is 640x480 (the "640X480" display mode; "320X200" is
     * the other one it offers).  A RECT is four LONGs: left, top, right,
     * bottom. */
    (void)a0;
    if (a1 != 0)
    {
        uint32_t *r = (uint32_t*)GUEST_MEM(a1);
        r[0] = r[1] = 0;
        r[2] = 640; r[3] = 480;
    }
    return 1;
}

extern "C" uint32_t CCALL GetWindowRect_c(uint32_t a0, uint32_t a1)
{
    (void)a0;
    if (a1 != 0)
    {
        uint32_t *r = (uint32_t*)GUEST_MEM(a1);
        r[0] = r[1] = 0;
        r[2] = 640; r[3] = 480;
    }
    return 1;
}

extern "C" uint32_t CCALL SendMessageA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

extern "C" uint32_t CCALL SetForegroundWindow_c(uint32_t a0)
{
    (void)a0;
    return 1;
}

extern "C" uint32_t CCALL SystemParametersInfoA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

extern "C" uint32_t CCALL SetWindowTextA_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 1;
}

extern "C" uint32_t CCALL SetTimer_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 1;
}

extern "C" uint32_t CCALL KillTimer_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 1;
}

extern "C" uint32_t CCALL BeginPaint_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

extern "C" uint32_t CCALL EndPaint_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 1;
}

extern "C" uint32_t CCALL FillRect_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
    return 1;
}

extern "C" uint32_t CCALL SetEnvironmentVariableA_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 1;
}

extern "C" uint32_t CCALL CompareStringA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return 2; /* CSTR_EQUAL */
}

extern "C" uint32_t CCALL CompareStringW_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return 2;
}

extern "C" uint32_t CCALL RaiseException_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

extern "C" uint32_t CCALL GetFileInformationByHandle_c(uint32_t a0, uint32_t a1)
{
    (void)a0;
    if (a1 != 0)
    {
        memset(GUEST_MEM(a1), 0, 52); /* BY_HANDLE_FILE_INFORMATION size approx */
    }
    return 1;
}

/* ----------------------------------------------------------- SR filesystem */

extern "C" uint32_t CCALL SR__nmalloc_c(uint32_t size)
{
    if (size == 0) size = 1;
    void *ptr = x86_malloc(size);
    return GUEST_ADDR(ptr);
}

extern "C" void CCALL SR__nfree_c(uint32_t ptr)
{
    if (ptr == 0) return;
    x86_free(GUEST_MEM(ptr));
}

extern "C" uint32_t CCALL SR_close_c(uint32_t handle)
{
    (void)handle;
    return 0;
}

extern "C" uint32_t CCALL SR_fclose_c(uint32_t stream)
{
    (void)stream;
    return 0;
}

extern "C" uint32_t CCALL SR_fopen_c(uint32_t a0, uint32_t a1)
{
    const char *filename = (const char *)GUEST_MEM(a0);
    const char *mode = (const char *)GUEST_MEM(a1);
    FILE *f = fopen(filename, mode);
    return GUEST_ADDR(f);
}

extern "C" uint32_t CCALL SR_fprintf_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

extern "C" uint32_t CCALL SR_fread_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

extern "C" uint32_t CCALL SR_fscanf_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

extern "C" uint32_t CCALL SR_fseek_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

extern "C" uint32_t CCALL SR_fwrite_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

extern "C" uint32_t CCALL SR_open_c(uint32_t a0, uint32_t a1)
{
    const char *filename = (const char *)GUEST_MEM(a0);
    int mode = (int)a1;
    char fopen_mode[8] = {0};
    int idx = 0;

    /* Map Windows _open flags to fopen modes */
    if ((mode & 3) == 0) fopen_mode[idx++] = 'r';           /* O_RDONLY */
    else if ((mode & 3) == 1) fopen_mode[idx++] = 'w';      /* O_WRONLY */
    else fopen_mode[idx++] = 'r';                           /* O_RDWR */

    if (mode & 0x0100) fopen_mode[idx++] = '+';             /* O_RDWR */
    if (mode & 0x0200) fopen_mode[idx++] = 'w';             /* O_CREAT */
    if (mode & 0x0400) fopen_mode[idx++] = 'w';             /* O_TRUNC */
    if (mode & 0x8000) fopen_mode[idx++] = 'b';             /* O_BINARY */

    if (fopen_mode[0] == 'r' && fopen_mode[1] == 'w') fopen_mode[1] = '+';
    if (fopen_mode[0] == 'w' && fopen_mode[1] != '+') fopen_mode[idx++] = '+';

    FILE *f = fopen(filename, fopen_mode);
    return GUEST_ADDR(f);
}

extern "C" uint32_t CCALL SR_printf_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

extern "C" uint32_t CCALL SR_read_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

extern "C" uint32_t CCALL SR_sprintf_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

extern "C" uint32_t CCALL SR_CheckTimer_c(void)
{
    return 0;
}

/* ----------------------------------------------------------- Ignition internals */

extern "C" void CCALL ign_cr0_c(void)
{
    /* CR0 register shadow */
}

extern "C" void CCALL ign_ds_limit_c(void)
{
    /* DS limit shadow */
}

extern "C" void CCALL ign_environ_c(void)
{
    /* Environment block shadow */
}

extern "C" void CCALL ign_env_block_c(void)
{
    /* Environment block shadow */
}

extern "C" void CCALL ign_idt_base_c(_cpu *cpu)
{
    /* IDT base shadow - store/load */
    (void)cpu;
}

extern "C" void CCALL ign_init_table_c(_cpu *cpu)
{
    /* Initialize table */
    (void)cpu;
}

extern "C" void CCALL ign_int86_no_c(_cpu *cpu)
{
    /* INT 86h - no */
    (void)cpu;
}

extern "C" void CCALL ign_int86_thunk_c(_cpu *cpu)
{
    /* INT 86h thunk */
    (void)cpu;
}

extern "C" void CCALL ign_mode_info_stand_in_c(_cpu *cpu)
{
    /* Mode info stand-in */
    (void)cpu;
}

extern "C" void CCALL ign_vga_window_c(_cpu *cpu)
{
    /* VGA window */
    (void)cpu;
}

/* ----------------------------------------------------------- Ignition runtime */

extern "C" void CCALL IGN_FrameLimit_c(void)
{
    /* Frame rate limiter - stub */
}

extern "C" void CCALL IGN_RunCrtInit_c(void)
{
    /* CRT initialization - stub */
}

extern "C" uint32_t CCALL SR_filelength_c(uint32_t handle)
{
    (void)handle;
    return 0;
}

/* ----------------------------------------------------------- DirectPlay / MCI */

