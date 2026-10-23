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

#ifndef IGN_RUNTIME_H
#define IGN_RUNTIME_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "Game_defs.h"     /* CCALL */
#include "Game_vfs.h"      /* the DOS file layer this runtime shares with Game_vfs.c */
#include "Game_dosregs.h" /* Game_DosRegs */

/* What the rest of the port (Game_hooks.h, the llasm glue) asks of
 * IGN-runtime.c; the DOS runtime itself is SR-SDK's runtime/dos. */

#ifdef __cplusplus
extern "C" {
#endif

int IGN_RuntimeInit(void);
void IGN_RuntimeDeinit(void);
void IGN_RuntimeSetMainArgs(int argc, char *argv[]);
/* Save the VBE window's bank into video memory, before a frame is read. */
void IGN_SyncVideo(void);
/* The hooks of Game_hooks.h */
int IGN_DosInterrupt(uint8_t number, Game_DosRegs *regs);
int IGN_DosRealModeInterrupt(uint8_t vector, Game_DosRegs *regs, uint16_t es);
uint8_t *IGN_DosVideoWindow(uint32_t address, uint32_t size);

#ifdef __cplusplus
}
#endif

#endif
