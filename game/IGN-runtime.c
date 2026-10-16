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

/* The DOS/DPMI/DOS4GW and hardware runtime.
 *
 * SKELETON: the write-root selection and the DOS file-handle table are real;
 * the guest services (DPMI, mode 13h, the fake IDT behind `sidt`, the self-
 * modifying-code shadows the `.sci` replacements refer to, key_available/
 * dos_blocking_getch, the AIL PIT timer, IGN_RequestPresent) are TODO and
 * return neutral values so the port compiles and links as a scaffold.
 *
 * The game expects to run beside its data (disc root == installed directory):
 * LEVELS\, CARS\, GENERAL\, BALTAZAR\, FONTS\, ... Writes go to IGN_WRITE_ROOT,
 * else the game directory, so there is normally one copy of each file. */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#if !defined(_WIN32)
#include <sys/mman.h>
#else
#include <windows.h>
#endif

#ifdef PTROFS_64BIT
#if !defined(_WIN32)
#include <link.h>
#endif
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
#include "llasm_cpu.h"

#ifdef PTROFS_64BIT
extern uint64_t pointer_offset;
#endif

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

static char write_root[4096] = ".";
static int write_root_is_data_root = 1;
static game_file *handle_table[GAME_MAX_HANDLES];

#define IGN_CF 0x0001u
#define IGN_ZF 0x0040u
#define IGN_MAX_VECTORS 256
#define IGN_KEY_QUEUE_SIZE 64
#define IGN_RAW_KEY_QUEUE_SIZE 128
#define IGN_PSP_SIZE 0x100u
#define IGN_LOWMEM_BASE 0x10000u
#define IGN_LOWMEM_SIZE 0x80000u
#define IGN_ENV_OFFSET  0x100u
/* The environment block gets its own paragraph (PSP+1) and one more for the
 * empty block, so the first DOS allocation must start after both. */
#define IGN_ARENA_START (IGN_ENV_OFFSET + 0x100u)
#define IGN_VGA_BASE 0x000a0000u
#define IGN_VGA_WINDOW 0x10000u
#define IGN_VIDEO_MEMORY 0x100000u
#define IGN_HANDLE_CON 5
#define IGN_HANDLE_NUL 6

typedef struct {
    uint32_t edi;
    uint32_t esi;
    uint32_t ebp;
    uint32_t ignored_esp;
    uint32_t ebx;
    uint32_t edx;
    uint32_t ecx;
    uint32_t eax;
    uint32_t eflags;
} interrupt_frame;

extern void CCALL Game_ExitMain_Asm(int32_t status);
extern void CCALL c_ign_null_isr(CPU);
extern void CCALL c_RunProcECX(CPU);
extern _cpu *x86_initialize_cpu(void);

static uint32_t interrupt_vectors[IGN_MAX_VECTORS];
typedef struct {
    uint8_t scan;
    uint8_t ascii;
} ign_key_event;
static ign_key_event key_queue[IGN_KEY_QUEUE_SIZE];
static unsigned int key_read;
static unsigned int key_write;
static uint8_t key_raw_queue[IGN_RAW_KEY_QUEUE_SIZE];
static unsigned int key_raw_read;
static unsigned int key_raw_write;
static uint8_t dos_ext_pending;
static int dos_has_ext_pending;
static uint32_t dos_dta;
static char dos_find_dir[4096];
static char dos_find_pattern[256];
static int dos_find_active;
static DIR *dos_find_stream;
static int runtime_argc;
static char **runtime_argv;
static uint8_t *framebuffer;
/* VGA DAC as the game programs it through ports 3C7h/3C8h/3C9h: 6-bit R, G, B
 * per entry, kept apart from the display's 8-bit copy (Set_Palette_Value)
 * because a game can read the colours back. */
static uint8_t dac[256][3];
static uint8_t dac_write_index;
static uint8_t dac_write_component;
static uint8_t dac_read_index;
static uint8_t dac_read_component;
static uint8_t dac_state; /* port 3C7h read: 0 after 3C8h (writing), 3 after 3C7h (reading) */
static int guest_isr_running;

#ifdef PTROFS_64BIT
/* Code addresses live in the window form (host minus the pointer offset), so
 * the valid targets are this module's executable segment, in window form. */
#if defined(_WIN32)
static int guest_code_address_valid(uint32_t target)
{
    static uintptr_t window_start;
    static uintptr_t window_end;
    static int ready;

    if (!ready) {
        MEMORY_BASIC_INFORMATION info;
        uintptr_t self = (uintptr_t)&guest_code_address_valid;

        if (VirtualQuery((const void *)self, &info, sizeof(info)) != 0 &&
            (info.Protect & 0xf0) != 0) {
            window_start = (uintptr_t)info.BaseAddress - pointer_offset;
            window_end = window_start + info.RegionSize;
        }
        ready = 1;
    }
    return (uintptr_t)target >= window_start && (uintptr_t)target < window_end;
}
#else
static int ign_find_text_segment(struct dl_phdr_info *info, size_t size, void *data)
{
    uintptr_t *range = (uintptr_t *)data;
    uintptr_t self = (uintptr_t)&ign_find_text_segment;

    (void)size;
    for (unsigned int index = 0; index < (unsigned int)info->dlpi_phnum; index++) {
        const ElfW(Phdr) *ph = &info->dlpi_phdr[index];
        uintptr_t start = (uintptr_t)info->dlpi_addr + ph->p_vaddr;

        if ((ph->p_flags & PF_X) == 0) continue;
        if (self < start || self >= start + ph->p_memsz) continue;
        range[0] = start;
        range[1] = start + ph->p_memsz;
        return 1;
    }
    return 0;
}

static int guest_code_address_valid(uint32_t target)
{
    static uintptr_t window_start;
    static uintptr_t window_end;
    static int ready;

    if (!ready) {
        uintptr_t range[2] = {0, 0};

        dl_iterate_phdr(ign_find_text_segment, range);
        if (range[1] <= range[0]) return 0;
        window_start = range[0] - pointer_offset;
        window_end = range[1] - pointer_offset;
        ready = 1;
    }
    return (uintptr_t)target >= window_start && (uintptr_t)target < window_end;
}
#endif
#endif

static int call_guest_proc(uint32_t target)
{
    _cpu *cpu;
    _cpu saved_cpu;
    uint32_t old_iflag;
    const uint32_t iret_frame[3] = {
        0,          /* unwind sentinel */
        0,          /* CS */
        0x3202u,    /* EFLAGS with IF set */
    };

    if (!guest_code_address_valid(target)) return 0;
    if (guest_isr_running) return 0;

    cpu = x86_initialize_cpu();

    /* The handler runs on the same register file as the interrupted code, and
     * a real IRQ preserves every register. */
    saved_cpu = *cpu;
    old_iflag = X86_InterruptFlag;

    cpu->_ecx = target;
    cpu->_eflags = 0x3202u;
    cpu->_esp -= 3u * 4u;
    memcpy((void *)GAME_GUEST32_TO_PTR(cpu->_esp), iret_frame, sizeof(iret_frame));

    guest_isr_running = 1;
    c_RunProcECX(cpu);
    guest_isr_running = 0;

    *cpu = saved_cpu;
    X86_InterruptFlag = old_iflag;

    return 1;
}

static int call_guest_interrupt_vector(uint8_t interrupt_number)
{
    return call_guest_proc(interrupt_vectors[interrupt_number]);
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
        if (getenv("IGN_TRACE_INT")) fprintf(stderr, "crt init %08x pri %u\n", target, table[best * 6 + 1]);
        call_guest_proc(target);
    }
}

static void *guest_ptr(uint32_t value)
{
    if (value < IGN_PSP_SIZE) {
        if (Game_DosMemLastBlock != 0 && value != 0x2cu && value != 0x5cu) {
            return (void *)GAME_GUEST32_TO_PTR(Game_DosMemLastBlock + value);
        }
        return (void *)(uintptr_t)(Game_DosMemBase() + value);
    }

    return (void *)GAME_GUEST32_TO_PTR(value);
}

static uint16_t dos_error_from_errno(int value)
{
    switch (value) {
        case ENOENT: return 2;
        case ENOTDIR: return 3;
        case EMFILE: return 4;
        case EACCES:
        case EPERM:
        case EROFS: return 5;
        case ENOMEM: return 8;
        default: return 1;
    }
}

static int dos_name_eq(const char *path, const char *name)
{
    size_t index;

    if (path == NULL || name == NULL) return 0;

    for (index = 0; name[index] != '\0'; index++) {
        if (path[index] == '\0') return 0;
        if (tolower((unsigned char)path[index]) != (unsigned char)name[index]) return 0;
    }

    return path[index] == '\0' || (path[index] == ':' && path[index + 1] == '\0');
}

static int equal_nocase(const char *left, const char *right);

static int wildcard_match(const char *pattern, const char *name)
{
    if (*pattern == '\0') return *name == '\0';
    if (*pattern == '*') return wildcard_match(pattern + 1, name) || (*name != '\0' && wildcard_match(pattern, name + 1));
    if (*name == '\0') return 0;
    return (*pattern == '?' || *pattern == *name) && wildcard_match(pattern + 1, name + 1);
}

static int match_name_nocase(const char *name, const char *pattern)
{
    size_t ni, pi;
    char name_l[256];
    char pattern_l[256];

    if (name == NULL || pattern == NULL) return 0;

    /* DOS treats *.* as "everything" (except . and ..), not "must contain a dot". */
    if (equal_nocase(pattern, "*.*")) return name[0] != '\0' && strcmp(name, ".") != 0 && strcmp(name, "..") != 0;

    for (ni = 0; name[ni] != '\0' && ni + 1 < sizeof(name_l); ni++)
        name_l[ni] = (char)tolower((unsigned char)name[ni]);
    name_l[ni] = '\0';

    for (pi = 0; pattern[pi] != '\0' && pi + 1 < sizeof(pattern_l); pi++)
        pattern_l[pi] = (char)tolower((unsigned char)pattern[pi]);
    pattern_l[pi] = '\0';

    return wildcard_match(pattern_l, name_l);
}

static int equal_nocase(const char *left, const char *right)
{
    size_t index;

    if (left == NULL || right == NULL) return 0;
    for (index = 0; left[index] != '\0' && right[index] != '\0'; index++) {
        if (tolower((unsigned char)left[index]) != tolower((unsigned char)right[index])) return 0;
    }
    return left[index] == '\0' && right[index] == '\0';
}

