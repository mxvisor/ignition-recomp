
; 0x40A88C needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_40A88A,0x38,0x00 ; je     0x40a8b3
loc_40A88C,0x00,0x38 ; mov    eax,esi


; 0x4110C6 needs FL_ZERO across a region boundary
loc_41108F,0x08,0x00 ; jle    0x4110c6
loc_4110C6,0x00,0x08 ; jne    0x4113df


; 0x4111CF needs FL_ZERO across a region boundary
loc_411195,0x08,0x00 ; jle    0x4111cf
loc_4111CF,0x00,0x08 ; jne    0x4113df


; 0x411672 needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_41164D,0x38,0x00 ; jge    0x411672
loc_411672,0x00,0x38 ; jle    0x41169b


; 0x4117FD needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_411754,0x30,0x00 ; jle    0x4117fd
loc_4117FD,0x00,0x30 ; jge    0x411852


; 0x448A1A needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_4489E1,0x30,0x00 ; jle    0x448a1a
loc_448A1A,0x00,0x30 ; jge    0x448a56


; 0x448A80 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_448A68,0x30,0x00 ; jne    0x448a80
loc_448A80,0x00,0x30 ; jge    0x448a9d


; 0x448AF7 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_448AC0,0x30,0x00 ; jle    0x448af7
loc_448AF7,0x00,0x30 ; jge    0x448b38


; 0x448B3A needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_448AFB,0x30,0x00 ; jle    0x448b3a
loc_448B3A,0x00,0x30 ; jge    0x448b79


; 0x448B7B needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_448B3E,0x38,0x00 ; jge    0x448b7b
loc_448B7B,0x00,0x38 ; jle    0x448bb9


; 0x448BE5 needs FL_ZERO across a region boundary
loc_448BD1,0x08,0x00 ; jge    0x448be5
loc_448BE5,0x00,0x08 ; jne    0x448bfb


; 0x45377A needs FL_CARRY across a region boundary
loc_453785,0x01,0x00 ; jns    0x45377a
loc_45377A,0x00,0x01 ; mov    al,BYTE PTR [eax]


; 0x45591C needs FL_CARRY across a region boundary
loc_455964,0x01,0x00 ; jns    0x45591c
loc_45591C,0x00,0x01 ; adc    bl,dl


; 0x455970 needs FL_CARRY across a region boundary
loc_455982,0x01,0x00 ; jns    0x455970
loc_455970,0x00,0x01 ; adc    bl,dl


; 0x455A72 needs FL_CARRY across a region boundary
loc_455A5F,0x01,0x00 ; jns    0x455a36
loc_455A72,0x00,0x01 ; mov    al,BYTE PTR [ebx]


; 0x455A7E needs FL_CARRY across a region boundary
loc_455A7E,0x00,0x01 ; mov    ah,BYTE PTR [ebx]


; 0x45AE63 needs FL_ZERO across a region boundary
loc_45AE55,0x08,0x00 ; jge    0x45ae63
loc_45AE60,0x08,0x00 ; cmp    ebp,0x10
loc_45AE63,0x00,0x08 ; jne    0x45ae8f


; 0x45AE71 needs FL_ZERO across a region boundary
loc_45AE45,0x08,0x00 ; jge    0x45ae71
loc_45AE6E,0x08,0x00 ; cmp    ebx,0x40
loc_45AE71,0x00,0x08 ; jne    0x45aeba


; 0x45AE7F needs FL_ZERO across a region boundary
loc_45AE32,0x08,0x00 ; jge    0x45ae7f
loc_45AE7C,0x08,0x00 ; cmp    edi,0x40
loc_45AE7F,0x00,0x08 ; jne    0x45af1a


; 0x45F859 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_45F7C2,0x30,0x00 ; jne    0x45f859
loc_45F859,0x00,0x30 ; jl     0x45f89e


; 0x460211 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_460161,0x30,0x00 ; jne    0x460211
loc_460211,0x00,0x30 ; jl     0x4602ec


; 0x460D83 needs FL_ZERO across a region boundary
loc_460D91,0x08,0x00 ; jge    0x460d83
loc_460D83,0x00,0x08 ; je     0x460da0


; 0x460ECA needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_460DF2,0x30,0x00 ; jne    0x460eca
loc_460ECA,0x00,0x30 ; jl     0x460f7c


; 0x4612FD needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_4612E8,0x30,0x00 ; jne    0x4612fd
loc_4612FD,0x00,0x30 ; jl     0x46133f


; 0x461431 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_461372,0x30,0x00 ; jne    0x461431
loc_461431,0x00,0x30 ; jl     0x4614a2


; 0x462C3D needs FL_CARRY across a region boundary
loc_462C21,0x01,0x00 ; jne    0x462c3d
loc_462C2D,0x01,0x00 ; jne    0x462c3d
loc_462C3D,0x00,0x01 ; sbb    eax,eax


; 0x462FED needs FL_CARRY across a region boundary
loc_462FD1,0x01,0x00 ; jne    0x462fed
loc_462FDD,0x01,0x00 ; jne    0x462fed
loc_462FED,0x00,0x01 ; sbb    eax,eax


; 0x4638E0 needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_4638FC,0x38,0x00 ; jne    0x4638e0
loc_4638E0,0x00,0x38 ; mov    eax,DWORD PTR [ecx+esi*8]


; 0x4685B3 needs FL_ZERO across a region boundary
loc_4685A3,0x08,0x00 ; jle    0x4685b3
loc_4685B3,0x00,0x08 ; je     0x468648


