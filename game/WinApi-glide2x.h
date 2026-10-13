/*
 *  Glide2x import stubs for ign_3dfx.exe. Link-correct no-ops; override
 *  per function when runtime testing demands a real implementation.
 *
 *  Copyright (C) 2026 mxvisor
 */

#if !defined(_WINAPI_GLIDE2X_H_INCLUDED_)
#define _WINAPI_GLIDE2X_H_INCLUDED_

#include "platform.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint32_t CCALL guTexMemReset_c(void);
uint32_t CCALL guTexDownloadMipMap_c(uint32_t a0, uint32_t a1, uint32_t a2);
uint32_t CCALL guTexAllocateMemory_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11, uint32_t a12, uint32_t a13, uint32_t a14);
uint32_t CCALL grSstVRetraceOn_c(void);
uint32_t CCALL grBufferClear_c(uint32_t a0, uint32_t a1, uint32_t a2);
uint32_t CCALL grLfbUnlock_c(uint32_t a0, uint32_t a1);
uint32_t CCALL grConstantColorValue_c(uint32_t a0);
uint32_t CCALL guColorCombineFunction_c(uint32_t a0);
uint32_t CCALL grAlphaBlendFunction_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);
uint32_t CCALL guAlphaSource_c(uint32_t a0);
uint32_t CCALL grAADrawLine_c(uint32_t a0, uint32_t a1);
uint32_t CCALL guDrawTriangleWithClip_c(uint32_t a0, uint32_t a1, uint32_t a2);
uint32_t CCALL guTexCombineFunction_c(uint32_t a0, uint32_t a1);
uint32_t CCALL guTexSource_c(uint32_t a0);
uint32_t CCALL grChromakeyValue_c(uint32_t a0);
uint32_t CCALL grChromakeyMode_c(uint32_t a0);
uint32_t CCALL grCullMode_c(uint32_t a0);
uint32_t CCALL grDepthBufferFunction_c(uint32_t a0);
uint32_t CCALL grDepthMask_c(uint32_t a0);
uint32_t CCALL grDepthBufferMode_c(uint32_t a0);
uint32_t CCALL grRenderBuffer_c(uint32_t a0);
uint32_t CCALL grGlideShutdown_c(void);
uint32_t CCALL grSstWinOpen_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6);
uint32_t CCALL grSstSelect_c(uint32_t a0);
uint32_t CCALL grSstQueryHardware_c(uint32_t a0);
uint32_t CCALL grGlideInit_c(void);
uint32_t CCALL grSstWinClose_c(void);
uint32_t CCALL grSstIdle_c(void);
uint32_t CCALL grTexDownloadTable_c(uint32_t a0, uint32_t a1, uint32_t a2);
uint32_t CCALL grLfbLock_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5);
uint32_t CCALL grBufferSwap_c(uint32_t a0);
uint32_t CCALL grGlideSetState_c(uint32_t a0);
uint32_t CCALL grGlideGetState_c(uint32_t a0);
uint32_t CCALL grClipWindow_c(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);
uint32_t CCALL grAADrawPoint_c(uint32_t a0);

#ifdef __cplusplus
}
#endif

#endif /* _WINAPI_GLIDE2X_H_INCLUDED_ */