static int resolve_dir_nocase(const char *input_dir, char *resolved_dir, size_t resolved_size)
{
    char work[4096];
    char current[4096];
    char *segment;
    char *saveptr;

    if (input_dir == NULL || resolved_dir == NULL || resolved_size == 0) return -1;

    snprintf(work, sizeof(work), "%s", input_dir);
    if (work[0] == '\0') {
        snprintf(resolved_dir, resolved_size, ".");
        return 0;
    }

    if (work[0] == '/') snprintf(current, sizeof(current), "/");
    else snprintf(current, sizeof(current), ".");

    segment = strtok_r(work, "/", &saveptr);
    while (segment != NULL) {
        DIR *dir = opendir(current);
        struct dirent *entry;
        int found = 0;

        if (dir == NULL) return -1;

        while ((entry = readdir(dir)) != NULL) {
            if (equal_nocase(entry->d_name, segment)) {
                char next[4096];

                if (!strcmp(current, "/"))
                    snprintf(next, sizeof(next), "/%s", entry->d_name);
                else {
                    int n = snprintf(next, sizeof(next), "%s/%s", current, entry->d_name);
                    if (n < 0 || (size_t)n >= sizeof(next)) {
                        closedir(dir);
                        return -1;
                    }
                }
                snprintf(current, sizeof(current), "%s", next);
                found = 1;
                break;
            }
        }

        closedir(dir);
        if (!found) return -1;

        segment = strtok_r(NULL, "/", &saveptr);
    }

    snprintf(resolved_dir, resolved_size, "%s", current);
    return 0;
}

static void dos_write_dta_result(const char *name, uint8_t attr, uint32_t size)
{
    uint8_t *dta = (uint8_t *)guest_ptr(dos_dta);

    if (dta == NULL) return;
    memset(dta, 0, 43);
    dta[21] = attr;
    dta[26] = (uint8_t)(size & 0xffu);
    dta[27] = (uint8_t)((size >> 8) & 0xffu);
    dta[28] = (uint8_t)((size >> 16) & 0xffu);
    dta[29] = (uint8_t)((size >> 24) & 0xffu);
    snprintf((char *)(dta + 30), 13, "%s", name != NULL ? name : "");
}

static int dos_findfirst(const char *dos_pattern, uint16_t attr)
{
    const char *pattern = dos_pattern;
    char host_pattern[4096];
    char *slash;
    DIR *dir;
    struct dirent *entry;
    char resolved_dir[4096];

    (void)attr;

    if (pattern != NULL && isalpha((unsigned char)pattern[0]) && pattern[1] == ':') pattern += 2;

    if (Game_ResolveDataPath(pattern, host_pattern, sizeof(host_pattern)) != 0) return -1;

    slash = strrchr(host_pattern, '/');
    if (slash == NULL) {
        snprintf(dos_find_dir, sizeof(dos_find_dir), ".");
        int n = snprintf(dos_find_pattern, sizeof(dos_find_pattern), "%s", host_pattern);
        if (n < 0 || (size_t)n >= sizeof(dos_find_pattern)) return -1;
    } else {
        *slash = '\0';
        snprintf(dos_find_dir, sizeof(dos_find_dir), "%s", host_pattern[0] != '\0' ? host_pattern : ".");
        snprintf(dos_find_pattern, sizeof(dos_find_pattern), "%s", slash + 1);
    }

    if (resolve_dir_nocase(dos_find_dir, resolved_dir, sizeof(resolved_dir)) == 0)
        snprintf(dos_find_dir, sizeof(dos_find_dir), "%s", resolved_dir);

    if (dos_find_stream != NULL) {
        closedir(dos_find_stream);
        dos_find_stream = NULL;
    }

    dir = opendir(dos_find_dir);
    if (dir == NULL) {
        return -1;
    }

    while ((entry = readdir(dir)) != NULL) {
        struct stat st;
        char full[4096];

        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        if (!match_name_nocase(entry->d_name, dos_find_pattern)) continue;

        int n = snprintf(full, sizeof(full), "%s/%s", dos_find_dir, entry->d_name);
        if (n < 0 || (size_t)n >= sizeof(full)) {
            closedir(dir);
            dos_find_active = 0;
            return -1;
        }
        if (stat(full, &st) != 0) continue;
        dos_write_dta_result(entry->d_name, S_ISDIR(st.st_mode) ? 0x10u : 0x00u, (uint32_t)st.st_size);
        dos_find_active = 1;
        dos_find_stream = dir;
        return 0;
    }

    closedir(dir);
    dos_find_active = 0;
    return -1;
}

static int dos_findnext(void)
{
    struct dirent *entry;

    if (!dos_find_active || dos_find_stream == NULL) return -1;

    while ((entry = readdir(dos_find_stream)) != NULL) {
        struct stat st;
        char full[4096];

        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        if (!match_name_nocase(entry->d_name, dos_find_pattern)) continue;

        int n = snprintf(full, sizeof(full), "%s/%s", dos_find_dir, entry->d_name);
        if (n < 0 || (size_t)n >= sizeof(full)) {
            closedir(dos_find_stream);
            dos_find_stream = NULL;
            dos_find_active = 0;
            return -1;
        }
        if (stat(full, &st) != 0) continue;
        dos_write_dta_result(entry->d_name, S_ISDIR(st.st_mode) ? 0x10u : 0x00u, (uint32_t)st.st_size);
        return 0;
    }

    closedir(dos_find_stream);
    dos_find_stream = NULL;
    dos_find_active = 0;
    return -1;
}

