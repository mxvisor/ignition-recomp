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

/* The animation player's frame decoder, the same in the three programs: their
 * original keeps it as machine code in its data, which the recompiler does not
 * translate, so the 255-opcode stream is decoded here.  EAX points at the
 * player record (packed: frame buffer at +4, frame count word at +8, loop
 * word at +0xA, frame counter word at +0x14, start of the stream at +0x1A,
 * read position at +0x1E).  The frame is a delta painted into the persistent
 * buffer; the result in EAX is 0 when the clip is over and does not loop,
 * else 1.  With IGN_CDP_CHECK_OPEN (MAINDOS.EXE) it is -1 when the record is
 * not open (its dword at +0x16 is 0).
 *
 * A program's .c includes this file once, after llasm_cpu.h and
 * Game_memory.h. */

#ifdef __cplusplus
extern "C"
#endif
void CCALL ign_cdp_decode(_cpu *cpu)
{
    uint8_t *record = (uint8_t *)GAME_GUEST32_TO_PTR(cpu->_eax);
    uint32_t stream_at, buffer_at;
    const uint8_t *src;
    uint8_t *dst;
    uint16_t frames, counter, loop;

#ifdef IGN_CDP_CHECK_OPEN
    {
        uint32_t open;

        memcpy(&open, record + 0x16, 4);
        if (open == 0)
        {
            cpu->_eax = 0xffffffffu;
            return;
        }
    }
#endif
    memcpy(&stream_at, record + 0x1e, 4);
    memcpy(&buffer_at, record + 4, 4);
    src = (const uint8_t *)GAME_GUEST32_TO_PTR(stream_at);
    dst = (uint8_t *)GAME_GUEST32_TO_PTR(buffer_at);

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

    stream_at = GAME_PTR_TO_GUEST32(src);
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
