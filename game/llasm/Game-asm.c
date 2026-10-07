/**
 *
 *  Copyright (C) 2016-2026 Roman Pauer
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

/* Minimal C<->llasm glue: just enough to call into the recompiled entry point.
   Unlike Albion's Game-asm.c (which this is modelled on), there is no timer-ISR reentry
   point or function-pointer-table call bridge (Game_RunTimer_Asm, Game_MouseMove, etc.):
   nothing calls into the game that way, and each would need its own alias in
   SR/SR-games/Ignition/SR/llasm/global_aliases.sci (which has only main_). */

#include <stdio.h>
#include <stdlib.h>
#if !(defined(__GNUC__) && defined(_WIN64))
#include <setjmp.h>
#if defined(_MSC_VER) && defined(_WIN64)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#endif
#include "llasm_cpu.h"

#ifdef __cplusplus
extern "C" {
#endif

extern _cpu *x86_initialize_cpu(void);
extern void x86_deinitialize_cpu(void);
extern void IGN_RuntimeSetMainArgs(int argc, char *argv[]);

extern void CCALL c_main_(CPU);

#ifdef __cplusplus
}
#endif

#if defined(__GNUC__) && defined(_WIN64)
static intptr_t exit_env[5];
#else
static jmp_buf *exit_env = NULL;
#if defined(_MSC_VER) && defined(_WIN64)
static int (*dyn_intrinsic_setjmp)(jmp_buf, void *);
static void (*dyn_longjmp)(jmp_buf, int);
#endif
#endif

static int main_return_value;


EXTERNC void CCALL Game_ExitMain_Asm(int32_t status)
{
    main_return_value = status;
#if defined(__GNUC__) && defined(_WIN64)
    __builtin_longjmp(exit_env, 1);
#elif defined(_MSC_VER) && defined(_WIN64)
    if (exit_env != NULL)
    {
        (dyn_longjmp != NULL) ? dyn_longjmp(*exit_env, 1) : longjmp(*exit_env, 1);
    }
#else
    if (exit_env != NULL)
    {
        longjmp(*exit_env, 1);
    }
#endif
}

void CCALL Game_StopMain_Asm(void)
{
    main_return_value = 1;
#if defined(__GNUC__) && defined(_WIN64)
    __builtin_longjmp(exit_env, 1);
#elif defined(_MSC_VER) && defined(_WIN64)
    if (exit_env != NULL)
    {
        (dyn_longjmp != NULL) ? dyn_longjmp(*exit_env, 1) : longjmp(*exit_env, 1);
    }
#else
    if (exit_env != NULL)
    {
        longjmp(*exit_env, 1);
    }
#endif
}

int CCALL Game_Main_Asm(int argc, char *argv[])
{
#if defined(__GNUC__) && defined(_WIN64)
    if (__builtin_setjmp(exit_env) == 0)
#elif defined(_MSC_VER) && defined(_WIN64)
    HMODULE hLib;

    hLib = GetModuleHandleW(L"ucrtbase.dll");
    if (hLib != NULL)
    {
        dyn_intrinsic_setjmp = (int (*)(jmp_buf, void *))GetProcAddress(hLib, "__intrinsic_setjmp");
        dyn_longjmp = (void (*)(jmp_buf, int))GetProcAddress(hLib, "longjmp");
    }
    if (hLib == NULL || dyn_intrinsic_setjmp == NULL || dyn_longjmp == NULL)
    {
        dyn_intrinsic_setjmp = NULL;
        dyn_longjmp = NULL;
    }

    if (exit_env == NULL)
    {
        exit_env = (jmp_buf *)malloc(sizeof(jmp_buf));
        if (exit_env == NULL)
        {
            return 1;
        }
    }

    if (((dyn_intrinsic_setjmp != NULL) ? dyn_intrinsic_setjmp(*exit_env, NULL) : setjmp(*exit_env)) == 0)
#else
    if (exit_env == NULL)
    {
        exit_env = (jmp_buf *)malloc(sizeof(jmp_buf));
        if (exit_env == NULL)
        {
            return 1;
        }
    }

    if (setjmp(*exit_env) == 0)
#endif
    {
        _cpu *cpu;
        int retval;

        cpu = x86_initialize_cpu();

        /* The generated `main_` prologue begins by `push ebx; push ecx`, then it
         * overwrites them with the incoming argc/argv values. The save slots therefore
         * need a valid stack-backed pointer before the push sequence, and the general
         * guest registers also need a non-null arena so the early startup stores never
         * write through NULL. */
        eax = argc;
        edx = PTR2REG(argv);
        ebx = PTR2REG(cpu->stack_top) - 8u;
        ecx = PTR2REG(cpu->stack_top) - 8u;
        esi = PTR2REG(cpu->stack_top);
        edi = PTR2REG(cpu->stack_top);
        ebp = PTR2REG(cpu->stack_top);
        esp = PTR2REG(cpu->stack_top) - 8u;
        eflags = 0x3202u;

#ifdef PTROFS_64BIT
        fprintf(stderr, "MAINASM: cpu=%p stack_top=%p esp=%08x ptr_off=%llu\n",
                (void *)cpu, (void *)cpu->stack_top,
                cpu->_esp, (unsigned long long)cpu->_pointer_offset);
#else
        fprintf(stderr, "MAINASM: cpu=%p stack_top=%p esp=%08x\n",
                (void *)cpu, (void *)cpu->stack_top,
                cpu->_esp);
#endif
        fflush(stderr);

        c_main_(cpu);

        retval = eax;

        x86_deinitialize_cpu();

        return retval;
    }
    else
    {
        x86_deinitialize_cpu();

        return main_return_value;
    }
}
