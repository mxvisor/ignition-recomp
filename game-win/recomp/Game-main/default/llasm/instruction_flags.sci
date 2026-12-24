; The end of a row in the texture mapper: "add ecx, ebp", then "jmp eax" through
; the table at 0x63B530. The cases read the add's carry ("adc bl, dl"), and SR
; does not know where a jump through a register goes: the carry is computed
; before the jump, and taken as known at the case that reads it.
loc_455A6A,0x01,0x00
loc_455A72,0x00,0x01
