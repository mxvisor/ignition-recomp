/*
 *  Ignition Win32 import shim - generated from the original IGN_WIN.EXE
 *  import table. Generated: 2026-10-11
 */

#if !defined(_WINAPI_IGN_H_INCLUDED_)
#define _WINAPI_IGN_H_INCLUDED_

#include "platform.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint32_t CCALL ClientToScreen_c(uint32_t a0, uint32_t a1);
uint32_t CCALL CompareStringA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5);
uint32_t CCALL CompareStringW_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5);
uint32_t CCALL DialogBoxParamA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4);
uint32_t CCALL DirectInputCreateA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);
uint32_t CCALL DirectPlayCreate_c(uint32_t a0, uint32_t a1, uint32_t a2);
uint32_t CCALL DirectPlayEnumerateA_c(uint32_t a0, uint32_t a1);
uint32_t CCALL EnableWindow_c(uint32_t a0, uint32_t a1);
uint32_t CCALL EndDialog_c(uint32_t a0, uint32_t a1);
uint32_t CCALL GetClientRect_c(uint32_t a0, uint32_t a1);
uint32_t CCALL GetDC_c(uint32_t a0);
uint32_t CCALL GetDeviceCaps_c(uint32_t a0, uint32_t a1);
uint32_t CCALL GetDlgItem_c(uint32_t a0, uint32_t a1);
uint32_t CCALL GetDlgItemTextA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);
uint32_t CCALL GetMenu_c(uint32_t a0);
uint32_t CCALL GetWindowLongA_c(uint32_t a0, uint32_t a1);
uint32_t CCALL GetWindowRect_c(uint32_t a0, uint32_t a1);
uint32_t CCALL LCMapStringA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5);
uint32_t CCALL LCMapStringW_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5);
uint32_t CCALL MoveFileA_c(uint32_t a0, uint32_t a1);
uint32_t CCALL RaiseException_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);
uint32_t CCALL ReleaseDC_c(uint32_t a0, uint32_t a1);
uint32_t CCALL RtlUnwind_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);
uint32_t CCALL SendDlgItemMessageA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4);
uint32_t CCALL SetEnvironmentVariableA_c(uint32_t a0, uint32_t a1);
uint32_t CCALL SetRect_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4);
uint32_t CCALL SetWindowLongA_c(uint32_t a0, uint32_t a1, uint32_t a2);
uint32_t CCALL SetWindowPos_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6);
uint32_t CCALL SystemParametersInfoA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);
uint32_t CCALL TerminateProcess_c(uint32_t a0, uint32_t a1);
uint32_t CCALL joyGetDevCapsA_c(uint32_t a0, uint32_t a1, uint32_t a2);
uint32_t CCALL joyGetPosEx_c(uint32_t a0, uint32_t a1);
uint32_t CCALL mciSendStringA_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);
uint32_t CCALL timeBeginPeriod_c(uint32_t a0);
uint32_t CCALL timeEndPeriod_c(uint32_t a0);
uint32_t CCALL timeKillEvent_c(uint32_t a0);
uint32_t CCALL timeSetEvent_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4);

#ifdef __cplusplus
}
#endif

#endif
