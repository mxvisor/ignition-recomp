loc_45722C,0x1,0x1
loc_457292,0x1,0x1
loc_4572F8,0x1,0x1
loc_45735B,0x1,0x1
loc_4590B8,0x8,0x8
loc_4590CC,0x8,0x8
loc_4590EA,0x8,0x8
loc_459669,0x8,0x8
loc_45F7AD,0x8,0x8
loc_45FA0D,0x8,0x8
loc_45FABD,0x8,0x8
loc_45FDED,0x8,0x8
loc_45FE33,0x9,0x9
loc_45FEBD,0x8,0x8
loc_45FF5D,0x8,0x8
loc_460051,0x8,0x8
loc_463D20,0x1,0x1
loc_463F6D,0x1,0x1
loc_463F8F,0x8,0x8
loc_4693A3,0x1,0x1
loc_45C439,0x30,0x30
loc_45920C,0x100001FF,0x100001FF


; 0x40535E needs FL_ZERO across a region boundary
loc_405350,0x08,0x00 ; jge    0x40535e
loc_405358,0x08,0x00 ; cmp    DWORD PTR ds:0x493700,ebx
loc_40535E,0x00,0x08 ; jne    0x405372


; 0x42443A needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_4243D6,0x38,0x00 ; jne    0x42443a
loc_424434,0x38,0x00 ; cmp    DWORD PTR ds:0x600660,esi
loc_42443A,0x00,0x38 ; jle    0x424442


; 0x438EF9 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_438EB7,0x30,0x00 ; jle    0x438ef9
loc_438EF7,0x30,0x00 ; cmp    esi,ebp
loc_438EF9,0x00,0x30 ; jl     0x438f56


; 0x43AC79 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_43AC3D,0x30,0x00 ; jle    0x43ac79
loc_43AC77,0x30,0x00 ; cmp    edi,ebx
loc_43AC79,0x00,0x30 ; jl     0x43acc5


; 0x43B3D6 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_43B3CC,0x30,0x00 ; jne    0x43b3d6
loc_43B3D0,0x30,0x00 ; cmp    eax,DWORD PTR ds:0x600650
loc_43B3D6,0x00,0x30 ; jge    0x43b671


; 0x43B445 needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_43B409,0x38,0x00 ; jne    0x43b445
loc_43B445,0x00,0x38 ; jle    0x43b671


; 0x43B5CA needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_43B596,0x30,0x00 ; jne    0x43b5ca
loc_43B5CA,0x00,0x30 ; jge    0x43b671


; 0x43E44C needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_43E416,0x38,0x00 ; jne    0x43e44c
loc_43E44C,0x00,0x38 ; jle    0x43e497


; 0x43E4D7 needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_43E4A1,0x38,0x00 ; jne    0x43e4d7
loc_43E4D7,0x00,0x38 ; jle    0x43e522


; 0x43EB79 needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_43EAD2,0x38,0x00 ; jne    0x43eb79
loc_43EB77,0x38,0x00 ; cmp    ecx,edx
loc_43EB79,0x00,0x38 ; jg     0x43eb93


; 0x4407C2 needs FL_ZERO across a region boundary
loc_4407B8,0x08,0x00 ; jle    0x4407c2
loc_4407C0,0x08,0x00 ; test   eax,eax
loc_4407C2,0x00,0x08 ; jne    0x4407ca


; 0x440A41 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_440A0F,0x30,0x00 ; jle    0x440a41
loc_440A3D,0x30,0x00 ; cmp    dx,0x32
loc_440A41,0x00,0x30 ; jge    0x440a73


; 0x44647B needs FL_ZERO across a region boundary
loc_4464E5,0x08,0x00 ; jle    0x44647b
loc_446479,0x08,0x00 ; cmp    edi,eax
loc_44647B,0x00,0x08 ; jne    0x446499


; 0x447022 needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_446FFF,0x38,0x00 ; jge    0x447022
loc_44701F,0x38,0x00 ; test   ax,ax
loc_447022,0x00,0x38 ; mov    ecx,DWORD PTR ds:0x49f380


; 0x4470FE needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_4470F2,0x30,0x00 ; jle    0x4470fe
loc_4470FE,0x00,0x30 ; mov    edx,DWORD PTR ds:0x49f380


; 0x4489A5 needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_448998,0x38,0x00 ; jge    0x4489a5
loc_4489A5,0x00,0x38 ; jle    0x4489b0


; 0x448E6D needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_448E60,0x38,0x00 ; jge    0x448e6d
loc_448E6D,0x00,0x38 ; jle    0x448e78


; 0x44B94C needs FL_ZERO across a region boundary
loc_44B8E4,0x38,0x00 ; jge    0x44b94c
loc_44B94A,0x38,0x00 ; cmp    edi,esi
loc_44B94C,0x30,0x38 ; jne    0x44b962


; 0x44B962 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_44B962,0x00,0x30 ; jge    0x44b98c


; 0x44BA15 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_44B9BC,0x30,0x00 ; jle    0x44ba15
loc_44BA13,0x30,0x00 ; cmp    ebx,esi
loc_44BA15,0x00,0x30 ; jge    0x44ba7c


; 0x44BA7E needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_44BA19,0x30,0x00 ; jle    0x44ba7e
loc_44BA7C,0x30,0x00 ; cmp    ebp,esi
loc_44BA7E,0x00,0x30 ; jge    0x44bade


; 0x44BAE0 needs FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_44BA82,0x38,0x00 ; jge    0x44bae0
loc_44BADE,0x38,0x00 ; cmp    ebx,esi
loc_44BAE0,0x00,0x38 ; jle    0x44bb46