static uint8_t frame_ah(const interrupt_frame *frame) { return (uint8_t)(frame->eax >> 8); }
static uint8_t frame_al(const interrupt_frame *frame) { return (uint8_t)frame->eax; }
static uint16_t frame_bx(const interrupt_frame *frame) { return (uint16_t)frame->ebx; }
static void set_ax(interrupt_frame *frame, uint16_t value)
{
    frame->eax = value;
}
static void set_al(interrupt_frame *frame, uint8_t value)
{
    frame->eax = (frame->eax & 0xffffff00u) | value;
}
static void set_bx(interrupt_frame *frame, uint16_t value)
{
    frame->ebx = value;
}
static void set_cx(interrupt_frame *frame, uint16_t value)
{
    frame->ecx = value;
}
static void set_dx(interrupt_frame *frame, uint16_t value)
{
    frame->edx = value;
}
static void set_carry(interrupt_frame *frame, int set)
{
    if (set) frame->eflags |= IGN_CF;
    else frame->eflags &= ~IGN_CF;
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
static uint8_t *vga_window(uint32_t address, uint32_t size)
{
    if (vga_window_buffer == NULL || address < IGN_VGA_BASE || address + size > IGN_VGA_BASE + IGN_VGA_WINDOW) return NULL;
    return vga_window_buffer + (address - IGN_VGA_BASE);
}

/* DOS conventional memory is Game_DosMemInit's pool: its segments are those of
 * [IGN_LOWMEM_BASE, +IGN_LOWMEM_SIZE).  The game turns a segment of a block
 * DPMI 0100h gave it into a pointer itself in a few places, where
 * instruction_replacements.sci loads Game_DosMemLastBlock instead.  The game
 * reads neither the interrupt vector table nor the BIOS data area, so there
 * is no null page. */
static uint8_t *lowmem_flat(uint32_t flat)
{
    return Game_DosMemPtr(flat, 1);
}

/* A DMA address as the driver programmed it: the block's own address (the
 * game's pointer to it, below 16 MB so the page register holds it) or, as under
 * DOS, its real-mode linear address. */
uint8_t *IGN_LowmemFlat(uint32_t flat)
{
    return Game_DosMemPtr(flat, 1);
}

static int trace_int_enabled(void);
static int trace_kbd_enabled(void);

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

static int enqueue_key(uint8_t scan, uint8_t ascii)
{
    unsigned int next = (key_write + 1u) & (IGN_KEY_QUEUE_SIZE - 1u);
    if (next == key_read) return 0;
    key_queue[key_write].scan = scan;
    key_queue[key_write].ascii = ascii;
    key_write = next;
    return 1;
}

static int dequeue_key(ign_key_event *key)
{
    if (key_read == key_write) return 0;
    *key = key_queue[key_read];
    key_read = (key_read + 1u) & (IGN_KEY_QUEUE_SIZE - 1u);
    return 1;
}

static int peek_key(ign_key_event *key)
{
    if (key_read == key_write) return 0;
    *key = key_queue[key_read];
    return 1;
}

static int enqueue_raw_scancode(uint8_t code)
{
    unsigned int next = (key_raw_write + 1u) & (IGN_RAW_KEY_QUEUE_SIZE - 1u);
    if (next == key_raw_read) return 0;
    key_raw_queue[key_raw_write] = code;
    key_raw_write = next;
    return 1;
}

static int dequeue_raw_scancode(uint8_t *code)
{
    if (key_raw_read == key_raw_write) return 0;
    *code = key_raw_queue[key_raw_read];
    key_raw_read = (key_raw_read + 1u) & (IGN_RAW_KEY_QUEUE_SIZE - 1u);
    return 1;
}

static int keycode_is_extended(SDL_Keycode key)
{
    switch (key) {
        case SDLK_UP: case SDLK_DOWN: case SDLK_LEFT: case SDLK_RIGHT:
        case SDLK_HOME: case SDLK_END: case SDLK_PAGEUP: case SDLK_PAGEDOWN:
        case SDLK_INSERT: case SDLK_DELETE:
        case SDLK_KP_ENTER: case SDLK_KP_DIVIDE: case SDLK_RCTRL: case SDLK_RALT:
            return 1;
        default:
            return 0;
    }
}

static uint8_t keycode_to_scancode(SDL_Keycode key)
{
    switch (key) {
        case SDLK_a: return 0x1e;
        case SDLK_b: return 0x30;
        case SDLK_c: return 0x2e;
        case SDLK_d: return 0x20;
        case SDLK_e: return 0x12;
        case SDLK_f: return 0x21;
        case SDLK_g: return 0x22;
        case SDLK_h: return 0x23;
        case SDLK_i: return 0x17;
        case SDLK_j: return 0x24;
        case SDLK_k: return 0x25;
        case SDLK_l: return 0x26;
        case SDLK_m: return 0x32;
        case SDLK_n: return 0x31;
        case SDLK_o: return 0x18;
        case SDLK_p: return 0x19;
        case SDLK_q: return 0x10;
        case SDLK_r: return 0x13;
        case SDLK_s: return 0x1f;
        case SDLK_t: return 0x14;
        case SDLK_u: return 0x16;
        case SDLK_v: return 0x2f;
        case SDLK_w: return 0x11;
        case SDLK_x: return 0x2d;
        case SDLK_y: return 0x15;
        case SDLK_z: return 0x2c;
        case SDLK_1: return 0x02;
        case SDLK_2: return 0x03;
        case SDLK_3: return 0x04;
        case SDLK_4: return 0x05;
        case SDLK_5: return 0x06;
        case SDLK_6: return 0x07;
        case SDLK_7: return 0x08;
        case SDLK_8: return 0x09;
        case SDLK_9: return 0x0a;
        case SDLK_0: return 0x0b;
        case SDLK_MINUS: return 0x0c;
        case SDLK_EQUALS: return 0x0d;
        case SDLK_BACKSPACE: return 0x0e;
        case SDLK_TAB: return 0x0f;
        case SDLK_LEFTBRACKET: return 0x1a;
        case SDLK_RIGHTBRACKET: return 0x1b;
        case SDLK_RETURN: return 0x1c;
        case SDLK_SEMICOLON: return 0x27;
        case SDLK_QUOTE: return 0x28;
        case SDLK_BACKQUOTE: return 0x29;
        case SDLK_BACKSLASH: return 0x2b;
        case SDLK_COMMA: return 0x33;
        case SDLK_PERIOD: return 0x34;
        case SDLK_SLASH: return 0x35;
        case SDLK_SPACE: return 0x39;
        case SDLK_ESCAPE: return 0x01;
        case SDLK_UP: return 0x48;
        case SDLK_DOWN: return 0x50;
        case SDLK_LEFT: return 0x4b;
        case SDLK_RIGHT: return 0x4d;
        case SDLK_HOME: return 0x47;
        case SDLK_END: return 0x4f;
        case SDLK_PAGEUP: return 0x49;
        case SDLK_PAGEDOWN: return 0x51;
        case SDLK_INSERT: return 0x52;
        case SDLK_DELETE: return 0x53;
        case SDLK_F1: return 0x3b;
        case SDLK_F2: return 0x3c;
        case SDLK_F3: return 0x3d;
        case SDLK_F4: return 0x3e;
        case SDLK_F5: return 0x3f;
        case SDLK_F6: return 0x40;
        case SDLK_F7: return 0x41;
        case SDLK_F8: return 0x42;
        case SDLK_F9: return 0x43;
        case SDLK_F10: return 0x44;
        case SDLK_F11: return 0x57;
        case SDLK_F12: return 0x58;
        case SDLK_KP_0: return 0x52;
        case SDLK_KP_1: return 0x4f;
        case SDLK_KP_2: return 0x50;
        case SDLK_KP_3: return 0x51;
        case SDLK_KP_4: return 0x4b;
        case SDLK_KP_5: return 0x4c;
        case SDLK_KP_6: return 0x4d;
        case SDLK_KP_7: return 0x47;
        case SDLK_KP_8: return 0x48;
        case SDLK_KP_9: return 0x49;
        case SDLK_KP_PERIOD: return 0x53;
        case SDLK_KP_ENTER: return 0x1c;
        default: return 0;
    }
}

static uint8_t shifted_ascii(uint8_t ascii)
{
    switch (ascii) {
        case '1': return '!';
        case '2': return '@';
        case '3': return '#';
        case '4': return '$';
        case '5': return '%';
        case '6': return '^';
        case '7': return '&';
        case '8': return '*';
        case '9': return '(';
        case '0': return ')';
        case '-': return '_';
        case '=': return '+';
        case '[': return '{';
        case ']': return '}';
        case '\\': return '|';
        case ';': return ':';
        case '\'': return '"';
        case ',': return '<';
        case '.': return '>';
        case '/': return '?';
        case '`': return '~';
        default: return ascii;
    }
}

static uint8_t keycode_to_ascii(SDL_Keycode key, SDL_Keymod mod)
{
    if (key >= SDLK_a && key <= SDLK_z) {
        uint8_t ascii = (uint8_t)('a' + (key - SDLK_a));
        const int upper = ((mod & KMOD_SHIFT) != 0) != ((mod & KMOD_CAPS) != 0);
        if (upper) ascii = (uint8_t)(ascii - ('a' - 'A'));
        return ascii;
    }

    if (key >= SDLK_0 && key <= SDLK_9) {
        uint8_t ascii = (uint8_t)('0' + (key - SDLK_0));
        if (mod & KMOD_SHIFT) ascii = shifted_ascii(ascii);
        return ascii;
    }

    switch (key) {
        case SDLK_RETURN: return 0x0d;
        case SDLK_ESCAPE: return 0x1b;
        case SDLK_BACKSPACE: return 0x08;
        case SDLK_TAB: return 0x09;
        case SDLK_SPACE: return ' ';
        case SDLK_MINUS: return (mod & KMOD_SHIFT) ? '_' : '-';
        case SDLK_EQUALS: return (mod & KMOD_SHIFT) ? '+' : '=';
        case SDLK_LEFTBRACKET: return (mod & KMOD_SHIFT) ? '{' : '[';
        case SDLK_RIGHTBRACKET: return (mod & KMOD_SHIFT) ? '}' : ']';
        case SDLK_BACKSLASH: return (mod & KMOD_SHIFT) ? '|' : '\\';
        case SDLK_SEMICOLON: return (mod & KMOD_SHIFT) ? ':' : ';';
        case SDLK_QUOTE: return (mod & KMOD_SHIFT) ? '"' : '\'';
        case SDLK_COMMA: return (mod & KMOD_SHIFT) ? '<' : ',';
        case SDLK_PERIOD: return (mod & KMOD_SHIFT) ? '>' : '.';
        case SDLK_SLASH: return (mod & KMOD_SHIFT) ? '?' : '/';
        case SDLK_BACKQUOTE: return (mod & KMOD_SHIFT) ? '~' : '`';
        case SDLK_KP_0: if (mod & KMOD_NUM) return '0'; break;
        case SDLK_KP_1: if (mod & KMOD_NUM) return '1'; break;
        case SDLK_KP_2: if (mod & KMOD_NUM) return '2'; break;
        case SDLK_KP_3: if (mod & KMOD_NUM) return '3'; break;
        case SDLK_KP_4: if (mod & KMOD_NUM) return '4'; break;
        case SDLK_KP_5: if (mod & KMOD_NUM) return '5'; break;
        case SDLK_KP_6: if (mod & KMOD_NUM) return '6'; break;
        case SDLK_KP_7: if (mod & KMOD_NUM) return '7'; break;
        case SDLK_KP_8: if (mod & KMOD_NUM) return '8'; break;
        case SDLK_KP_9: if (mod & KMOD_NUM) return '9'; break;
        case SDLK_KP_PERIOD: if (mod & KMOD_NUM) return '.'; break;
        case SDLK_KP_ENTER: return 0x0d;
    }

    return 0;
}

static int key_from_sdl_event(const SDL_KeyboardEvent *event, ign_key_event *key)
{
    key->scan = keycode_to_scancode(event->keysym.sym);
    key->ascii = keycode_to_ascii(event->keysym.sym, (SDL_Keymod)event->keysym.mod);
    return key->scan != 0 || key->ascii != 0;
}

static void handle_dos_interrupt(interrupt_frame *frame)
{
    switch (frame_ah(frame)) {
        case 0x3c: {
            const char *path = (const char *)guest_ptr(frame->edx);
            game_file *file = Game_OpenGameFile(path, 'w', 0);
            int handle;

            if (file == NULL) {
                set_ax(frame, dos_error_from_errno(errno));
                set_carry(frame, 1);
                return;
            }

            handle = Game_AttachHandle(file);
            if (handle < 0) {
                game_fclose(file);
                set_ax(frame, 4);
                set_carry(frame, 1);
                return;
            }

            set_ax(frame, (uint16_t)handle);
            set_carry(frame, 0);
            return;
        }
        case 0x3d: {
            const char *path = (const char *)guest_ptr(frame->edx);
            uint8_t mode = frame_al(frame) & 0x03u;
            char kind;
            int update;
            game_file *file;
            int handle;

            if (dos_name_eq(path, "con")) {
                /* DOS character device: return a dedicated pseudo-handle. */
                set_ax(frame, IGN_HANDLE_CON);
                set_carry(frame, 0);
                return;
            }
            if (dos_name_eq(path, "nul")) {
                set_ax(frame, IGN_HANDLE_NUL);
                set_carry(frame, 0);
                return;
            }

            if (mode == 0) {
                kind = 'r';
                update = 0;
            } else {
                kind = 'r';
                update = 1;
            }

            file = Game_OpenGameFile(path, kind, update);
            if (file == NULL) {
                set_ax(frame, dos_error_from_errno(errno));
                set_carry(frame, 1);
                return;
            }

            handle = Game_AttachHandle(file);
            if (handle < 0) {
                game_fclose(file);
                set_ax(frame, 4);
                set_carry(frame, 1);
                return;
            }

            set_ax(frame, (uint16_t)handle);
            set_carry(frame, 0);
            return;
        }
        case 0x3e: {
            int handle = frame_bx(frame);
            game_file *file;

            if (handle <= 2 || handle == IGN_HANDLE_CON || handle == IGN_HANDLE_NUL) {
                set_carry(frame, 0);
                return;
            }

            file = Game_HandleFile(handle);
            if (file == NULL) {
                set_ax(frame, 6);
                set_carry(frame, 1);
                return;
            }

            if (game_fclose(file) != 0) {
                set_ax(frame, dos_error_from_errno(errno));
                set_carry(frame, 1);
                return;
            }

            Game_ReleaseHandle(handle);
            set_carry(frame, 0);
            return;
        }
        case 0x3f: {
            int handle = frame_bx(frame);
            uint16_t count = (uint16_t)frame->ecx;
            void *buffer = guest_ptr(frame->edx);
            game_file *file;
            size_t done;

            if (handle <= 2 || handle == IGN_HANDLE_CON || handle == IGN_HANDLE_NUL) {
                set_ax(frame, 0);
                set_carry(frame, 0);
                return;
            }

            file = Game_HandleFile(handle);
            if (file == NULL) {
                set_ax(frame, 6);
                set_carry(frame, 1);
                return;
            }

            done = game_fread(buffer, count, file);
            if (done < count && game_ferror(file)) {
                game_clearerr(file);
                set_ax(frame, 5);
                set_carry(frame, 1);
                return;
            }

            set_ax(frame, (uint16_t)done);
            set_carry(frame, 0);
            return;
        }
        case 0x40: {
            int handle = frame_bx(frame);
            uint16_t count = (uint16_t)frame->ecx;
            const uint8_t *buffer = (const uint8_t *)guest_ptr(frame->edx);
            game_file *file;
            size_t done;

            if (handle == 1 || handle == 2 || handle == IGN_HANDLE_CON || handle == IGN_HANDLE_NUL) {
                /* Startup diagnostics write to DOS stdout/stderr here.  Keep
                 * this path side-effect free in interrupt context and report
                 * success so guest control flow matches DOS semantics. */
                set_ax(frame, count);
                set_carry(frame, 0);
                return;
            }

            file = Game_HandleFile(handle);
            if (file == NULL) {
                set_ax(frame, 6);
                set_carry(frame, 1);
                return;
            }

            done = game_fwrite(buffer, count, file);
            if (done != count) {
                set_ax(frame, 5);
                set_carry(frame, 1);
                return;
            }

            set_ax(frame, (uint16_t)done);
            set_carry(frame, 0);
            return;
        }
        case 0x42: {
            int handle = frame_bx(frame);
            uint8_t whence_code = frame_al(frame);
            int whence;
            int32_t offset = (int32_t)(((uint32_t)(frame->ecx & 0xffffu) << 16) | (frame->edx & 0xffffu));
            long position;
            game_file *file;

            if (whence_code == 0) whence = SEEK_SET;
            else if (whence_code == 1) whence = SEEK_CUR;
            else if (whence_code == 2) whence = SEEK_END;
            else {
                set_ax(frame, 1);
                set_carry(frame, 1);
                return;
            }

            file = Game_HandleFile(handle);
            if (file == NULL) {
                set_ax(frame, 6);
                set_carry(frame, 1);
                return;
            }

            if (game_fseek(file, offset, whence) != 0) {
                set_ax(frame, 1);
                set_carry(frame, 1);
                return;
            }

            position = game_ftell(file);
            if (position < 0) {
                set_ax(frame, 1);
                set_carry(frame, 1);
                return;
            }

            set_ax(frame, (uint16_t)(position & 0xffff));
            set_dx(frame, (uint16_t)((position >> 16) & 0xffff));
            set_carry(frame, 0);
            return;
        }
        case 0x08: {
            uint8_t ch = dos_blocking_getch();
            frame->eax = (frame->eax & 0xffffff00u) | ch;
            set_carry(frame, 0);
            return;
        }
        case 0x0b:
            frame->eax = (frame->eax & 0xffffff00u) | (key_available() ? 0xffu : 0u);
            set_carry(frame, 0);
            return;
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
            uint8_t function = frame_al(frame);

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
                    set_carry(frame, 0);
                    return;
                case 0x08:
                case 0x0f:
                    /* AH = video subsystem, AL = mode, BH = page, BL = columns,
                     * CH = rows, CL = cursor height, DH:DL = cursor row/col. */
                    set_ax(frame, mode);
                    set_bx(frame, (uint16_t)(((uint16_t)page << 8) | 80u));
                    set_cx(frame, (uint16_t)((25u << 8) | 8u));
                    set_dx(frame, 0);
                    set_carry(frame, 0);
                    return;
                case 0x10:
                    page = (uint8_t)(frame_bx(frame) >> 8);
                    set_carry(frame, 0);
                    return;
                case 0x11:
                    frame->eax = (frame->eax & 0xffff0000u) | mode;
                    set_carry(frame, 0);
                    return;
                case 0x12:
                    set_ax(frame, 0);
                    set_carry(frame, 0);
                    return;
                case 0x13:
                    set_ax(frame, 0);
                    set_carry(frame, 0);
                    return;
                default:
                    set_carry(frame, 0);
                    return;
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
            uint16_t block = frame_bx(frame);
            uint32_t available = Game_DosMemFreeParagraphs();

            set_ax(frame, block);
            set_bx(frame, (uint16_t)available);
            set_carry(frame, 0);
            return;
        }
        case 0x25: {
            uint8_t vector = frame_al(frame);
            interrupt_vectors[vector] = frame->edx;
            set_carry(frame, 0);
            return;
        }
        case 0x2c: {
            time_t now = time(NULL);
            struct tm *parts = localtime(&now);
            if (parts == NULL) {
            } else {
                set_cx(frame, (uint16_t)((parts->tm_hour << 8) | parts->tm_min));
                set_dx(frame, (uint16_t)(parts->tm_sec << 8));
            }
            set_carry(frame, 0);
            return;
        }
        case 0x1a:
            /* Set DTA address for AH=4Eh/4Fh file searches. */
            dos_dta = frame->edx;
            set_carry(frame, 0);
            return;
        case 0x4e: {
            const char *pattern = (const char *)guest_ptr(frame->edx);
            uint16_t attr = (uint16_t)frame->ecx;

            if (trace_int_enabled())
                fprintf(stderr, "  dos findfirst pattern='%s' attr=%04x dta=%08x\n",
                        pattern != NULL ? pattern : "(null)", (unsigned)attr, (unsigned)dos_dta);

            if (pattern == NULL || dos_findfirst(pattern, attr) != 0) {
                set_ax(frame, 2);
                set_carry(frame, 1);
                return;
            }

            set_ax(frame, 0);
            set_carry(frame, 0);
            return;
        }
        case 0x4f:
            if (dos_findnext() != 0) {
                set_ax(frame, 18);
                set_carry(frame, 1);
            } else {
                set_ax(frame, 0);
                set_carry(frame, 0);
            }
            return;
        case 0x30:
            /* Report DOS4GW signature and a supported extender major version. */
            frame->eax = 0x44580700u;
            frame->ebx = (frame->ebx & 0xffffff00u) | (uint32_t)'2';
            set_carry(frame, 0);
            return;
        case 0x35: {
            uint8_t vector = frame_al(frame);
            uint32_t target = interrupt_vectors[vector];
            set_bx(frame, (uint16_t)target);
            frame->edx = target;
            set_carry(frame, 0);
            return;
        }
        case 0x51:
        case 0x62:
            /* Get PSP segment. */
            set_bx(frame, (uint16_t)(IGN_LOWMEM_BASE >> 4));
            set_carry(frame, 0);
            return;
        case 0x48: {
            uint16_t segment;
            if (frame_al(frame) == 0x00u) {
                /* Get memory map: DX:BX is a buffer, and the map is a list of
                 * paragraph-count/type words ended by a zero word.  The
                 * extender reads this to size its arena, so the whole emulated
                 * conventional window is reported as available to it. */
                uint8_t *map = lowmem_flat((((uint32_t)frame->edx) << 4) | frame_bx(frame));
                if (map == NULL) {
                    set_ax(frame, 9);
                    set_carry(frame, 1);
                    return;
                }
                map[0] = (uint8_t)((IGN_LOWMEM_SIZE / 16u) >> 8);
                map[1] = (uint8_t)((IGN_LOWMEM_SIZE / 16u) >> 16);
                map[2] = 3; /* available to the program */
                map[3] = 0;
                map[4] = 0;
                map[5] = 0;
                set_ax(frame, 0);
                set_bx(frame, (uint16_t)frame->edx);
                set_cx(frame, frame_bx(frame));
                set_carry(frame, 0);
                return;
            }
            if (Game_DosMemAlloc(frame_bx(frame), &segment)) {
                set_ax(frame, segment);
                set_carry(frame, 0);
            } else {
                set_bx(frame, (uint16_t)Game_DosMemFreeParagraphs());
                set_ax(frame, 8);
                set_carry(frame, 1);
            }
            return;
        }
        case 0x49:
            /* No-op free for the linear bump allocator in this minimal baseline. */
            set_carry(frame, 0);
            return;
        case 0x4c:
            /* DOS terminate process. Returning here leaves the translated
             * control flow running past an intended process exit and can jump
             * through an invalid state address. Unwind through the same
             * setjmp/longjmp path SR uses for SR_exit/Game_ExitMain_Asm. */
            Game_ExitMain_Asm((int32_t)frame_al(frame));
            return;
        case 0xff:
            /* DOS/4GW private service, AX=FF00h, DX=78h: the extender asks
             * whether the private interface is present.  AL decides, and AL=0
             * sends it into its legacy fallback (loc_560F0 -> loc_56132), which
             * leaves the arena top loc_D8000 unset and never asks the extender
             * to map anything.  Answer success so the modern path runs. */
            set_al(frame, 1);
            set_carry(frame, 0);
            return;
        default:
            set_ax(frame, 1);
            set_carry(frame, 1);
            return;
    }
}

