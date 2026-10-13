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
 * ...) and the DirectX helpers provide.  The generated WinApi-ign.c holds weak
 * stubs for every import; every strong definition here overrides its stub.
 * Functions are added as runtime testing demands.
 *
 * Guest pointers: the recompiled code stores 32-bit addresses (host value
 * minus pointer_offset).  Arguments arrive as raw uint32_t, so convert with
 * GUEST_PTR / GUEST_VAL. */

#include "WinApi-ign.h"
#include "IGN-Guest.h"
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

/* One delay-loaded user32 API is resolved at game start; the thunk is a
 * guest addressable llasm proc. */
extern void MessageBoxA_asm2c(void);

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

/* ---------------------------------------------------------------- version */

extern "C" uint32_t CCALL GetVersion_c(void)
{
    /* Windows 95, version 4.0; the high bit marks 9x for IsWin9x checks. */
    return 0x80000004u;
}

/* -------------------------------------------------------- module / process */

extern "C" uint32_t CCALL GetModuleHandleA_c(uint32_t a0)
{
    (void)a0;
    /* The original ImageBase; only ever compared for equality/passed to the
     * window class, so any stable non-null value works. */
    return 0x00400000u;
}

extern "C" uint32_t CCALL GetModuleFileNameA_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    char path[4096];
    char *dst;
    size_t length;

    (void)a0;
    if (a1 == 0 || a2 == 0) return 0;
    if (getcwd(path, sizeof(path)) != NULL)
    {
        size_t used = strlen(path);
        if (used + 9 < sizeof(path)) strcat(path, "/IGN_WIN.EXE");
    }
    else
    {
        strcpy(path, "IGN_WIN.EXE");
    }
    dst = (char *)GUEST_MEM(a1);
    length = strlen(path);
    if (length >= a2) length = a2 - 1;
    memcpy(dst, path, length);
    dst[length] = 0;
    return (uint32_t)length;
}

static char *ign_command_line;
static int ign_argc;
static char **ign_argv;

/* main.c hands over the port's arguments (its own options already taken out);
 * the game reads its switches (-nointro, -nosound, -windowed, +map ...) from
 * the command line the CRT gets here. */
void Winapi_SetCommandLine(int argc, char *argv[])
{
    ign_argc = argc;
    ign_argv = argv;
}

extern "C" uint32_t CCALL GetCommandLineA_c(void)
{
    if (ign_command_line == NULL)
    {
        static const char program[] = "\"IGN_WIN.EXE\"";
        size_t length = sizeof(program);
        int index;
        char *text;

        for (index = 1; index < ign_argc; index++) length += strlen(ign_argv[index]) + 3;
        ign_command_line = (char *)x86_malloc((unsigned int)length);
        if (ign_command_line == NULL) return 0;

        text = ign_command_line;
        strcpy(text, program);
        for (index = 1; index < ign_argc; index++)
        {
            /* the CRT splits at blanks; quote an argument that has one */
            int quote = (strchr(ign_argv[index], ' ') != NULL) || (strchr(ign_argv[index], '\t') != NULL);
            text += strlen(text);
            sprintf(text, quote ? " \"%s\"" : " %s", ign_argv[index]);
        }
    }
    return GUEST_ADDR(ign_command_line);
}

extern "C" uint32_t CCALL GetStartupInfoA_c(uint32_t a0)
{
    if (a0 != 0)
    {
        /* STARTUPINFOA is 68 bytes on Win32; cb must be its size. */
        memset(GUEST_MEM(a0), 0, 68);
        *(uint32_t *)GUEST_MEM(a0) = 68;
    }
    return 0;
}

/* ------------------------------------------------------------ library load */

extern "C" uint32_t CCALL LoadLibraryA_c(uint32_t a0)
{
    (void)a0;
    /* Pseudo handle; GetProcAddress ignores it.  Never 0 so a delay-load
     * helper sees success. */
    return 0x00060000u;
}

struct ign_proc { const char *name; void (*proc)(void); };

static const struct ign_proc ign_proc_table[] = {
    { "MessageBoxA", MessageBoxA_asm2c },
};

