; the CRT's argument loader (0x4624A5, called by sin, cos, tan, sqrt, ...) hands its caller
; the zero flag: ZF=0 for a finite argument, ZF=1 for an infinity or a NaN, and the caller's
; "je" takes the special path on it. The cmp and the test have to leave it in the flags.
loc_4624B2,0x08,0x00 ; jz     0x4624b7 (after cmp eax,0x7ff00000)
loc_4624E4,0x08,0x00 ; mov    eax,[edx+0x4] (after test eax,0x0)

; Region starts that read flags SRW cannot ask for from a predecessor (the region is entered through
; a jump table, or the flags come from a callee): <addr>,<to_set>,<to_clear>, the start reads them.
loc_45F7A4,0x00,0x8
loc_45FA04,0x00,0x8
loc_45FAB4,0x00,0x8
loc_45FDE4,0x00,0x8
loc_45FEB4,0x00,0x8
loc_45FF54,0x00,0x8
