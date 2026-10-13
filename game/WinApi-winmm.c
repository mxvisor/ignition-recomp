/**
 *
 *  Copyright (C) 2019-2026 Roman Pauer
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
 *  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WIDTH WARRANTIES OF MERCHANTABILITY,
 *  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *  SOFTWARE.
 *
 */

#include "WinApi-winmm.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#else
#include <SDL.h>
#endif

#if (defined(__WIN32__) || defined(__WINDOWS__)) && !defined(_WIN32)
#define _WIN32
#endif

#define eprintf(...) fprintf(stderr,__VA_ARGS__)

#ifdef __cplusplus
extern "C" {
#endif

uint32_t CCALL timeGetTime_c(void)
{
    eprintf("timeGetTime\n");
    return (uint32_t)SDL_GetTicks();
}

/* ----------------------------------------------------------- timeSetEvent / timeKillEvent */

void * CCALL timeSetEvent_c(uint32_t a0, uint32_t a1, void *a2, uint32_t a3, uint32_t a4)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4;
    return (void *)1;
}

void CCALL timeKillEvent_c(uint32_t a0)
{
    (void)a0;
}

/* ----------------------------------------------------------- timeBeginPeriod / timeEndPeriod */

void CCALL timeBeginPeriod_c(uint32_t a0)
{
    (void)a0;
}

void CCALL timeEndPeriod_c(uint32_t a0)
{
    (void)a0;
}

/* ----------------------------------------------------------- timeGetDevCaps / joyGetDevCapsA / joyGetPosEx */

void * CCALL timeGetDevCaps_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return (void *)0;
}

void CCALL joyGetDevCapsA_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
}

void CCALL joyGetPosEx_c(uint32_t a0, void *a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
}

#ifdef __cplusplus
}
#endif