extern "C" uint32_t CCALL GetProcAddress_c(uint32_t a0, uint32_t a1)
{
    const char *name;

    (void)a0;
    if (a1 == 0) return 0;
    name = (const char *)GUEST_MEM(a1);
    for (unsigned int i = 0; i < sizeof(ign_proc_table) / sizeof(ign_proc_table[0]); i++)
    {
        if (strcmp(name, ign_proc_table[i].name) == 0)
        {
            return GUEST_ADDR((void *)ign_proc_table[i].proc);
        }
    }
    return 0;
}

/* ------------------------------------------------------------- exceptions */

static uint32_t ign_prev_filter;

extern "C" uint32_t CCALL SetUnhandledExceptionFilter_c(uint32_t a0)
{
    uint32_t old = ign_prev_filter;
    ign_prev_filter = a0;
    return old;
}

extern "C" uint32_t CCALL UnhandledExceptionFilter_c(uint32_t a0)
{
    (void)a0;
    return 1; /* EXCEPTION_EXECUTE_HANDLER */
}

/* -------------------------------------------------------------- heap/alloc */

#define IGN_HEAP_MAGIC  0x544e5048u
#define IGN_HEAP_ZERO   0x00000008u

typedef struct { uint32_t magic; uint32_t size; } ign_alloc_hdr;

static int ign_heaps[8];

static uint32_t ign_alloc(uint32_t flags, uint32_t size)
{
    uint32_t alloc_size = size;
    if (alloc_size == 0) alloc_size = 1;
    ign_alloc_hdr *block = (ign_alloc_hdr *)x86_malloc(alloc_size + sizeof(ign_alloc_hdr));
    if (block == NULL) { fprintf(stderr, "[ign_alloc FAIL size=%x]\n", size); return 0; }
    /* Always zeroed: Windows hands out fresh zero pages for most early allocations
       and the game's C++ code (e.g. the display mode list) relies on that. */
    (void)flags;
    memset(block + 1, 0, alloc_size);
    block->magic = IGN_HEAP_MAGIC;
    block->size = size;
    return GUEST_ADDR(block + 1);
}

static int ign_release(uint32_t address)
{
    ign_alloc_hdr *block;
    if (address == 0) return 1;
    void *host = GUEST_MEM(address);
    block = (ign_alloc_hdr *)((char *)host - sizeof(ign_alloc_hdr));
    /* Basic sanity check */
    if ((uintptr_t)block < 0x1000) return 0;
    if (block->magic != IGN_HEAP_MAGIC) return 0;
    block->magic = 0;
    x86_free(block);
    return 1;
}

extern "C" uint32_t CCALL HeapCreate_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
    for (int i = 0; i < 8; i++)
    {
        if (!ign_heaps[i]) { ign_heaps[i] = 1; return 0x70000000u + (uint32_t)i; }
    }
    return 0;
}

extern "C" uint32_t CCALL HeapDestroy_c(uint32_t a0)
{
    (void)a0;
    return 1;
}

extern "C" uint32_t CCALL HeapAlloc_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    uint32_t r;
    (void)a0;
    r = ign_alloc(a1, a2);
    return r;
}

extern "C" uint32_t CCALL HeapFree_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    uint32_t r;
    (void)a0; (void)a1;
    r = (uint32_t)ign_release(a2);
    if (r == 0)
    {
        fprintf(stderr, "[HeapFree FAIL h=%x p=%x]\n", a0, a2);
    }
    return r;
}

extern "C" uint32_t CCALL HeapSize_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    ign_alloc_hdr *block;
    (void)a0; (void)a1;
    if (a2 == 0) return (uint32_t)-1;
    block = (ign_alloc_hdr *)GUEST_MEM(a2) - 1;
    if (block->magic != IGN_HEAP_MAGIC) { fprintf(stderr, "[HeapSize p=%x -> BADMAGIC]\n", a2); return (uint32_t)-1; }
    return block->size;
}

