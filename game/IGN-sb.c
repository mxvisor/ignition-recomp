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

/* A Sound Blaster 2.0 for the game's own sound driver (MAINDOS.EXE mixes in
 * software, then streams through 8-bit auto-init DMA).  The driver polls the
 * DMA count register to see how far the card has played and writes new samples
 * behind it; its IRQ handler only acknowledges.  So no interrupt is delivered:
 * the DSP commands, the DMA channel registers and a position that advances with
 * the audio device's own consumption are enough. */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL.h>

#include "Game_dosmem.h"
#include "IGN-sb.h"

#define DMA_CHANNELS 4

static const uint8_t dma_page_port[DMA_CHANNELS] = { 0x87, 0x83, 0x81, 0x82 };

typedef struct {
    uint16_t address;
    uint16_t count;
    uint8_t page;
} dma_channel;

static dma_channel dma[DMA_CHANNELS];
static uint8_t dma_flipflop;

static uint8_t dsp_out[16];
static unsigned int dsp_out_count;
static uint8_t dsp_command;
static uint8_t dsp_params[2];
static unsigned int dsp_param_count;
static unsigned int dsp_param_need;
static uint8_t dsp_reset_pending;
static uint8_t dsp_time_constant = 0xd3;
static uint32_t dsp_block_size;
static uint8_t dsp_speaker;
static uint8_t dsp_irq_pending;

static SDL_AudioDeviceID audio_device;
static SDL_mutex *audio_lock;
static int audio_samples;
static uint32_t play_rate;
static volatile int playing;
static uint32_t play_start;     /* physical address of the DMA buffer */
static uint32_t play_length;    /* bytes in the DMA buffer */
static uint32_t play_position;  /* next byte the device will consume */
static uint64_t play_stamp;     /* SDL_GetPerformanceCounter() at the last callback */

static uint32_t current_rate(void)
{
    return 1000000u / (256u - dsp_time_constant);
}

static void SDLCALL audio_callback(void *userdata, Uint8 *stream, int length)
{
    uint8_t *buffer;
    int index;

    (void)userdata;
    SDL_LockMutex(audio_lock);
    /* the DMA address as the driver programmed it: the block's own address
     * (below 16 MB, so the page register holds it) or, as under DOS, its
     * real-mode linear address */
    buffer = playing ? Game_DosMemPtr(play_start, 1) : NULL;
    if (buffer == NULL || play_length == 0 || !dsp_speaker) {
        memset(stream, 0x80, (size_t)length);
        if (buffer != NULL && play_length != 0) play_position = (play_position + (uint32_t)length) % play_length;
    } else {
        for (index = 0; index < length; index++) {
            stream[index] = buffer[play_position];
            if (++play_position >= play_length) play_position = 0;
        }
    }
    play_stamp = SDL_GetPerformanceCounter();
    SDL_UnlockMutex(audio_lock);
}

static void audio_open(void)
{
    SDL_AudioSpec want;
    SDL_AudioSpec have;
    uint32_t rate = current_rate();

    if (audio_device != 0 && play_rate == rate) return;
    if (audio_device != 0) {
        SDL_CloseAudioDevice(audio_device);
        audio_device = 0;
    }
    if (audio_lock == NULL) audio_lock = SDL_CreateMutex();
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return;
    SDL_zero(want);
    want.freq = (int)rate;
    want.format = AUDIO_U8;
    want.channels = 1;
    want.samples = 128;
    want.callback = audio_callback;
    audio_device = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (audio_device == 0) {
        fprintf(stderr, "Ignition: no Sound Blaster output: %s\n", SDL_GetError());
        return;
    }
    audio_samples = have.samples;
    play_rate = rate;
    play_stamp = SDL_GetPerformanceCounter();
    SDL_PauseAudioDevice(audio_device, 0);
}

static void dsp_start(void)
{
    const dma_channel *channel = &dma[IGN_SB_DMA];

    SDL_LockMutex(audio_lock != NULL ? audio_lock : (audio_lock = SDL_CreateMutex()));
    play_start = ((uint32_t)channel->page << 16) | channel->address;
    play_length = (uint32_t)channel->count + 1u;
    play_position = 0;
    playing = 1;
    SDL_UnlockMutex(audio_lock);
    audio_open();
}

static void dsp_put(uint8_t value)
{
    if (dsp_out_count < sizeof(dsp_out)) dsp_out[dsp_out_count++] = value;
}

static void dsp_reset(void)
{
    SDL_LockMutex(audio_lock != NULL ? audio_lock : (audio_lock = SDL_CreateMutex()));
    playing = 0;
    SDL_UnlockMutex(audio_lock);
    dsp_command = 0;
    dsp_param_need = 0;
    dsp_param_count = 0;
    dsp_out_count = 0;
    dsp_irq_pending = 0;
    dsp_speaker = 0;
    dsp_put(0xaa);
}

static void dsp_execute(void)
{
    switch (dsp_command) {
        case 0x40: dsp_time_constant = dsp_params[0]; break;
        case 0x48: dsp_block_size = ((uint32_t)dsp_params[1] << 8 | dsp_params[0]) + 1u; break;
        case 0x14: case 0x1c: dsp_start(); break;
        default: break;
    }
}

