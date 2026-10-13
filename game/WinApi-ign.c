/*
 *  Ignition Win32 import shim - link-correct stubs.
 *
 *  Every import resolves and every wrapper pops the correct number of
 *  stdcall arguments, so the port links. Each stub is weak: a strong
 *  definition in WinApi-ign-impl.c overrides it. Added per function as
 *  runtime testing demands.
 *
 *  Generated: 2026-10-10
 */

#include "WinApi-ign.h"

#if defined(__GNUC__)
#define IGN_STUB __attribute__((weak))
#else
#define IGN_STUB
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ClientToScreen */
IGN_STUB uint32_t CCALL ClientToScreen_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* CompareStringA */
IGN_STUB uint32_t CCALL CompareStringA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return 0;
}

/* CompareStringW */
IGN_STUB uint32_t CCALL CompareStringW_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return 0;
}

/* DialogBoxParamA */
IGN_STUB uint32_t CCALL DialogBoxParamA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4;
    return 0;
}

/* DirectInputCreateA */
IGN_STUB uint32_t CCALL DirectInputCreateA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

/* DirectPlayCreate */
void * CCALL DirectPlayCreate_c(void *a0, void *a1, void *a2)
{
    (void)a0; (void)a1; (void)a2;
    return 0;
}

/* DirectPlayEnumerateA */
void * CCALL DirectPlayEnumerateA_c(void *a0, void *a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* EnableWindow */
IGN_STUB uint32_t CCALL EnableWindow_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* EndDialog */
IGN_STUB uint32_t CCALL EndDialog_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* FlushFileBuffers */
IGN_STUB uint32_t CCALL FlushFileBuffers_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* FreeEnvironmentStringsA */
IGN_STUB uint32_t CCALL FreeEnvironmentStringsA_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* FreeEnvironmentStringsW */
IGN_STUB uint32_t CCALL FreeEnvironmentStringsW_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* GetACP */
IGN_STUB uint32_t CCALL GetACP_c(void)
{
    return 0;
}

/* GetCPInfo */
IGN_STUB uint32_t CCALL GetCPInfo_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* GetClientRect */
IGN_STUB uint32_t CCALL GetClientRect_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* GetCommandLineA */
IGN_STUB uint32_t CCALL GetCommandLineA_c(void)
{
    return 0;
}

/* GetDC */
IGN_STUB uint32_t CCALL GetDC_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* GetDeviceCaps */
IGN_STUB uint32_t CCALL GetDeviceCaps_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* GetDlgItem */
IGN_STUB uint32_t CCALL GetDlgItem_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* GetDlgItemTextA */
IGN_STUB uint32_t CCALL GetDlgItemTextA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

/* GetEnvironmentStrings */
IGN_STUB uint32_t CCALL GetEnvironmentStrings_c(void)
{
    return 0;
}

/* GetEnvironmentStringsW */
IGN_STUB uint32_t CCALL GetEnvironmentStringsW_c(void)
{
    return 0;
}

/* GetFileType */
IGN_STUB uint32_t CCALL GetFileType_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* GetMenu */
IGN_STUB uint32_t CCALL GetMenu_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* GetModuleFileNameA */
IGN_STUB uint32_t CCALL GetModuleFileNameA_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
    return 0;
}

/* GetModuleHandleA */
IGN_STUB uint32_t CCALL GetModuleHandleA_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* GetOEMCP */
IGN_STUB uint32_t CCALL GetOEMCP_c(void)
{
    return 0;
}

/* GetProcAddress */
IGN_STUB uint32_t CCALL GetProcAddress_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* GetStartupInfoA */
IGN_STUB uint32_t CCALL GetStartupInfoA_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* GetStdHandle */
IGN_STUB uint32_t CCALL GetStdHandle_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* GetStringTypeA */
IGN_STUB uint32_t CCALL GetStringTypeA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4;
    return 0;
}

/* GetStringTypeW */
IGN_STUB uint32_t CCALL GetStringTypeW_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

/* GetTimeZoneInformation */
IGN_STUB uint32_t CCALL GetTimeZoneInformation_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* GetVersion */
IGN_STUB uint32_t CCALL GetVersion_c(void)
{
    return 0;
}