extern "C" uint32_t CCALL HeapReAlloc_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    ign_alloc_hdr *block, *grown;
    uint32_t old_size;

    (void)a0;
    if (a2 == 0) return ign_alloc(a1, a3);
    block = (ign_alloc_hdr *)GUEST_MEM(a2) - 1;
    if (block->magic != IGN_HEAP_MAGIC) return 0;
    old_size = block->size;
    grown = (ign_alloc_hdr *)x86_realloc(block, a3 + sizeof(ign_alloc_hdr));
    if (grown == NULL) return 0;
    grown->magic = IGN_HEAP_MAGIC;
    grown->size = a3;
    if ((a1 & IGN_HEAP_ZERO) && a3 > old_size) memset((uint8_t *)(grown + 1) + old_size, 0, a3 - old_size);
    return GUEST_ADDR(grown + 1);
}

extern "C" uint32_t CCALL GlobalAlloc_c(uint32_t a0, uint32_t a1)
{
    /* GMEM_ZEROINIT (0x40) must zero the block; MOVEABLE/other flags are
     * treated as a plain fixed allocation. */
    return ign_alloc((a0 & 0x0040u) ? IGN_HEAP_ZERO : 0, a1);
}

extern "C" uint32_t CCALL GlobalFree_c(uint32_t a0)
{
    ign_release(a0);
    return 0;
}

/* GlobalAlloc hands out fixed blocks, so the handle is the address. */
extern "C" uint32_t CCALL GlobalLock_c(uint32_t a0)
{
    return a0;
}

extern "C" uint32_t CCALL GlobalUnlock_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

extern "C" uint32_t CCALL GlobalHandle_c(uint32_t a0)
{
    return a0;
}

extern "C" uint32_t CCALL GlobalSize_c(uint32_t a0)
{
    ign_alloc_hdr *block;
    if (a0 == 0) return 0;
    block = (ign_alloc_hdr *)GUEST_MEM(a0) - 1;
    if (block->magic != IGN_HEAP_MAGIC) return 0;
    return block->size;
}

extern "C" uint32_t CCALL GlobalMemoryStatus_c(uint32_t a0)
{
    if (a0 != 0)
    {
        uint32_t *out = (uint32_t *)GUEST_MEM(a0);
        memset(out, 0, 32);
        out[0] = 32;          /* dwLength */
        out[1] = 50;          /* dwMemoryLoad */
        out[2] = 0x40000000u; /* dwTotalPhys  (1 GB, saturated) */
        out[3] = 0x20000000u; /* dwAvailPhys */
        out[4] = 0x40000000u; /* dwTotalPageFile */
        out[5] = 0x20000000u; /* dwAvailPageFile */
        out[6] = 0x7fffffffu; /* dwTotalVirtual */
        out[7] = 0x7fffffffu; /* dwAvailVirtual */
    }
    return 0;
}

extern "C" uint32_t CCALL LocalFree_c(uint32_t a0)
{
    ign_release(a0);
    return 0;
}

/* The game's own pool allocator reserves a large contiguous region with
 * VirtualAlloc(MEM_RESERVE) and then commits sub-ranges inside it with
 * VirtualAlloc(addr, size, MEM_COMMIT) -- and crucially checks that the commit
 * returns the exact requested address (loc_4B5358: "cmp eax, edi").  So we map
 * the whole reserve range up front and let commits return their address. */
#define VA_MAX_RESERVE 128
typedef struct { uint32_t base; uint32_t size; void *raw; } va_reserve_t;
static va_reserve_t va_res[VA_MAX_RESERVE];
static int va_res_n = 0;

extern "C" uint32_t CCALL VirtualAlloc_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    void *mem;
    uint32_t r;
    (void)a3;
    if (a2 & 0x00001000u) /* MEM_COMMIT */
    {
        if (a0 != 0)
        {
            /* Commit at a specific address inside a previously reserved (and
             * therefore already mapped) range. */
            if (a1 != 0) memset(GUEST_MEM(a0), 0, a1);
            return a0;
        }
        mem = x86_malloc(a1);
        if (mem != NULL) memset(mem, 0, a1);
        r = GUEST_ADDR(mem);
        return r;
    }

    /* MEM_RESERVE: map the whole range now so later commits just return their
     * address without further mapping. */
    if (a1 == 0) return 0;
    /* Windows hands out 64 KB-aligned reservations; the MSVC small-block heap
     * derives page/group indices from that alignment, so over-allocate and
     * align up (a misaligned base made free() miss its own blocks). */
    mem = x86_malloc(a1 + 0x10000u);
    if (mem == NULL) return 0;
    {
        void *raw = mem;
        uint32_t base;
        base = (GUEST_ADDR(raw) + 0xffffu) & ~0xffffu;
        mem = GUEST_MEM(base);
        memset(mem, 0, a1);
        if (va_res_n < VA_MAX_RESERVE)
        {
            va_res[va_res_n].base = base;
            va_res[va_res_n].size = a1;
            va_res[va_res_n].raw = raw;
            va_res_n++;
        }
        return base;
    }
}

