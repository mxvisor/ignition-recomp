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
void CCALL ign_cdp_decode(_cpu *cpu)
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
uint32_t CCALL RegOpenKeyExA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4;
    return 2; /* ERROR_FILE_NOT_FOUND */
}

uint32_t CCALL RegQueryValueExA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return 2; /* ERROR_FILE_NOT_FOUND */
}

uint32_t CCALL RegCloseKey_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* Ignition does not spawn helper programs; ERROR_FILE_NOT_FOUND is what
 * Windows returns for a command it cannot start. */
uint32_t CCALL WinExec_c(uint32_t a0, uint32_t a1)
{
    (void)a1;
    fprintf(stderr, "WinExec: not started: %s\n", (a0 != 0) ? (const char *)GUEST_MEM(a0) : "");
    return 2; /* ERROR_FILE_NOT_FOUND */
}

/* Ignition's audio is CD tracks through MCI plus wave sound effects; it opens
 * no MIDI stream.  Fail the way a machine with no MIDI device would. */
uint32_t CCALL midiStreamOpen_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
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

uint32_t CCALL DirectDrawEnumerateA_c(uint32_t a0, uint32_t a1)
{
    return Winapi_DirectDrawEnumerate(a0, a1);
}

uint32_t CCALL GetWindowLongA_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

uint32_t CCALL SetWindowLongA_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
    return 0;
}

uint32_t CCALL GetClientRect_c(uint32_t a0, uint32_t a1)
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

uint32_t CCALL GetWindowRect_c(uint32_t a0, uint32_t a1)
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

uint32_t CCALL SendMessageA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

uint32_t CCALL SetForegroundWindow_c(uint32_t a0)
{
    (void)a0;
    return 1;
}

/* Microseconds since the first call, plus one second.  The game keeps absolute times in
 * its own state and treats the gap to a zero-initialised "last time" as time passed, so
 * a clock that starts at the machine's uptime makes its first frame days long. */
static uint64_t ign_now_us(void)
{
    static uint64_t base;
    struct timespec ts;
    uint64_t now;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    now = (uint64_t)ts.tv_sec * 1000000ULL + (uint64_t)ts.tv_nsec / 1000u;
    if (base == 0) base = now;
    return now - base + 1000000ULL;
}

uint32_t CCALL SystemParametersInfoA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

uint32_t CCALL SetWindowTextA_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 1;
}

/* Events.  The program is single-threaded, so an event is a flag: nothing else can set it
 * while it waits, and the only caller that blocks is bounded by its timeout. */
uint32_t CCALL CreateEventA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    handle h;

    (void)a0; (void)a3; /* security attributes, name */

    h = Winapi_AllocHandle();
    if (h == NULL) return 0;

    h->handle_type = HT_EVENT;
    h->eh.manual_reset = (a1 != 0);
    h->eh.signaled = (a2 != 0);

    return GUEST_ADDR(h);
}

uint32_t CCALL SetEvent_c(uint32_t a0)
{
    handle h = (handle)GUEST_MEM(a0);

    if (h == NULL || h->handle_type != HT_EVENT) return 0;
    h->eh.signaled = 1;
    return 1;
}

uint32_t CCALL ResetEvent_c(uint32_t a0)
{
    handle h = (handle)GUEST_MEM(a0);

    if (h == NULL || h->handle_type != HT_EVENT) return 0;
    h->eh.signaled = 0;
    return 1;
}

uint32_t CCALL WaitForSingleObject_c(uint32_t a0, uint32_t a1)
{
    handle h = (handle)GUEST_MEM(a0);
    uint64_t deadline = ign_now_us() + (uint64_t)a1 * 1000;

    if (h == NULL || h->handle_type != HT_EVENT) return 0xFFFFFFFFu; /* WAIT_FAILED */

    while (!h->eh.signaled)
    {
        if (a1 != 0xFFFFFFFFu && ign_now_us() >= deadline) return 0x102; /* WAIT_TIMEOUT */
        usleep(1000);
    }
    if (!h->eh.manual_reset) h->eh.signaled = 0;
    return 0; /* WAIT_OBJECT_0 */
}

uint32_t CCALL SetTimer_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 1;
}

uint32_t CCALL KillTimer_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 1;
}

uint32_t CCALL BeginPaint_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

uint32_t CCALL EndPaint_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 1;
}

uint32_t CCALL FillRect_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
    return 1;
}

uint32_t CCALL SetEnvironmentVariableA_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 1;
}

uint32_t CCALL CompareStringA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return 2; /* CSTR_EQUAL */
}

uint32_t CCALL CompareStringW_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return 2;
}

uint32_t CCALL RaiseException_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

uint32_t CCALL GetFileInformationByHandle_c(uint32_t a0, uint32_t a1)
{
    (void)a0;
    if (a1 != 0)
    {
        memset(GUEST_MEM(a1), 0, 52); /* BY_HANDLE_FILE_INFORMATION size approx */
    }
    return 1;
}