/* GetWindowLongA */
IGN_STUB uint32_t CCALL GetWindowLongA_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* GetWindowRect */
IGN_STUB uint32_t CCALL GetWindowRect_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* GlobalAlloc */
IGN_STUB uint32_t CCALL GlobalAlloc_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* GlobalFree */
IGN_STUB uint32_t CCALL GlobalFree_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* GlobalHandle */
IGN_STUB uint32_t CCALL GlobalHandle_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* GlobalLock */
IGN_STUB uint32_t CCALL GlobalLock_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* GlobalUnlock */
IGN_STUB uint32_t CCALL GlobalUnlock_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* HeapAlloc */
IGN_STUB uint32_t CCALL HeapAlloc_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
    return 0;
}

/* HeapCreate */
IGN_STUB uint32_t CCALL HeapCreate_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
    return 0;
}

/* HeapDestroy */
IGN_STUB uint32_t CCALL HeapDestroy_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* HeapFree */
IGN_STUB uint32_t CCALL HeapFree_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
    return 0;
}

/* HeapReAlloc */
IGN_STUB uint32_t CCALL HeapReAlloc_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

/* LCMapStringA */
IGN_STUB uint32_t CCALL LCMapStringA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return 0;
}

/* LCMapStringW */
IGN_STUB uint32_t CCALL LCMapStringW_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return 0;
}

/* LoadLibraryA */
IGN_STUB uint32_t CCALL LoadLibraryA_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* MoveFileA */
IGN_STUB uint32_t CCALL MoveFileA_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* MultiByteToWideChar */
IGN_STUB uint32_t CCALL MultiByteToWideChar_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return 0;
}

/* RaiseException */
IGN_STUB uint32_t CCALL RaiseException_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

/* ReleaseDC */
IGN_STUB uint32_t CCALL ReleaseDC_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* RtlUnwind */
IGN_STUB uint32_t CCALL RtlUnwind_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

/* SendDlgItemMessageA */
IGN_STUB uint32_t CCALL SendDlgItemMessageA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4;
    return 0;
}

/* SetEndOfFile */
IGN_STUB uint32_t CCALL SetEndOfFile_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* SetEnvironmentVariableA */
IGN_STUB uint32_t CCALL SetEnvironmentVariableA_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* SetHandleCount */
IGN_STUB uint32_t CCALL SetHandleCount_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* SetRect */
IGN_STUB uint32_t CCALL SetRect_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4;
    return 0;
}

/* SetStdHandle */
IGN_STUB uint32_t CCALL SetStdHandle_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* SetWindowLongA */
IGN_STUB uint32_t CCALL SetWindowLongA_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
    return 0;
}

/* SetWindowPos */
IGN_STUB uint32_t CCALL SetWindowPos_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    return 0;
}

/* SystemParametersInfoA */
IGN_STUB uint32_t CCALL SystemParametersInfoA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

/* TerminateProcess */
IGN_STUB uint32_t CCALL TerminateProcess_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* UnhandledExceptionFilter */
IGN_STUB uint32_t CCALL UnhandledExceptionFilter_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* VirtualAlloc */
IGN_STUB uint32_t CCALL VirtualAlloc_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

/* VirtualFree */
IGN_STUB uint32_t CCALL VirtualFree_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
    return 0;
}

/* WideCharToMultiByte */
IGN_STUB uint32_t CCALL WideCharToMultiByte_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5; (void)a6; (void)a7;
    return 0;
}

/* joyGetDevCapsA */
IGN_STUB uint32_t CCALL joyGetDevCapsA_c(uint32_t a0, uint32_t a1, uint32_t a2)
{
    (void)a0; (void)a1; (void)a2;
    return 0;
}

/* joyGetPosEx */
IGN_STUB uint32_t CCALL joyGetPosEx_c(uint32_t a0, uint32_t a1)
{
    (void)a0; (void)a1;
    return 0;
}

/* mciSendStringA */
void * CCALL mciSendStringA_c(void *a0, void *a1, uint32_t a2, void *a3)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return 0;
}

/* timeBeginPeriod */
IGN_STUB uint32_t CCALL timeBeginPeriod_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* timeEndPeriod */
IGN_STUB uint32_t CCALL timeEndPeriod_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* timeKillEvent */
IGN_STUB uint32_t CCALL timeKillEvent_c(uint32_t a0)
{
    (void)a0;
    return 0;
}

/* timeSetEvent */
IGN_STUB uint32_t CCALL timeSetEvent_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{
    (void)a0; (void)a1; (void)a2; (void)a3; (void)a4;
    return 0;
}

#ifdef __cplusplus
}
#endif