extern "C" uint32_t CCALL VirtualFree_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a1;
    if (a0 == 0) return 1;
    if (a2 & 0x00008000u) /* MEM_RELEASE */
    {
        int i;
        for (i = 0; i < va_res_n; i++)
        {
            if (va_res[i].base == a0)
            {
                x86_free(va_res[i].raw);
                va_res[i].base = 0;
                return 1;
            }
        }
        /* not a tracked reserve base: nothing to release */
        return 1;
    }
    /* MEM_DECOMMIT: our reserve range stays mapped, so this is a no-op */
    return 1;
}

extern "C" uint32_t CCALL IsBadReadPtr_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

extern "C" uint32_t CCALL IsBadWritePtr_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

extern "C" uint32_t CCALL IsBadCodePtr_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* ----------------------------------------------------------------- codepage */

extern "C" uint32_t CCALL GetACP_c(void) { return 1252; }
extern "C" uint32_t CCALL GetOEMCP_c(void) { return 437; }

extern "C" uint32_t CCALL IsValidCodePage_c(uint32_t a0)
{
    (void)a0;
    return 1;
}

extern "C" uint32_t CCALL IsValidLocale_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 1;
}

extern "C" uint32_t CCALL GetUserDefaultLCID_c(void) { return 0x0409; } /* en-US */

extern "C" uint32_t CCALL GetCPInfo_c(uint32_t a0, uint32_t a1)
{
    if (a1 == 0) return 0;
    memset(GUEST_MEM(a1), 0, 20);
    return 1;
}

/* --------------------------------------------------------------- env / std */

extern "C" uint32_t CCALL GetStdHandle_c(uint32_t a0)
{
    (void)a0;
    return (uint32_t)-1; /* INVALID_HANDLE_VALUE; the game is a GUI app */
}

extern "C" uint32_t CCALL SetStdHandle_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 1;
}

extern "C" uint32_t CCALL GetFileType_c(uint32_t a0)
{
    (void)a0;
    return 1; /* FILE_TYPE_DISK: the CRT _open() fails on FILE_TYPE_UNKNOWN */
}

extern "C" uint32_t CCALL SetHandleCount_c(uint32_t a0)
{
    return a0;
}

extern "C" uint32_t CCALL FlushFileBuffers_c(uint32_t a0)
{
    (void)a0;
    return 1;
}

extern "C" uint32_t CCALL SetEndOfFile_c(uint32_t a0)
{
    (void)a0;
    return 1;
}

extern "C" uint32_t CCALL GetEnvironmentStrings_c(void)
{
    static char empty[2];
    return GUEST_ADDR(empty);
}

extern "C" uint32_t CCALL GetEnvironmentStringsW_c(void)
{
    static uint16_t empty[2];
    return GUEST_ADDR(empty);
}

extern "C" uint32_t CCALL FreeEnvironmentStringsA_c(uint32_t a0) { (void)a0; return 1; }
extern "C" uint32_t CCALL FreeEnvironmentStringsW_c(uint32_t a0) { (void)a0; return 1; }

/* ------------------------------------------------------------- clib strings */

extern "C" uint32_t CCALL lstrlenA_c(uint32_t a0)
{
    return (uint32_t)strlen((const char *)GUEST_MEM(a0));
}

extern "C" uint32_t CCALL lstrcpyA_c(uint32_t a0, uint32_t a1)
{
    char *dst = (char *)GUEST_MEM(a0);
    const char *src = (const char *)GUEST_MEM(a1);
    strcpy(dst, src);
    return a0;
}

extern "C" uint32_t CCALL OutputDebugStringA_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* --------------------------------------------------------------- directory */

