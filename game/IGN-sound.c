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

/* Digital sound: the Miles AIL 3.x calls MAINDOS.EXE makes, replaced natively.
 *
 * SKELETON: the SDL_mixer device (shared with CD audio) is opened for real;
 * the 18 AIL entry points are TODO stubs.  The real thing plays the game's
 * samples out of its sound table -- the table's flat address, record count and
 * layout are game data that has to be found in MAINDOS.EXE first: the game
 * loads it and drives AIL from a small module through these 18 cdecl entry
 * points, located via the AIL debug-trace strings ("AIL_start_sample(0x%X)").
 * external_procedures.sci routes them to SR-asm-calls.llasm, which calls the
 * Game_AIL_* functions here.  A real AIL talks to a 16-bit real-mode .DIG
 * driver through INT 66h, which nothing here can run; SDL_mixer plays the
 * samples instead.
 *
 * AIL's timer service matters more than the sound: with a DIG driver the game
 * runs its per-frame tick as an AIL timer callback and reprograms the PIT
 * itself; Game_AIL_TimerInterrupt and Game_DosCallGuestTimer (SR-SDK's
 * runtime/dos/Game_dosint.c) are where that is rebuilt. */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <SDL.h>
#include <SDL_mixer.h>

#include "Game_defs.h"
#include "Game_vars.h"
#include "IGN-runtime.h"
#include "Game_sound.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IGN_MIXER_CHANNELS 16

static int audio_open;

int Game_AudioInit(void)
{
    int audio_rate;
    Uint16 audio_format;
    int audio_channels;

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "Ignition: no audio: %s\n", SDL_GetError());
        return -1;
    }
    /* the format audio/pc.c's Init_Audio chose */
    if (Mix_OpenAudio(Game_AudioRate, (Uint16)Game_AudioFormat, (int)Game_AudioChannels, Game_AudioBufferSize) != 0) {
        fprintf(stderr, "Ignition: no audio: %s\n", Mix_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return -1;
    }
    Mix_QuerySpec(&audio_rate, &audio_format, &audio_channels);
    Mix_AllocateChannels(IGN_MIXER_CHANNELS);
    audio_open = 1;
    return 0;
}

void Game_AudioDeinit(void)
{
    if (!audio_open) return;
    Mix_HaltChannel(-1);
    Mix_CloseAudio();
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    audio_open = 0;
}

int Game_AudioIsOpen(void)
{
    return audio_open;
}

void Game_AIL_TimerInterrupt(void)
{
    /* TODO: advance AIL's timers and call the guest timer callbacks. */
}

void Game_AIL_startup(void)
{
    /* TODO */
}

void Game_AIL_shutdown(void)
{
    /* TODO */
}

int32_t Game_AIL_set_preference(uint32_t number, int32_t value)
{
    /* TODO */
    (void)number;
    (void)value;
    return 0;
}

int32_t Game_AIL_register_timer(uint32_t callback)
{
    /* TODO */
    (void)callback;
    return 0;
}

void Game_AIL_set_timer_period(int32_t timer, uint32_t microseconds)
{
    /* TODO */
    (void)timer;
    (void)microseconds;
}

void Game_AIL_start_timer(int32_t timer)
{
    /* TODO */
    (void)timer;
}

int32_t Game_AIL_install_DIG_INI(uint32_t *dig)
{
    /* TODO */
    (void)dig;
    return 0;
}

void *Game_AIL_allocate_sample_handle(void *dig)
{
    /* TODO */
    (void)dig;
    return NULL;
}

void Game_AIL_init_sample(void *S)
{
    /* TODO */
    (void)S;
}

void Game_AIL_set_sample_address(void *S, void *start, uint32_t len)
{
    /* TODO */
    (void)S;
    (void)start;
    (void)len;
}

void Game_AIL_set_sample_type(void *S, int32_t format, uint32_t flags)
{
    /* TODO */
    (void)S;
    (void)format;
    (void)flags;
}

void Game_AIL_start_sample(void *S)
{
    /* TODO */
    (void)S;
}

void Game_AIL_stop_sample(void *S)
{
    /* TODO */
    (void)S;
}

void Game_AIL_end_sample(void *S)
{
    /* TODO */
    (void)S;
}

void Game_AIL_set_sample_playback_rate(void *S, int32_t playback_rate)
{
    /* TODO */
    (void)S;
    (void)playback_rate;
}

void Game_AIL_set_sample_volume(void *S, int32_t volume)
{
    /* TODO */
    (void)S;
    (void)volume;
}

void Game_AIL_set_sample_loop_count(void *S, int32_t loop_count)
{
    /* TODO */
    (void)S;
    (void)loop_count;
}

uint32_t Game_AIL_sample_status(void *S)
{
    /* TODO: SMP_DONE = 0x0002, SMP_PLAYING = 0x0004, SMP_STOPPED = 0x0008. */
    (void)S;
    return 0x0002u;
}

#ifdef __cplusplus
}
#endif