static void dsp_write(uint8_t value)
{
    if (dsp_param_need != 0) {
        dsp_params[dsp_param_count++] = value;
        if (dsp_param_count == dsp_param_need) {
            dsp_param_need = 0;
            dsp_execute();
        }
        return;
    }
    dsp_command = value;
    dsp_param_count = 0;
    switch (value) {
        case 0x40: dsp_param_need = 1; break;
        case 0x48: case 0x14: dsp_param_need = 2; break;
        case 0x1c: dsp_execute(); break;
        case 0xd1: dsp_speaker = 1; break;
        case 0xd3: dsp_speaker = 0; break;
        case 0xd0: case 0xda:
            SDL_LockMutex(audio_lock != NULL ? audio_lock : (audio_lock = SDL_CreateMutex()));
            playing = 0;
            SDL_UnlockMutex(audio_lock);
            break;
        case 0xd4:
            if (play_length != 0) playing = 1;
            break;
        case 0xe1: dsp_put(2); dsp_put(1); break;
        case 0xd8: dsp_put(dsp_speaker ? 0xff : 0x00); break;
        default: break;
    }
}

/* The byte the card is about to read, as the DMA count register shows it: the
 * count runs down from length - 1 and reloads on wrap (auto-init). */
static uint16_t dma_count_now(void)
{
    uint32_t position;

    if (play_length == 0) return dma[IGN_SB_DMA].count;
    SDL_LockMutex(audio_lock);
    position = play_position;
    if (playing && audio_device != 0) {
        const uint64_t elapsed = SDL_GetPerformanceCounter() - play_stamp;
        uint64_t ahead = elapsed * play_rate / SDL_GetPerformanceFrequency();

        if (ahead > (uint64_t)audio_samples) ahead = (uint64_t)audio_samples;
        position = (position + (uint32_t)ahead) % play_length;
    }
    SDL_UnlockMutex(audio_lock);
    return (uint16_t)(play_length - 1u - position);
}

int IGN_SbInPort(uint16_t port, uint32_t *value)
{
    if (port >= IGN_SB_BASE && port < IGN_SB_BASE + 0x10u) {
        switch (port - IGN_SB_BASE) {
            case 0x0a:
                if (dsp_out_count == 0) { *value = 0xff; return 1; }
                *value = dsp_out[0];
                memmove(dsp_out, dsp_out + 1, --dsp_out_count);
                return 1;
            case 0x0c: *value = 0x00; return 1;
            case 0x0e:
                *value = (dsp_out_count != 0 || dsp_irq_pending) ? 0x80u : 0x00u;
                dsp_irq_pending = 0;
                return 1;
            default: *value = 0xff; return 1;
        }
    }
    if (port < 8u) {
        const unsigned int channel = port >> 1;

        dma_flipflop ^= 1;
        if (port & 1u) {
            static uint16_t latched;

            /* The count moves while the driver reads its two bytes; keep both
             * halves from the same instant, as the first read latches it. */
            if (dma_flipflop) latched = channel == IGN_SB_DMA ? dma_count_now() : dma[channel].count;
            *value = dma_flipflop ? (latched & 0xffu) : (latched >> 8);
        } else {
            *value = dma_flipflop ? (dma[channel].address & 0xffu) : (dma[channel].address >> 8);
        }
        return 1;
    }
    return 0;
}

int IGN_SbOutPort(uint16_t port, uint32_t value)
{
    unsigned int channel;

    if (getenv("IGN_TRACE_SB") != NULL && (port >= 0x200 && port < 0x230)) fprintf(stderr, "sb out %03x=%02x\n", port, value);

    if (port >= IGN_SB_BASE && port < IGN_SB_BASE + 0x10u) {
        switch (port - IGN_SB_BASE) {
            case 0x06:
                if (value & 1u) dsp_reset_pending = 1;
                else if (dsp_reset_pending) { dsp_reset_pending = 0; dsp_reset(); }
                break;
            case 0x0c: dsp_write((uint8_t)value); break;
            default: break;
        }
        return 1;
    }
    if (port < 8u) {
        uint16_t *field;
        channel = port >> 1;
        field = (port & 1u) ? &dma[channel].count : &dma[channel].address;
        if (dma_flipflop == 0) *field = (uint16_t)((*field & 0xff00u) | (value & 0xffu));
        else *field = (uint16_t)((*field & 0x00ffu) | ((value & 0xffu) << 8));
        dma_flipflop ^= 1;
        return 1;
    }
    if (port == 0x0c) { dma_flipflop = 0; return 1; }
    if (port == 0x0a || port == 0x0b) return 1;
    for (channel = 0; channel < DMA_CHANNELS; channel++) {
        if (port == dma_page_port[channel]) {
            dma[channel].page = (uint8_t)value;
            return 1;
        }
    }
    return 0;
}

void IGN_SbShutdown(void)
{
    if (audio_device != 0) SDL_CloseAudioDevice(audio_device);
    audio_device = 0;
    playing = 0;
}