extern "C" uint32_t CCALL GetCurrentDirectoryA_c(uint32_t a0, uint32_t a1)
{
    char buffer[4096];
    size_t length;

    if (a1 == 0 || getcwd(buffer, sizeof(buffer)) == NULL) return 0;
    length = strlen(buffer);
    if (a0 > length)
    {
        strcpy((char *)GUEST_MEM(a1), buffer);
        return (uint32_t)length;
    }
    return (uint32_t)(length + 1);
}

extern "C" uint32_t CCALL SetCurrentDirectoryA_c(uint32_t a0)
{
    return (chdir((const char *)GUEST_MEM(a0)) == 0) ? 1 : 0;
}

/* -------------------------------------------------------------- file attrs */

extern "C" uint32_t CCALL GetFileAttributesA_c(uint32_t a0)
{
    char real[4096];
    if (a0 == 0 || !CLIB_FindFile((const char *)GUEST_MEM(a0), real)) return 0xffffffffu; /* INVALID_FILE_ATTRIBUTES */
    return 0x00000080u; /* FILE_ATTRIBUTE_NORMAL */
}

/* ------------------------------------------------------------------- time */

extern "C" uint32_t CCALL GetSystemTime_c(uint32_t a0)
{
    time_t now;
    struct tm parts;
    uint16_t *out;

    if (a0 == 0) return 0;
    now = time(NULL);
    parts = *gmtime(&now);
    out = (uint16_t *)GUEST_MEM(a0);
    out[0] = (uint16_t)(parts.tm_year + 1900);
    out[1] = (uint16_t)(parts.tm_mon + 1);
    out[2] = (uint16_t)parts.tm_wday;
    out[3] = (uint16_t)parts.tm_mday;
    out[4] = (uint16_t)parts.tm_hour;
    out[5] = (uint16_t)parts.tm_min;
    out[6] = (uint16_t)parts.tm_sec;
    out[7] = 0;
    return 0;
}

extern "C" uint32_t CCALL GetLocalTime_c(uint32_t a0)
{
    time_t now;
    struct tm parts;
    uint16_t *out;

    if (a0 == 0) return 0;
    now = time(NULL);
    parts = *localtime(&now);
    out = (uint16_t *)GUEST_MEM(a0);
    out[0] = (uint16_t)(parts.tm_year + 1900);
    out[1] = (uint16_t)(parts.tm_mon + 1);
    out[2] = (uint16_t)parts.tm_wday;
    out[3] = (uint16_t)parts.tm_mday;
    out[4] = (uint16_t)parts.tm_hour;
    out[5] = (uint16_t)parts.tm_min;
    out[6] = (uint16_t)parts.tm_sec;
    out[7] = 0;
    return 0;
}

extern "C" uint32_t CCALL GetTimeZoneInformation_c(uint32_t a0)
{
    if (a0 != 0) memset(GUEST_MEM(a0), 0, 172);
    return 0; /* TIME_ZONE_ID_UNKNOWN */
}

/* ------------------------------------------------------- locale conversion */

/* Western single-byte approximation of the ANSI/OEM codepages: enough for the
 * CRT startup (command line, environment) and the game's own strings. */
extern "C" uint32_t CCALL WideCharToMultiByte_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3,
                                     uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7)
{
    const uint16_t *wide = (const uint16_t *)GUEST_MEM(a2);
    char *out = (char *)GUEST_MEM(a4);

    (void)a0; (void)a1; (void)a6; (void)a7;
    if (wide == NULL) return 0;
    if (a3 == (uint32_t)-1)
    {
        a3 = 0;
        while (wide[a3] != 0) a3++;
        a3++; /* include the terminating null */
    }
    if (a5 == 0) return a3;                  /* caller asks for the size */
    if (a4 == 0 || a5 < a3) return 0;
    for (uint32_t i = 0; i < a3; i++)
    {
        uint16_t c = wide[i];
        out[i] = (c < 0x100) ? (char)c : '?';
    }
    return a3;
}

extern "C" uint32_t CCALL MultiByteToWideChar_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3,
                                     uint32_t a4, uint32_t a5)
{
    const uint8_t *mb = (const uint8_t *)GUEST_MEM(a2);
    uint16_t *wide = (uint16_t *)GUEST_MEM(a4);

    (void)a0; (void)a1;
    if (mb == NULL) return 0;
    if (a3 == (uint32_t)-1) a3 = (uint32_t)strlen((const char *)mb) + 1;
    if (a5 == 0) return a3;
    if (a4 == 0 || a5 < a3) return 0;
    for (uint32_t i = 0; i < a3; i++) wide[i] = (uint16_t)mb[i];
    return a3;
}