; 0x44BB48 needs FL_ZERO across a region boundary
loc_44BAE4,0x08,0x00 ; jge    0x44bb48
loc_44BB46,0x08,0x00 ; cmp    ebp,esi
loc_44BB48,0x00,0x08 ; jne    0x44bb81


; 0x44BB83 needs FL_ZERO across a region boundary
loc_44BB67,0x08,0x00 ; jge    0x44bb83
loc_44BB81,0x08,0x00 ; cmp    ebx,esi
loc_44BB83,0x00,0x08 ; jne    0x44bbbd


; 0x454314 needs FL_CARRY across a region boundary
loc_4542F6,0x01,0x00 ; jne    0x454314
loc_454304,0x01,0x00 ; jne    0x454314
loc_454314,0x00,0x01 ; sbb    eax,eax


; 0x4566CC needs FL_CARRY across a region boundary
loc_4566AC,0x01,0x00 ; jne    0x4566cc
loc_4566BC,0x01,0x00 ; jne    0x4566cc
loc_4566CC,0x00,0x01 ; sbb    eax,eax


; 0x463197 needs FL_ZERO across a region boundary
loc_46318B,0x08,0x00 ; jge    0x463197
loc_463197,0x00,0x08 ; jne    0x4631a6


; 0x469EF6 needs FL_ZERO across a region boundary
loc_469EAF,0x08,0x00 ; jmp    0x469ef6
loc_469EF3,0x08,0x00 ; cmp    bl,0x30
loc_469EF6,0x00,0x08 ; je     0x469f04


; 0x46A768 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_46A6DD,0x30,0x00 ; jle    0x46a768
loc_46A768,0x00,0x30 ; jge    0x46a7a9


; 0x45722C needs FL_CARRY across a region boundary
loc_45720C,0x01,0x00 ; jne    0x45722c


; 0x45722C needs FL_CARRY across a region boundary
loc_45721C,0x01,0x00 ; jne    0x45722c


; 0x457292 needs FL_CARRY across a region boundary
loc_457272,0x01,0x00 ; jne    0x457292


; 0x457292 needs FL_CARRY across a region boundary
loc_457282,0x01,0x00 ; jne    0x457292


; 0x4572F8 needs FL_CARRY across a region boundary
loc_4572D8,0x01,0x00 ; jne    0x4572f8


; 0x4572F8 needs FL_CARRY across a region boundary
loc_4572E8,0x01,0x00 ; jne    0x4572f8


; 0x45735B needs FL_CARRY across a region boundary
loc_45733B,0x01,0x00 ; jne    0x45735b


; 0x45735B needs FL_CARRY across a region boundary
loc_45734B,0x01,0x00 ; jne    0x45735b


; 0x4590B8 needs FL_ZERO across a region boundary
loc_4590AA,0x08,0x00 ; jge    0x4590b8


; 0x4590B8 needs FL_ZERO across a region boundary
loc_4590B5,0x08,0x00 ; cmp    esi,0x10


; 0x4590CC needs FL_ZERO across a region boundary
loc_459099,0x08,0x00 ; jge    0x4590cc


; 0x4590CC needs FL_ZERO across a region boundary
loc_4590C9,0x08,0x00 ; cmp    ebx,0x40


; 0x4590EA needs FL_ZERO across a region boundary
loc_459088,0x08,0x00 ; jge    0x4590ea


; 0x4590EA needs FL_ZERO across a region boundary
loc_4590E7,0x08,0x00 ; cmp    edi,0x40


; 0x45920C needs FL_CARRY | FL_PARITY | FL_ADJUST | FL_ZERO | FL_SIGN | FL_OVERFLOW across a region boundary
loc_45920A,0x100001FF,0x00 ; je     0x45922a


; 0x459669 needs FL_ZERO across a region boundary
loc_45967A,0x08,0x00 ; jle    0x459669


; 0x459669 needs FL_ZERO across a region boundary
loc_459663,0x08,0x00 ; cmp    ecx,0x4f93a0


; 0x45C439 needs FL_SIGN | FL_OVERFLOW across a region boundary
loc_45C372,0x30,0x00 ; jne    0x45c439


; 0x45FE33 needs FL_CARRY | FL_ZERO across a region boundary
loc_45FE06,0x09,0x00 ; jae    0x45fe33


; 0x463D20 needs FL_CARRY across a region boundary
loc_463D10,0x01,0x00 ; jae    0x463d20


; 0x463D20 needs FL_CARRY across a region boundary
loc_463D1E,0x01,0x00 ; cmp    ecx,eax


; 0x463F6D needs FL_CARRY across a region boundary
loc_463F50,0x01,0x00 ; jbe    0x463f6d


; 0x463F8F needs FL_ZERO across a region boundary
loc_463F81,0x08,0x00 ; jae    0x463f8f


; 0x463F8F needs FL_ZERO across a region boundary
loc_463F8D,0x08,0x00 ; cmp    edx,ecx


; 0x4693A3 needs FL_CARRY across a region boundary
loc_469385,0x01,0x00 ; jne    0x4693a3


; 0x4693A3 needs FL_CARRY across a region boundary
loc_469393,0x01,0x00 ; jne    0x4693a3


; the CRT's argument loader (0x4624A5, called by sin, cos, tan, sqrt, ...) hands its caller
; the zero flag: ZF=0 for a finite argument, ZF=1 for an infinity or a NaN, and the caller's
; "je" takes the special path on it. The cmp and the test have to leave it in the flags.
loc_4624B2,0x08,0x00 ; jz     0x4624b7 (after cmp eax,0x7ff00000)
loc_4624E4,0x08,0x00 ; mov    eax,[edx+0x4] (after test eax,0x0)