; 0x468687 needs FL_CARRY across a region boundary
loc_46866B,0x01,0x00 ; jne    0x468687
loc_468677,0x01,0x00 ; jne    0x468687
loc_468687,0x00,0x01 ; sbb    ecx,ecx


; 0x46C937 needs FL_ZERO across a region boundary
loc_46C5DC,0x08,0x00 ; jge    0x46c937
loc_46C937,0x00,0x08 ; jne    0x46c943


; 0x473100 needs FL_CARRY across a region boundary
loc_4730D1,0x01,0x00 ; jl     0x473100
loc_473100,0x00,0x01 ; jb     0x473110


; 0x4738E3 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_47387C,0x30,0x00 ; jle    0x4738e3
loc_4738E3,0x00,0x30 ; jge    0x473920


; 0x40313C needs FL_ZERO across a region boundary
loc_403129,0x08,0x00 ; jge    0x40313c
loc_40313C,0x00,0x08 ; jne    0x403150


; 0x40D4B1 needs FL_ZERO across a region boundary
loc_40D493,0x08,0x00 ; jle    0x40d4b1
loc_40D4B1,0x00,0x08 ; jne    0x40d5b4


; 0x40D6A0 needs FL_ZERO across a region boundary
loc_40D683,0x08,0x00 ; jle    0x40d6a0
loc_40D6A0,0x00,0x08 ; jne    0x40d78e


; 0x4277B3 needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_42774F,0x38,0x00 ; jne    0x4277b3
loc_4277B3,0x00,0x38 ; jle    0x4277bb


; 0x43C0A6 needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_43C09C,0x38,0x00 ; jne    0x43c0a6
loc_43C0A6,0x00,0x38 ; jle    0x43c34d


; 0x43C11D needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_43C0E5,0x38,0x00 ; jne    0x43c11d
loc_43C11D,0x00,0x38 ; jle    0x43c34d


; 0x43C2AA needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_43C272,0x30,0x00 ; jne    0x43c2aa
loc_43C2AA,0x00,0x30 ; jge    0x43c34d


; 0x43F2EA needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_43F2BC,0x38,0x00 ; jne    0x43f2ea
loc_43F2EA,0x00,0x38 ; jle    0x43f328


; 0x43F368 needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_43F339,0x38,0x00 ; jne    0x43f368
loc_43F368,0x00,0x38 ; jle    0x43f3a7


; 0x43FA85 needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_43F9A1,0x38,0x00 ; jne    0x43fa85
loc_43FA85,0x00,0x38 ; jg     0x43fa9e


; 0x44153E needs FL_ZERO across a region boundary
loc_44152B,0x08,0x00 ; jle    0x44153e
loc_44153E,0x00,0x08 ; jne    0x44154c


; 0x4417CB needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_441799,0x30,0x00 ; jle    0x4417cb
loc_4417CB,0x00,0x30 ; jge    0x4417fe


; 0x441B2B needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_441B0E,0x30,0x00 ; jg     0x441b2b
loc_441B2B,0x00,0x30 ; jl     0x441b4a


; 0x441B8C needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_441B6F,0x30,0x00 ; jg     0x441b8c
loc_441B8C,0x00,0x30 ; jl     0x441bab


; 0x441EEE needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_441ED1,0x30,0x00 ; jg     0x441eee
loc_441EEE,0x00,0x30 ; jl     0x441f0d


; 0x456285 needs FL_CARRY | FL_PARITY | FL_ADJUST | FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_45627E,0x3F,0x00 ; jne    0x456285
loc_456285,0x00,0x3F ; mov    edi,0x4ba6d4


; 0x458352 needs FL_CARRY across a region boundary
loc_458336,0x01,0x00 ; jne    0x458352
loc_458342,0x01,0x00 ; jne    0x458352
loc_458352,0x00,0x01 ; sbb    eax,eax


; 0x459048 needs FL_CARRY | FL_PARITY | FL_ADJUST | FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_459019,0x3F,0x00 ; jne    0x459048
loc_459048,0x00,0x3F ; lea    esi,[esp+0x1c]


; 0x459083 needs FL_CARRY | FL_PARITY | FL_ADJUST | FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_459058,0x3F,0x00 ; jne    0x459083
loc_459083,0x00,0x3F ; lea    esi,[esp+0x1c]


; 0x4590BE needs FL_CARRY | FL_PARITY | FL_ADJUST | FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_459093,0x3F,0x00 ; jne    0x4590be
loc_4590BE,0x00,0x3F ; lea    esi,[esp+0x1c]


; 0x45B375 needs FL_ZERO across a region boundary
loc_45B386,0x08,0x00 ; jle    0x45b375
loc_45B375,0x00,0x08 ; je     0x45b3d2


; 0x46B6EC needs FL_CARRY | FL_ZERO across a region boundary
loc_46B6B4,0x09,0x00 ; jae    0x46b6ec
loc_46B6EC,0x00,0x09 ; jbe    0x46b763


; 0x46B713 needs FL_ZERO across a region boundary
loc_46B704,0x08,0x00 ; jae    0x46b713
loc_46B713,0x00,0x08 ; jne    0x46b763


; 0x472B09 needs FL_CARRY across a region boundary
loc_472AED,0x01,0x00 ; jne    0x472b09
loc_472AF9,0x01,0x00 ; jne    0x472b09
loc_472B09,0x00,0x01 ; sbb    eax,eax
