; The end of a row in the texture mapper: "add ecx, ebp", then "jmp eax" through
; the table at 0x260BB0. The cases read the add's carry ("adc bl, dl"), and SR
; does not know where a jump through a register goes: the carry is computed
; before the jump, and taken as known at the case that reads it.
loc_82576,0x01,0x00
loc_8257E,0x00,0x01