/* MSCDEX device driver request (INT 2Fh AX=1510h): ES:BX is the request
 * header (command at +2, status at +3).  IOCTL input (3) answers from the
 * cue sheet's table of contents, PLAY/STOP/RESUME AUDIO (84h/85h/88h) go to
 * Game_music.c; Red Book MSF is the frame count plus the 150-frame lead-in. */
static uint32_t cd_msf(int32_t frames)
{
    frames += 150;
    return (uint32_t)(frames % 75) | ((uint32_t)((frames / 75) % 60) << 8) | ((uint32_t)(frames / 4500) << 16);
}

static int32_t cd_msf_to_frames(uint32_t msf)
{
    return (int32_t)(((msf >> 16) & 0xffu) * 4500u + ((msf >> 8) & 0xffu) * 75u + (msf & 0xffu)) - 150;
}

static void mscdex_request(uint32_t *regs)
{
    const uint32_t es = ((uint16_t *)regs)[0x22 / 2];
    uint8_t *request = lowmem_flat((es << 4) + (regs[4] & 0xffffu));
    if (request == NULL) return;
    const uint8_t command = request[2];
    uint8_t *control = lowmem_flat(((uint32_t)*(uint16_t *)(request + 0x10) << 4) + *(uint16_t *)(request + 0x0e));
    int first, last;
    int32_t leadout;

    *(uint16_t *)(request + 3) = 0x0100;
    {
        int playing_track, playing_paused;
        int32_t playing_frame;
        uint32_t playing_left;

        /* the busy bit tells the game audio is still playing */
        if (Game_MusicStatus(&playing_track, &playing_frame, &playing_left, &playing_paused) && !playing_paused)
            *(uint16_t *)(request + 3) = 0x0300;
    }
    if (trace_int_enabled()) fprintf(stderr, "  mscdex request cmd=%02x sub=%02x\n", command, control != NULL ? control[0] : 0xff);
    if (command == 0x84) {
        int32_t start = (int32_t)*(uint32_t *)(request + 0x0e);
        const uint32_t sectors = *(uint32_t *)(request + 0x12);
        if (request[0x0d] == 1) start = cd_msf_to_frames((uint32_t)start);
        int track = 0;
        if (Game_CdTocRange(&first, &last, &leadout) == 0) {
            for (int candidate = first; candidate <= last; candidate++) {
                int32_t at;
                int audio;
                if (Game_CdTrackInfo(candidate, &at, &audio) == 0 && audio && at <= start) track = candidate;
            }
        }
        if (trace_int_enabled()) fprintf(stderr, "  play mode=%u start=%d sectors=%u -> track %d\n", request[0x0d], start, sectors, track);
        if (track == 0) {
            *(uint16_t *)(request + 3) = 0x810c;   /* general failure: not an audio position */
            return;
        }
        int32_t at;
        int audio;
        Game_CdTrackInfo(track, &at, &audio);
        Game_MusicPlay(track, (uint32_t)(start - at), sectors);
    } else if (command == 0x85) {
        Game_MusicStop();
    } else if (command == 0x88) {
        Game_MusicResume();
    } else if (command == 0x03 && control != NULL) {
        const int have_toc = Game_CdTocRange(&first, &last, &leadout) == 0;
        switch (control[0]) {
            case 0x06: *(uint32_t *)(control + 1) = 0x00000200u; break;     /* device status: Red Book audio */
            case 0x08: *(uint32_t *)(control + 1) = (uint32_t)leadout; break; /* volume size, sectors */
            case 0x09: control[1] = 1; break;                               /* media not changed */
            case 0x0a:
                if (!have_toc) { *(uint16_t *)(request + 3) = 0x8102; break; }
                control[1] = (uint8_t)first;
                control[2] = (uint8_t)last;
                *(uint32_t *)(control + 3) = cd_msf(leadout);
                break;
            case 0x0b: {
                int32_t at;
                int audio;
                if (Game_CdTrackInfo(control[1], &at, &audio) != 0) { *(uint16_t *)(request + 3) = 0x810f; break; }
                *(uint32_t *)(control + 2) = cd_msf(at);
                control[6] = audio ? 0x00 : 0x40;
                break;
            }
            case 0x0c: {
                /* audio Q-channel: control/ADR, track, index, position in the
                 * track and on the disc (minutes, seconds, frames) */
                int playing_track, playing_paused;
                int32_t playing_frame, at;
                uint32_t playing_left, msf;
                int audio;

                if (!Game_MusicStatus(&playing_track, &playing_frame, &playing_left, &playing_paused)) {
                    control[1] = 0x10; control[2] = 0; control[3] = 0;
                    memset(control + 4, 0, 8);
                    break;
                }
                Game_CdTrackInfo(playing_track, &at, &audio);
                control[1] = 0x10;
                control[2] = (uint8_t)playing_track;
                control[3] = 1;
                msf = cd_msf(playing_frame - at - 150);
                control[4] = (uint8_t)(msf >> 16); control[5] = (uint8_t)(msf >> 8); control[6] = (uint8_t)msf; control[7] = 0;
                msf = cd_msf(playing_frame);
                control[8] = (uint8_t)(msf >> 16); control[9] = (uint8_t)(msf >> 8); control[10] = (uint8_t)msf; control[11] = 0;
                break;
            }
            case 0x0f: {
                /* audio status: bit 0 = paused; start and end of the last play */
                int playing_track, playing_paused;
                int32_t playing_frame;
                uint32_t playing_left;
                const int active = Game_MusicStatus(&playing_track, &playing_frame, &playing_left, &playing_paused);

                *(uint16_t *)(control + 1) = (active && playing_paused) ? 1u : 0u;
                *(uint32_t *)(control + 3) = active ? cd_msf(playing_frame) : 0;
                *(uint32_t *)(control + 7) = active ? cd_msf(playing_frame + (int32_t)playing_left) : 0;
                break;
            }
            default: break;
        }
    }
}

