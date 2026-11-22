loc_41115B,5,;the frame decoder of the animation player lives in the data section|call ign_cdp_decode $
loc_43D356,5,;the widescreen mod (IGN-wide.c): the width of the race's screen|call ign_race_width|mov edi, tmp0
loc_4554D0,6,;the widescreen mod: Glide's screen as wide as the game's|call ign_screen_mode $|load tmp1, loc_4F6430, 4|tcall tmp1|endp|proc loc_4554D0_unused
loc_437794,7,;the widescreen mod: the iris's columns past its rows of 800 are the last ones|load eax, loc_53A2BC, 4|mov tmp1, edx|mov tmp2, eax|call ign_iris_column tmp1, tmp2|mov edx, tmp0
loc_459A26,31,;the widescreen mod: the 8-bit layer into the LFB for any width (not only of 160s)|call ign_blit8 $|tcall loc_459B35|endp|proc loc_459A26_unused
loc_4122D7,10,;the widescreen mod: the width of the main menu's screen|call ign_menu_width|store tmp0, loc_48FBC8, 4
loc_4128A0,10,;the widescreen mod: the width of the main menu's screen|call ign_menu_width|store tmp0, loc_48FBC8, 4
loc_4132A1,10,;the widescreen mod: the width of the main menu's screen|call ign_menu_width|store tmp0, loc_48FBC8, 4
loc_405DBD,6,;the widescreen mod: the width of the front end's screen (its table loc_46F7D8 keeps 640)|call ign_front_width|store tmp0, loc_48FBC8, 4
loc_405DD9,7,;the widescreen mod: the centre of the front end's camera, from its width|call ign_front_width|mov eax, tmp0
loc_40EE7D,7,;the widescreen mod: the centre of the front end's camera, from its width|call ign_front_width|mov eax, tmp0
loc_409C13,7,;the widescreen mod: the front end's clip window, as wide as its screen|call ign_front_width|mov ecx, tmp0
loc_4128F8,5,;the widescreen mod: the main menu's 8-bit layer stays 640 wide (after a wider race)|call ign_menu_layer|mov eax, tmp0
loc_409DAF,6,;the widescreen mod: the front end's recorded 3D (640 x 400) in the middle of a wider screen (its sides black)|call ign_front_frame|store tmp0, loc_48A024, 4
loc_409DD6,6,;the widescreen mod: the left edge of the recorded 3D's clip window|call ign_front_left|store tmp0, loc_48A030, 4
loc_409DE2,6,;the widescreen mod: the right edge of the recorded 3D's clip window|call ign_front_left|add tmp1, edx, tmp0|store tmp1, loc_48A038, 4
loc_406703,3,;the widescreen mod: a row of the front end's iris over the whole wider screen|load edx, loc_53A2BC, 4|load ecx, loc_493864, 4|call ign_menu_iris $|tcall loc_406735|endp|proc loc_406703_unused
loc_409C3A,6,;the widescreen mod: the cars of the car select at their places of 640, in the middle of a wider screen (its sides black)|call ign_front_frame|add tmp1, edx, tmp0|store tmp1, loc_48A024, 4
loc_41D7F7,5,;the widescreen mod: a size chosen during a race, at once (then what the keys of the size of the view do)|call ign_race_sync|ctcallnz tmp0, loc_41D84B|tcall loc_41D7F7_keys|endp|proc loc_41D7F7_keys|mov esi, 0xd
