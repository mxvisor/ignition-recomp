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

#ifndef IGN_SB_H
#define IGN_SB_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The BLASTER settings the game's own sound driver is told about. */
#define IGN_SB_BASE 0x220u
#define IGN_SB_IRQ 5
#define IGN_SB_DMA 1
#define IGN_SB_BLASTER "BLASTER=A220 I5 D1 T1"

/* A Sound Blaster 2.0 as the game's driver drives it: the DSP at the base port,
 * the 8-bit DMA channel registers, no IRQ delivery.  Both return 1 when the
 * port belongs to the card (value is the byte read), 0 when it does not. */
int IGN_SbInPort(uint16_t port, uint32_t *value);
int IGN_SbOutPort(uint16_t port, uint32_t value);
void IGN_SbShutdown(void);

#ifdef __cplusplus
}
#endif

#endif