static void handle_dpmi_interrupt(interrupt_frame *frame)
{
    switch ((uint16_t)frame->eax) {
        case 0x0005: {
            /* Get memory map: SI = selector, ES:DI = buffer.  Entries are
             * size/type/handle dwords; the extender only needs to know that
             * the conventional window exists and is its arena. */
            uint8_t *map = (uint8_t *)guest_ptr(frame->edi);
            if (map == NULL) {
                set_ax(frame, 0x8001u);
                set_carry(frame, 1);
                return;
            }
            map[0] = (uint8_t)IGN_LOWMEM_SIZE;
            map[1] = (uint8_t)(IGN_LOWMEM_SIZE >> 8);
            map[2] = (uint8_t)(IGN_LOWMEM_SIZE >> 16);
            map[3] = (uint8_t)(IGN_LOWMEM_SIZE >> 24);
            map[4] = 1; /* used: the flat model has no separate host space */
            memset(map + 5, 0, 15);
            set_bx(frame, (uint16_t)Game_DosMemFreeParagraphs());
            set_cx(frame, frame->edi);
            set_carry(frame, 0);
            return;
        }
        case 0x0006:
            /* Get segment base address: BX=selector, CX:DX=base. */
            set_cx(frame, 0);
            set_dx(frame, 0);
            set_carry(frame, 0);
            return;
        case 0x0007:
            /* Set segment base address (flat model: accept and ignore). */
            set_carry(frame, 0);
            return;
        case 0x0008:
            /* Set segment limit (flat model: accept and ignore). */
            set_carry(frame, 0);
            return;
        case 0x0300: {
            /* Simulate a real-mode interrupt: BL = vector, ES:EDI = the 50-byte
             * register structure (edi, esi, ebp, -, ebx, edx, ecx, eax, flags).
             * Only the MSCDEX installation checks (INT 2Fh AH=15h) are
             * answered; they tell the game a CD-ROM drive is there. */
            uint32_t *regs = (uint32_t *)guest_ptr(frame->edi);
            if ((frame->ebx & 0xffu) == 0x2fu && ((regs[7] >> 8) & 0xffu) == 0x15u) {
                const uint32_t function = regs[7] & 0xffffu;
                if (trace_int_enabled())
                    fprintf(stderr, "  mscdex %04x ebx=%08x ecx=%08x edx=%08x es=%04x\n", function, regs[4], regs[6], regs[5], (unsigned)(((uint16_t *)regs)[0x22 / 2]));
                regs[8] &= ~1u;
                switch (function) {
                    case 0x1510: mscdex_request(regs); break;
                    case 0x1500: regs[4] = 1; regs[6] = 3; break;           /* one drive, D: */
                    case 0x150b: regs[7] = 0xadadu; regs[4] = 0xadadu; break; /* drive is a CD-ROM */
                    case 0x150c: regs[4] = 0x020au; break;                    /* MSCDEX 2.10 */
                    default: regs[8] |= 1u; break;
                }
                set_carry(frame, 0);
                return;
            }
            if ((frame->ebx & 0xffu) == 0x10u && regs[7] == 0x4f00u) {
                /* VBE controller information: a 2.0 block with only the
                 * standard VGA mode 13h in the mode list. */
                const uint32_t es = ((uint16_t *)regs)[0x22 / 2];
                uint8_t *block = lowmem_flat((es << 4) + (regs[0] & 0xffffu));
                if (block != NULL) {
                    const uint32_t list = (es << 4) + (regs[0] & 0xffffu) + 0x40u;
                    memset(block, 0, 0x100);
                    memcpy(block, "VESA", 4);
                    block[4] = 0x00; block[5] = 0x02;
                    *(uint32_t *)(block + 0x0e) = ((list >> 4) << 16) | (list & 0xfu);
                    block[0x12] = 0x10;                       /* 1 MB, in 64 KB units */
                    ((uint16_t *)(block + 0x40))[0] = 0x13;
                    ((uint16_t *)(block + 0x40))[1] = 0xffff;
                    regs[7] = 0x004fu;
                    set_carry(frame, 0);
                    return;
                }
            }
            if ((frame->ebx & 0xffu) == 0x10u && regs[7] == 0x4f01u) {
                /* VBE mode information, banked 8-bit packed-pixel modes only. */
                const uint32_t es = ((uint16_t *)regs)[0x22 / 2];
                uint8_t *block = lowmem_flat((es << 4) + (regs[0] & 0xffffu));
                uint16_t width, height;
                if (block != NULL && vbe_find_mode((uint16_t)(regs[6] & 0x1ffu), &width, &height) != NULL) {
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
                    regs[7] = 0x004fu;
                } else {
                    regs[7] = 0x014fu;
                }
                set_carry(frame, 0);
                return;
            }
            if (trace_int_enabled())
                fprintf(stderr, "  rm int %02x eax=%08x ebx=%08x ecx=%08x edx=%08x es=%04x\n", (unsigned)(frame->ebx & 0xffu), regs[7], regs[4], regs[6], regs[5], (unsigned)(((uint16_t *)regs)[0x22 / 2]));
            set_ax(frame, 0x8001);
            set_carry(frame, 1);
            return;
        }
        case 0x0100: {
            uint16_t segment;
            if (Game_DosMemAlloc(frame_bx(frame), &segment)) {
                set_ax(frame, segment);
                set_dx(frame, segment);
                set_carry(frame, 0);
            } else {
                set_ax(frame, 8);
                set_carry(frame, 1);
            }
            return;
        }
        case 0x0101:
            set_carry(frame, 0);
            return;
        case 0x0000:
            /* DPMI version 0.53, the 32-bit host. */
            set_ax(frame, 0x0053);
            set_carry(frame, 0);
            return;
        case 0x0001:
            set_ax(frame, 0);
            set_carry(frame, 0);
            return;
        case 0x0002:
            /* Allocate LSI descriptors: none exist in the flat model. */
            set_ax(frame, 0x0008);
            set_carry(frame, 0);
            return;
        case 0x0003:
            /* Free LSI descriptors: nothing to do. */
            frame->ecx = 0;
            frame->edx = 0;
            set_carry(frame, 0);
            return;
        case 0x0009:
            /* Set interrupt vector: CX:DX = handler. */
            if (frame->ecx < IGN_MAX_VECTORS) interrupt_vectors[frame->ecx] = frame->edx;
            set_carry(frame, 0);
            return;
        case 0x0200:
            /* Get interrupt vector: BX = number -> EDX:CX = handler. */
            frame->ecx = 0;
            frame->edx = (frame->ebx & 0xffu) < IGN_MAX_VECTORS
                             ? interrupt_vectors[frame->ebx & 0xffu]
                             : 0;
            set_carry(frame, 0);
            return;
        case 0x0201:
            set_ax(frame, 0);
            set_carry(frame, 0);
            return;
        case 0x0204:
            /* Get protected mode interrupt vector: the caller reinstalls its own
             * handler through INT 21h AH=25h, so no old vector is needed. */
            set_carry(frame, 0);
            return;
        case 0x0400:
            /* Get protected mode (virtual) memory: no separate linear space. */
            frame->ecx = 0;
            frame->edx = 0;
            set_carry(frame, 0);
            return;
        case 0x0500: {
            /* Free memory information, 48 bytes at ES:EDI.  The largest free
             * block in bytes, then page counts; -1 where there is nothing to
             * tell (no paging, no separate linear space), the rest reserved,
             * all ones. */
            uint8_t *structure = (uint8_t *)guest_ptr(frame->edi);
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
            set_carry(frame, 0);
            return;
        }
        case 0x0501:
        case 0x0600:
        case 0x0601:
        case 0x0800:
        case 0x0801:
            /* Memory/page services the extender's own page manager drives.  It
             * keeps its free list in guest memory, so success with untouched
             * registers is what it needs. */
            set_carry(frame, 0);
            return;
        default:
            set_ax(frame, 0x8001u);
            set_carry(frame, 1);
            return;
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
extern uint8_t stack_start;
static uint8_t *ign_obj2_data_base = NULL;
static uint8_t ign_idt[2048];
uint32_t ign_idt_base;

/* One clock behind both the BIOS tick count (INT 1Ah) and PIT channel 0: the
 * PIT frequency, counted from local midnight. The game combines the two (the
 * BIOS ticks plus the fraction the counter has reached), so the tick has to
 * advance exactly when the 16-bit counter wraps. */
static uint64_t pit_clock_now(void)
{
    /* SDL's counter rather than clock_gettime: on Windows that call comes from
     * libwinpthread, and an older copy of that DLL lacks clock_gettime64. */
    static uint64_t base;
    static int have_base;
    const uint64_t counter = SDL_GetPerformanceCounter();
    const uint64_t frequency = SDL_GetPerformanceFrequency();
    const uint64_t elapsed = (counter / frequency) * 1193182ull + (counter % frequency) * 1193182ull / frequency;

    if (!have_base) {
        const time_t now = time(NULL);
        struct tm local;

#ifdef _WIN32
        localtime_s(&local, &now);
#else
        localtime_r(&now, &local);
#endif
        base = ((uint64_t)local.tm_hour * 3600u + (uint64_t)local.tm_min * 60u + (uint64_t)local.tm_sec) * 1193182ull - elapsed;
        have_base = 1;
    }
    return base + elapsed;
}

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
 * jumps and calls, so a pending hardware interrupt can be taken between guest
 * instructions once the interrupt vectors are wired. */
void SR_CheckTimer(void)
{
    static uint32_t last_present;
    const uint32_t now = SDL_GetTicks();

    /* the window was closed: leave the guest code (Game_MainThread then reports 0) */
    if (Thread_Exit) Game_StopMain();

    IGN_DrainEventKeys();
    if (now - last_present >= 14u) {
        IGN_RequestPresent();
        last_present = now;
    }
}

/* IGN_TRACE_INT logs every guest software interrupt with its result, which is
 * how the start-up memory services get watched while the heap is still empty. */
static int ign_trace_int = -1;

static int trace_int_enabled(void)
{
    if (ign_trace_int < 0) ign_trace_int = getenv("IGN_TRACE_INT") != NULL;
    return ign_trace_int;
}

static void trace_int_in(const uint8_t IntNum, const interrupt_frame *frame)
{
    fprintf(stderr, "int %02x ax=%04x bx=%04x cx=%04x dx=%04x si=%04x di=%04x\n",
            IntNum, (uint16_t)frame->eax, (uint16_t)frame->ebx, (uint16_t)frame->ecx,
            (uint16_t)frame->edx, (uint16_t)frame->esi, (uint16_t)frame->edi);
}

static void trace_int_out(const interrupt_frame *frame)
{
    fprintf(stderr, "     -> ax=%04x bx=%04x cf=%u\n",
            (uint16_t)frame->eax, (uint16_t)frame->ebx,
            (frame->eflags & IGN_CF) ? 1u : 0u);
}

/* The game installs its own IRQ 1 handler (vector 9) and reads port 60h from
 * it, so a make/break code has to be delivered as an interrupt. The game polls
 * the BIOS clock (int 1Ah) all the time, which is where pending codes get
 * delivered; a handler that leaves the code unread drops it. */
#define IGN_KEY_MIN_HOLD_MS 60u

static void deliver_keyboard_irqs(void)
{
    static uint32_t make_tick;

    IGN_DrainEventKeys();
    while (key_raw_read != key_raw_write) {
        unsigned int before = key_raw_read;
        uint8_t code = key_raw_queue[key_raw_read];
        if (code == 0xe0u && ((key_raw_read + 1u) & (IGN_RAW_KEY_QUEUE_SIZE - 1u)) != key_raw_write)
            code = key_raw_queue[(key_raw_read + 1u) & (IGN_RAW_KEY_QUEUE_SIZE - 1u)];
        else if (code == 0xe0u) break;
        /* The event loop can hand over a key's press and release in one batch;
         * the game samples key state, so a release too soon after the press
         * would hide the press. Hold the release back for a few frames. */
        if (code & 0x80u) {
            if (SDL_GetTicks() - make_tick < IGN_KEY_MIN_HOLD_MS) break;
        } else {
            make_tick = SDL_GetTicks();
        }
        if (trace_kbd_enabled()) fprintf(stderr, "kbd irq1 -> %08x\n", interrupt_vectors[9]);
        if (!call_guest_interrupt_vector(0x09) || key_raw_read == before) {
            key_raw_read = (key_raw_read + 1u) & (IGN_RAW_KEY_QUEUE_SIZE - 1u);
        }
        if (guest_isr_running) break;
    }
}

static void dispatch_interrupt(const uint8_t IntNum, void *regs)
{
    interrupt_frame *frame = (interrupt_frame *)regs;

    if (IntNum == 0x1a) deliver_keyboard_irqs();

    switch (IntNum) {
        case 0x03:
            if (!call_guest_interrupt_vector(IntNum)) set_carry(frame, 0);
            return;
        case 0x08:
            if (!call_guest_interrupt_vector(IntNum)) set_carry(frame, 0);
            return;
        case 0x10:
            if (frame->eax == 0x4f02u || (frame->eax & 0xffffu) == 0x4f02u) {
                uint16_t width, height;
                if (vbe_find_mode((uint16_t)(frame->ebx & 0x1ffu), &width, &height) != NULL && !(frame->ebx & 0x4000u)) {
                    vbe_set_size(width, height, !(frame->ebx & 0x8000u));
                    set_ax(frame, 0x004f);
                } else {
                    set_ax(frame, 0x014f);
                }
                set_carry(frame, 0);
                return;
            }
            if ((frame->eax & 0xffffu) == 0x4f05u) {
                if (((frame->ebx >> 8) & 0xffu) == 0) vbe_select_bank(frame->edx & 0xffffu);
                else frame->edx = (frame->edx & ~0xffffu) | (vbe_bank & 0xffffu);
                set_ax(frame, 0x004f);
                set_carry(frame, 0);
                return;
            }
            if (frame_ah(frame) == 0x00 && (frame->eax & 0xffu) == 0x13u) vbe_set_size(320, 200, 1);
            if (frame_ah(frame) == 0x00) {
                /* Real DOS: mode 13h is the base VGA startup mode. */
                set_ax(frame, 0x0013u);
                set_carry(frame, 0);
                return;
            }
            if (frame_ah(frame) == 0x0f) {
                /* Provide the basic current-video-mode result expected by BIOS callers. */
                set_ax(frame, 0x0013u);
                set_carry(frame, 0);
                return;
            }
            break;
        case 0x16:
            if (frame_ah(frame) == 0x00 || frame_ah(frame) == 0x10) {
                ign_key_event key;

                if (trace_kbd_enabled()) fprintf(stderr, "int16 ah=%02x waiting for key (queue read=%u write=%u raw=%u/%u)\n", frame_ah(frame), key_read, key_write, key_raw_read, key_raw_write);
                while (!Thread_Exit) {
                    IGN_DrainEventKeys();
                    if (dequeue_key(&key)) {
                        if (trace_kbd_enabled()) fprintf(stderr, "int16 ah=%02x consumed key scan=%02x ascii=%02x\n", frame_ah(frame), key.scan, key.ascii);
                        set_ax(frame, (uint16_t)(((uint16_t)key.scan << 8) | key.ascii));
                        return;
                    }
                    SDL_Delay(1);
                }

                if (trace_kbd_enabled()) fprintf(stderr, "int16 ah=%02x exit without key\n", frame_ah(frame));
                set_ax(frame, 0);
                return;
            }
            if (frame_ah(frame) == 0x01 || frame_ah(frame) == 0x11) {
                ign_key_event key;

                IGN_DrainEventKeys();
                if (peek_key(&key)) {
                    if (trace_kbd_enabled()) fprintf(stderr, "int16 ah=%02x peek key scan=%02x ascii=%02x\n", frame_ah(frame), key.scan, key.ascii);
                    set_ax(frame, (uint16_t)(((uint16_t)key.scan << 8) | key.ascii));
                    frame->eflags &= ~IGN_ZF;
                } else {
                    if (trace_kbd_enabled()) fprintf(stderr, "int16 ah=%02x no pending key (ZF=1)\n", frame_ah(frame));
                    frame->eflags |= IGN_ZF;
                }
                return;
            }
            break;
        case 0x1a:
            if (frame_ah(frame) == 0) {
                /* BIOS clock: ticks since midnight at 18.2065 Hz (1193182 / 65536) */
                const uint64_t ticks = pit_clock_now() >> 16;

                frame->ecx = (uint32_t)(ticks >> 16) & 0xffffu;
                frame->edx = (uint32_t)ticks & 0xffffu;
                set_al(frame, 0);
            }
            set_carry(frame, 0);
            return;
        case 0x21:
            handle_dos_interrupt(frame);
            return;
        case 0x31:
            handle_dpmi_interrupt(frame);
            return;
        case 0x33:
            /* DOS4GW does not raise INT 21h from protected mode: it re-enters
             * its own service interrupt with AH holding the DOS function it
             * wants (AX = 0x44xx, the low byte carrying flags, e.g. 0x3D01 for
             * an open with AL=1). AH therefore already is the INT 21h selector,
             * so the DOS handler takes it unchanged. 60 of these sites exist in
             * the extender and in the game's own runtime calls. */
            handle_dos_interrupt(frame);
            return;
        case 0x49:
            /* The extender's DPMI entry, carrying the DPMI function number in
             * AX exactly as INT 31h does (0x0000 version, 0x0006 segment base,
             * 0x0100 allocate, 0x0101 free, 0x0300 free-memory info, 0x0200..),
             * so the DPMI handler is a drop-in. */
            handle_dpmi_interrupt(frame);
            return;
        default:
            /* Keep going with a neutral "success" result when possible. */
            set_carry(frame, 0);
            return;
    }

    /* Unhandled BIOS/DOS calls still keep control moving. */
    set_carry(frame, 0);
}

/* Every translated `int N` calls this (llasm-support/llasm_int.c). */
void CCALL X86_InterruptProcedure(const uint8_t IntNum, void *regs)
{
    interrupt_frame *frame = (interrupt_frame *)regs;

    if (trace_int_enabled()) trace_int_in(IntNum, frame);

    dispatch_interrupt(IntNum, regs);

    if (trace_int_enabled()) trace_int_out(frame);
}

static int ign_trace_kbd = -1;

static int trace_kbd_enabled(void)
{
    if (ign_trace_kbd < 0) ign_trace_kbd = getenv("IGN_TRACE_KBD") != NULL;
    return ign_trace_kbd;
}

/* PIT channel 0: a free-running 16-bit down counter at 1193182 Hz taken from
 * the host clock. A counter-latch command on port 0x43 freezes it, and port
 * 0x40 then yields the low and the high byte in turn (the game's timing code
 * waits for the counter to change). */
static uint16_t pit_latched;
static int pit_read_hi;

static uint16_t pit_counter_now(void)
{
    return (uint16_t)(0xffffu - (uint16_t)pit_clock_now());
}

/* llasm hardware procedure stubs — TODO until the real runtime is in place. */
uint32_t CCALL X86_InPortProcedure(uint16_t port, uint32_t size)
{
    uint32_t sb_value;

    (void)size;
    if (IGN_SbInPort(port, &sb_value)) return sb_value;
    if (port == 0x40) {
        if (!pit_read_hi) {
            if (pit_latched == 0) pit_latched = pit_counter_now();
            pit_read_hi = 1;
            return pit_latched & 0xffu;
        }
        pit_read_hi = 0;
        {
            uint32_t hi = (pit_latched >> 8) & 0xffu;
            pit_latched = 0;
            return hi;
        }
    }
    if (port == 0x60) {
        uint8_t code;
        ign_key_event key;
        if (dequeue_raw_scancode(&code)) {
            if (trace_kbd_enabled()) fprintf(stderr, "kbd port 0x60 read raw scan=%02x\n", code);
            return code;
        }
        if (dequeue_key(&key)) {
            if (trace_kbd_enabled()) fprintf(stderr, "kbd port 0x60 read key scan=%02x ascii=%02x\n", key.scan, key.ascii);
            return key.scan;
        }
        if (trace_kbd_enabled()) fprintf(stderr, "kbd port 0x60 empty (queue read=%u write=%u raw=%u/%u)\n", key_read, key_write, key_raw_read, key_raw_write);
        return 0;
    }
    if (port == 0x64) {
        const int avail = key_available();
        if (trace_kbd_enabled()) fprintf(stderr, "kbd port 0x64 avail=%d (queue read=%u write=%u raw=%u/%u)\n", avail, key_read, key_write, key_raw_read, key_raw_write);
        return avail ? 1u : 0u;
    }
    if (port == 0x3c7) return dac_state;
    if (port == 0x3c8) return dac_write_index;
    if (port == 0x3c9) {
        const uint8_t level = dac[dac_read_index][dac_read_component];
        if (++dac_read_component == 3) {
            dac_read_component = 0;
            dac_read_index++;
        }
        return level;
    }
    if (port == 0x3da) {
        /* Vertical retrace for 2 of 449 lines of a 70 Hz frame, so that loops
         * waiting for it to start (and end) both finish. */
        const uint64_t frame = SDL_GetPerformanceFrequency() * (449u * 800u) / 25175000u;
        const uint64_t position = SDL_GetPerformanceCounter() % frame;
        return (position >= frame * 412u / 449u && position < frame * 414u / 449u) ? 0x08u : 0x00u;
    }
    return 0;
}
/* 6-bit DAC level -> 8 bits, linear and rounded to nearest (63 -> 255), as
 * dosbox-staging maps it. */
static uint32_t dac_level_to_8bit(uint8_t level)
{
    return ((uint32_t)level * 255u + 31u) / 63u;
}

void CCALL X86_OutPortProcedure(uint16_t port, uint32_t size, uint32_t value)
{
    (void)size;
    if (IGN_SbOutPort(port, value)) return;
    if (port == 0x3c7) {
        dac_read_index = (uint8_t)value;
        dac_read_component = 0;
        dac_state = 3;
        return;
    }
    if (port == 0x3c8) {
        dac_write_index = (uint8_t)value;
        dac_write_component = 0;
        dac_state = 0;
        return;
    }
    if (port == 0x3c9) {
        dac[dac_write_index][dac_write_component] = (uint8_t)value & 0x3f;
        if (++dac_write_component == 3) {
            const uint8_t *colour = dac[dac_write_index];
            Set_Palette_Value(dac_write_index, dac_level_to_8bit(colour[0]),
                              dac_level_to_8bit(colour[1]), dac_level_to_8bit(colour[2]));
            dac_write_component = 0;
            dac_write_index++;
        }
        return;
    }
    if (port == 0x43 && (value & 0xc0u) == 0 && (value & 0x30u) == 0) {
        /* counter latch, channel 0 */
        pit_latched = pit_counter_now();
        if (pit_latched == 0) pit_latched = 1;
        pit_read_hi = 0;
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
/* IGN_TRACE_MEM logs every dynamic guest access llasm could not resolve to a
   static label, which is how the extender asks the host for memory facts. */
static int ign_trace_mem = -1;

static int trace_mem_enabled(void)
{
    if (ign_trace_mem < 0) ign_trace_mem = getenv("IGN_TRACE_MEM") != NULL;
    return ign_trace_mem;
}

uint32_t CCALL X86_ReadMemProcedure(uint32_t address, uint32_t size)
{
    uintptr_t target = 0;

    if (trace_mem_enabled()) printf("HOST read  address=0x%08x size=%u\n", address, size);

    if (address < IGN_PSP_SIZE) {
        if (Game_DosMemLastBlock != 0 && address != 0x2cu && address != 0x5cu) target = GAME_GUEST32_TO_PTR(Game_DosMemLastBlock + address);
        else target = (uintptr_t)Game_DosMemBase() + address;
    }

    if (target != 0) {
        uint32_t value = 0;
        memcpy(&value, (const void *)target, size);
        return value;
    }

    {
        const uint8_t *window = vga_window(address, size);
        if (window != NULL) {
            uint32_t value = 0;
            memcpy(&value, window, size);
            return value;
        }
    }

    return 0;
}
void CCALL X86_WriteMemProcedure(uint32_t address, uint32_t size, uint32_t value)
{
    uintptr_t target = 0;

    if (trace_mem_enabled()) printf("HOST write address=0x%08x size=%u value=0x%08x\n", address, size, value);

    if (address < IGN_PSP_SIZE) {
        if (Game_DosMemLastBlock != 0 && address != 0x2cu && address != 0x5cu) target = GAME_GUEST32_TO_PTR(Game_DosMemLastBlock + address);
        else target = (uintptr_t)Game_DosMemBase() + address;
    }

    if (target != 0) {
        memcpy((void *)target, &value, size);
        return;
    }

    if (vga_window(address, size) != NULL) {
        memcpy(vga_window(address, size), &value, size);
    }
}

static const char *data_root(void)
{
    const char *dir = getenv("IGN_DATA_DIR");
    return (dir != NULL && dir[0] != '\0') ? dir : ".";
}

int IGN_SelectWriteRoot(void)
{
    const char *env = getenv("IGN_WRITE_ROOT");

    if (env != NULL && env[0] != '\0') {
        snprintf(write_root, sizeof(write_root), "%s", env);
        write_root_is_data_root = 0;
        return 0;
    }

    /* No overlay when the data is beside the executable: write where it is. */
    snprintf(write_root, sizeof(write_root), "%s", data_root());
    write_root_is_data_root = 1;
    return 0;
}

const char *Game_WriteRoot(void)
{
    return write_root;
}

int Game_WriteRootIsDataRoot(void)
{
    return write_root_is_data_root;
}

int Game_ResolveDataPath(const char *dos_path, char *host_path, size_t host_path_size)
{
    const char *dir = data_root();
    size_t i;

    if (dos_path == NULL) return -1;

    if (strcmp(dir, ".") == 0) {
        snprintf(host_path, host_path_size, "%s", dos_path);
    } else {
        snprintf(host_path, host_path_size, "%s/%s", dir, dos_path);
    }

    for (i = 0; host_path[i] != '\0'; i++) {
        if (host_path[i] == '\\') host_path[i] = '/';
    }

    return 0;
}

int Game_GameDirWritePath(const char *dos_path, char *host_path, size_t host_path_size, void **new_in)
{
    const char *base = dos_path;

    while (*base != '\0') {
        if (*base == '\\' || *base == '/') base++;
        else break;
    }

    if (new_in != NULL) *new_in = NULL;
    snprintf(host_path, host_path_size, "%s/%s", write_root, base);

    return 0;
}

void Game_GameDirAdded(void *new_in, const char *host_path)
{
    (void)new_in;
    (void)host_path;
}

int Game_AttachHandle(game_file *file)
{
    int index;

    if (file == NULL) return -1;

    for (index = IGN_HANDLE_NUL + 1; index < GAME_MAX_HANDLES; index++) {
        if (handle_table[index] == NULL) {
            handle_table[index] = file;
            return index;
        }
    }

    return -1;
}

game_file *Game_HandleFile(int handle)
{
    if (handle < 0 || handle >= GAME_MAX_HANDLES) return NULL;
    return handle_table[handle];
}

void Game_ReleaseHandle(int handle)
{
    if (handle >= 0 && handle < GAME_MAX_HANDLES) handle_table[handle] = NULL;
}

game_file *Game_OpenCdFile(const char *dos_path, int write, int *on_cd)
{
    game_file *file;

    if (on_cd != NULL) *on_cd = 0;

    if (!Game_CdPresent()) return NULL;

    if (write) {
        errno = EACCES;
        return NULL;
    }

    file = Game_CdOpen(dos_path);
    if (file != NULL) {
        if (on_cd != NULL) *on_cd = 1;
        return file;
    }

    /* Not on CD: let the host layer try write-root/data-root fallback. */
    if (on_cd != NULL) *on_cd = 0;
    return NULL;
}

int Game_TraceFileEnabled(void)
{
    static int enabled = -1;

    if (enabled < 0) enabled = getenv("IGN_TRACE_FILE") != NULL;
    return enabled;
}

void Game_DumpGuestMemory(void)
{
    /* TODO: obj0+obj1+obj2 for a crash report. */
}

int key_available(void)
{
    return dos_has_ext_pending || key_read != key_write || key_raw_read != key_raw_write;
}

uint8_t dos_blocking_getch(void)
{
    ign_key_event key;

    if (dos_has_ext_pending) {
        dos_has_ext_pending = 0;
        return dos_ext_pending;
    }

    while (!Thread_Exit) {
        IGN_DrainEventKeys();
        if (dequeue_key(&key)) {
            if (key.ascii != 0) return key.ascii;
            if (key.scan != 0) {
                dos_ext_pending = key.scan;
                dos_has_ext_pending = 1;
                return 0;
            }
        }
        SDL_Delay(10);
    }

    return 0;
}

uint8_t dos_scan_to_ascii(uint8_t scan_code)
{
    switch (scan_code) {
        case 0x02: return '1';
        case 0x03: return '2';
        case 0x04: return '3';
        case 0x05: return '4';
        case 0x06: return '5';
        case 0x07: return '6';
        case 0x08: return '7';
        case 0x09: return '8';
        case 0x0a: return '9';
        case 0x0b: return '0';
        case 0x0c: return '-';
        case 0x0d: return '=';
        case 0x0e: return 0x08;
        case 0x0f: return 0x09;
        case 0x10: return 'q';
        case 0x11: return 'w';
        case 0x12: return 'e';
        case 0x13: return 'r';
        case 0x14: return 't';
        case 0x15: return 'y';
        case 0x16: return 'u';
        case 0x17: return 'i';
        case 0x18: return 'o';
        case 0x19: return 'p';
        case 0x1a: return '[';
        case 0x1b: return ']';
        case 0x1c: return 0x0d;
        case 0x1e: return 'a';
        case 0x1f: return 's';
        case 0x20: return 'd';
        case 0x21: return 'f';
        case 0x22: return 'g';
        case 0x23: return 'h';
        case 0x24: return 'j';
        case 0x25: return 'k';
        case 0x26: return 'l';
        case 0x27: return ';';
        case 0x28: return '\'';
        case 0x29: return '`';
        case 0x2b: return '\\';
        case 0x2c: return 'z';
        case 0x2d: return 'x';
        case 0x2e: return 'c';
        case 0x2f: return 'v';
        case 0x30: return 'b';
        case 0x31: return 'n';
        case 0x32: return 'm';
        case 0x33: return ',';
        case 0x34: return '.';
        case 0x35: return '/';
        case 0x39: return ' ';
        default: return 0;
    }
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
    const char *data_dir;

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

    if (Game_DosMemInit(IGN_LOWMEM_BASE, IGN_LOWMEM_SIZE, IGN_ARENA_START) != 0) {
        fprintf(stderr, "Ignition: could not map low memory\n");
        return -1;
    }
    ign_env_block = GAME_PTR_TO_GUEST32(Game_DosMemBase() + IGN_ENV_OFFSET);
    environ_array[0] = ign_env_block;
    environ_array[1] = 0;
    ign_environ = GAME_PTR_TO_GUEST32(environ_array);

    key_read = 0;
    key_write = 0;
    key_raw_read = 0;
    key_raw_write = 0;
    dos_has_ext_pending = 0;
    dos_ext_pending = 0;
    memset(handle_table, 0, sizeof(handle_table));

    psp_top = (uint16_t)((IGN_LOWMEM_BASE + IGN_LOWMEM_SIZE) >> 4);
    memcpy(Game_DosMemBase() + 0x5c, &psp_top, sizeof(psp_top));
    env_segment = (uint16_t)((IGN_LOWMEM_BASE + IGN_ENV_OFFSET) >> 4);
    memcpy(Game_DosMemBase() + 0x2c, &env_segment, sizeof(env_segment));
    /* DOS environment block: the card the game's sound driver looks for in
     * BLASTER, then the terminating NUL. */
    memcpy(Game_DosMemBase() + IGN_ENV_OFFSET, IGN_SB_BLASTER, sizeof(IGN_SB_BLASTER));
    /* DOS command tail at PSP:80h (filled from main args when available). */
    psp_write_command_tail();

    for (unsigned int index = 0; index < IGN_MAX_VECTORS; index++) {
#ifdef PTROFS_64BIT
        interrupt_vectors[index] = (uint32_t)((uintptr_t)c_ign_null_isr - pointer_offset);
#else
        interrupt_vectors[index] = PTR2REG(c_ign_null_isr);
#endif
    }

    data_dir = getenv("IGN_DATA_DIR");
    if (data_dir != NULL && data_dir[0] != '\0') {
        if (chdir(data_dir) != 0) {
            fprintf(stderr, "Ignition: cannot chdir to data root: %s\n", data_dir);
            return -1;
        }
    }

    if (IGN_SelectWriteRoot() != 0) {
        fprintf(stderr, "Ignition: no usable write directory; set IGN_WRITE_ROOT to an absolute path\n");
        return -1;
    }

    /* no audio device only silences the music */
    Game_AudioInit();
    if (Game_CdInit(data_dir != NULL ? data_dir : ".") != 0) {
        fprintf(stderr, "Ignition: no usable CD image or disc directory in %s; set IGN_CD_IMAGE or IGN_DATA_DIR\n",
                data_dir != NULL ? data_dir : ".");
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
    Game_AudioDeinit();
    Game_DosMemDeinit();
}

void IGN_RuntimeSetMainArgs(int argc, char *argv[])
{
    runtime_argc = argc;
    runtime_argv = argv;
    psp_write_command_tail();
}

/* Any thread: push EC_DISPLAY_FLIP_START so the main loop arms FlipActive and
 * wakes the flip thread. */
void IGN_RequestPresent(void)
{
    SDL_Event event;

    event.type = SDL_USEREVENT;
    event.user.code = EC_DISPLAY_FLIP_START;
    event.user.data1 = NULL;
    event.user.data2 = NULL;
    SDL_PushEvent(&event);
}

void IGN_DrainEventKeys(void)
{
    while (Game_KQueueRead != Game_KQueueWrite) {
        SDL_Event *event = &Game_EventKQueue[Game_KQueueRead];
        uint8_t scan;
        Game_KQueueRead = (Game_KQueueRead + 1u) & (GAME_KQUEUE_LENGTH - 1u);

        if ((event->type == SDL_KEYDOWN || event->type == SDL_KEYUP) && !event->key.repeat) {
            scan = keycode_to_scancode(event->key.keysym.sym);
            if (scan != 0) {
                /* the keys of the grey block send E0 before the code, which is
                 * how the game tells the arrows from the numeric keypad */
                if (keycode_is_extended(event->key.keysym.sym)) enqueue_raw_scancode(0xe0);
                if (event->type == SDL_KEYUP) {
                    enqueue_raw_scancode((uint8_t)(scan | 0x80u));
                    if (trace_kbd_enabled()) fprintf(stderr, "kbd enqueue raw break scan=%02x sym=%d\n", scan, event->key.keysym.sym);
                } else {
                    enqueue_raw_scancode(scan);
                    if (trace_kbd_enabled()) fprintf(stderr, "kbd enqueue raw make scan=%02x sym=%d\n", scan, event->key.keysym.sym);
                }
            }
        }

        if (event->type == SDL_KEYDOWN && !event->key.repeat) {
            ign_key_event key;
            if (key_from_sdl_event(&event->key, &key)) {
                enqueue_key(key.scan, key.ascii);
                if (trace_kbd_enabled()) fprintf(stderr, "kbd enqueue ascii scan=%02x ascii=%02x sym=%d\n", key.scan, key.ascii, event->key.keysym.sym);
            }
        }
    }
}

void IGN_ProgramPit(uint32_t divisor)
{
    (void)divisor;
}

int IGN_CallGuestTimerCallback(uint32_t target, uint32_t user)
{
    (void)target;
    (void)user;
    return 0;
}

int IGN_GuestInterruptsEnabled(void)
{
    return X86_InterruptFlag != 0;
}

void *IGN_Obj2Pointer(uint32_t flat)
{
    /* The generated LLASM references live guest globals by flat address.
     * The first exported block label we have is `loc_38086` in the large
     * BSS/stack region, and `stack_start` is the end of the same block.
     * Translate those flat values back into real host memory; for the file-backed
     * data window we allocate a small backing block because the binary itself is
     * not mapped as a target image. */
    if (flat >= 0x10370000u && flat <= 0x10501878u) {
        return (void *)((uintptr_t)&loc_38086 - 0x103700c4u + flat);
    }
    if (flat >= 0xF4000u && flat <= 0x10501878u) {
        return (void *)((uintptr_t)&stack_start - 0x10501878u + flat);
    }
    if (flat >= 0x90000u && flat < 0xF4000u) {
        static const uint32_t obj2_data_size = 0xF4000u - 0x90000u;
        if (ign_obj2_data_base == NULL) {
            ign_obj2_data_base = (uint8_t *)x86_malloc(obj2_data_size + 4096u);
            if (ign_obj2_data_base == NULL) return NULL;
            memset(ign_obj2_data_base, 0, obj2_data_size + 4096u);
        }
        return ign_obj2_data_base + (flat - 0x90000u);
    }
    return NULL;
}

#ifdef __cplusplus
}
#endif
