; Region starts that read flags SRW cannot ask for from a predecessor (the region is entered through
; a jump table, or the flags come from a callee): <addr>,<to_set>,<to_clear>, the start reads them.
loc_455A72,0x00,0x1 ; mov al,BYTE PTR [ebx]: the table jump at 0x455A6A comes right after "add ecx,ebp"