extern "C" uint32_t CCALL GetStringTypeW_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    const uint16_t *src = (const uint16_t *)GUEST_MEM(a1);
    uint16_t *out = (uint16_t *)GUEST_MEM(a3);

    (void)a0;
    if (src == NULL || out == NULL) return 0;
    if (a2 == (uint32_t)-1)
    {
        a2 = 0;
        while (src[a2] != 0) a2++;
        a2++;
    }
    for (uint32_t i = 0; i < a2 && src[i] != 0; i++)
    {
        uint16_t c = src[i], type = 0;
        if (c < 0x80)
        {
            if (c >= 'A' && c <= 'Z') type |= 0x0001;
            if (c >= 'a' && c <= 'z') type |= 0x0002;
            if (c >= '0' && c <= '9') type |= 0x0004;
            if (c == ' ' || (c >= 9 && c <= 13)) type |= 0x0008;
        }
        out[i] = type;
    }
    return 1;
}

extern "C" uint32_t CCALL GetStringTypeA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    const uint8_t *src = (const uint8_t *)GUEST_MEM(a2);
    uint16_t *out = (uint16_t *)GUEST_MEM(a4);

    (void)a0; (void)a1;
    if (src == NULL || out == NULL) return 0;
    if (a3 == (uint32_t)-1) a3 = (uint32_t)strlen((const char *)src) + 1;
    for (uint32_t i = 0; i < a3 && src[i] != 0; i++)
    {
        uint16_t c = src[i], type = 0;
        if (c >= 'A' && c <= 'Z') type |= 0x0001;
        if (c >= 'a' && c <= 'z') type |= 0x0002;
        if (c >= '0' && c <= '9') type |= 0x0004;
        if (c == ' ' || (c >= 9 && c <= 13)) type |= 0x0008;
        out[i] = type;
    }
    return 1;
}

extern "C" uint32_t CCALL GetLocaleInfoA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1;
    if (a2 != 0 && a3 != 0) *(char *)GUEST_MEM(a2) = 0;
    return 0;
}

extern "C" uint32_t CCALL GetLocaleInfoW_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1;
    if (a2 != 0 && a3 != 0) *(uint16_t *)GUEST_MEM(a2) = 0;
    return 0;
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
uint32_t IGN_DirectDrawEnumerate(uint32_t callback, uint32_t context);  /* WinApi-ddraw.c */

extern "C" uint32_t CCALL DirectDrawEnumerateA_c(uint32_t a0, uint32_t a1)
{
    return IGN_DirectDrawEnumerate(a0, a1);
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

/* Events.  The program is single-threaded, so an event is a flag: nothing else can set it
 * while it waits, and the only caller that blocks is bounded by its timeout. */
extern "C" uint32_t CCALL CreateEventA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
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

extern "C" uint32_t CCALL SetEvent_c(uint32_t a0)
{
    handle h = (handle)GUEST_MEM(a0);

    if (h == NULL || h->handle_type != HT_EVENT) return 0;
    h->eh.signaled = 1;
    return 1;
}

extern "C" uint32_t CCALL ResetEvent_c(uint32_t a0)
{
    handle h = (handle)GUEST_MEM(a0);

    if (h == NULL || h->handle_type != HT_EVENT) return 0;
    h->eh.signaled = 0;
    return 1;
}

extern "C" uint32_t CCALL WaitForSingleObject_c(uint32_t a0, uint32_t a1)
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

extern "C" void * CCALL DirectPlayCreate_c(void *a0, void *a1, void *a2)
{
    (void)a0; (void)a1; (void)a2;
    return (void *)0;
}

extern "C" void * CCALL DirectPlayEnumerateA_c(void *a0, void *a1)
{
    (void)a0; (void)a1;
    return (void *)0;
}

extern "C" void * CCALL mciSendStringA_c(void *a0, void *a1, uint32_t a2, void *a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return (void *)0;
}



