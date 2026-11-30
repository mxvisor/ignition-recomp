loc_10010,1,;push edx|PUSH edx|mov tmp1, loc_E7068|store tmp1, ign_init_table, 4|call IGN_RunCrtInit|load tmp1, ign_mode_info_stand_in, 4|store tmp1, loc_260B60, 4|mov ebx, eax|mov ecx, edx

loc_6F48A,3,;dec edi, then skip the overlapped mov edi, ecx|sub ecx, edi, 1
loc_6F4BF,3,;dec edi, then skip the overlapped mov edi, ecx|sub ecx, edi, 1
loc_7EDD5,3,;dec edi, then skip the overlapped mov edi, ecx|sub ecx, edi, 1

loc_6F672,8,;o16 smsw [loc_38086]|mov tmp1, 0x0013|store16 tmp1, loc_38086, 2
loc_6F685,4,;sidt [esp]|mov tmp1, 0x07ff|store16 tmp1, esp, 4|load tmp2, Game_DosIdtBase, 4|add tmpadr, esp, 2|store tmp2, tmpadr, 2

loc_6F78C,3,;mov ecx, cr0|load ecx, Game_DosCr0, 4
loc_6F795,3,;mov cr0, ecx|store ecx, Game_DosCr0, 4
loc_6F85A,3,;mov ecx, cr0|load ecx, Game_DosCr0, 4
loc_6F86A,3,;mov cr0, ecx|store ecx, Game_DosCr0, 4

loc_6FD10,3,;lsl eax, eax|load eax, Game_DosDsLimit, 4
loc_6FF27,3,;lsl eax, eax|load eax, Game_DosDsLimit, 4

loc_82156,3,;mov eax, cr0|load eax, Game_DosCr0, 4
loc_8215D,3,;mov cr0, eax|store eax, Game_DosCr0, 4
loc_821BD,3,;mov eax, cr0|load eax, Game_DosCr0, 4
loc_821C2,3,;mov cr0, eax|store eax, Game_DosCr0, 4
loc_822B5,3,;lsl eax, eax|load eax, Game_DosDsLimit, 4
loc_5615E,6,;mov [loc_D8031], esi|load esi, ign_env_block, 4|store esi, loc_D8031, 1
loc_82BCF,6,;mov esi, [loc_E7058]|load esi, Game_DosEnviron, 4
loc_64497,3,;shl eax, 4|load eax, Game_DosMemLastBlock, 4
loc_79661,3,;shl eax, 4|load eax, Game_DosMemLastBlock, 4
loc_79C71,3,;shl eax, 4|load eax, Game_DosMemLastBlock, 4
loc_7A2C2,3,;shl eax, 4|load eax, Game_DosMemLastBlock, 4
loc_6F1F0,3,;shl eax, 4|load eax, Game_DosMemLastBlock, 4
loc_6F11E,3,;shl eax, 4|load eax, Game_DosMemLastBlock, 4
loc_55388,6,
loc_5538E,5,;the frame decoder of the animation player lives in the data object|call ign_cdp_decode $
loc_10060,1,;push edx: the start of a frame of the game (its main loop, loc_1004C: the menus and the race), limited and counted|PUSH edx|call IGN_FrameLimit
loc_797C8,5,;mov edx, loc_E67B8: the handler of the Sound Blaster's IRQ is code in the data object, which SR does not translate (SR-asm-calls.llasm)|mov edx, ign_sb_isr_1
loc_79DD9,5,;mov edx, loc_E67FC: as at 797c8|mov edx, ign_sb_isr_2
loc_7A429,5,;mov edx, loc_E6840: as at 797c8|mov edx, ign_sb_isr_3
