/* The on-screen gamepad (see touchgamepad.c): the buttons sit in the black
 * bars beside the 4:3 picture.  The arrows steer and accelerate/brake and walk
 * the menus, Enter picks, Esc goes back; Space and Ctrl are the race's own. */

#define GP_NBUTTONS 8

static GPButton gp_buttons[GP_NBUTTONS] = {
    {0,0,0,0, SDLK_UP,     1, NULL,   GP_LIGHT, -1},
    {0,0,0,0, SDLK_DOWN,   2, NULL,   GP_LIGHT, -1},
    {0,0,0,0, SDLK_LEFT,   3, NULL,   GP_LIGHT, -1},
    {0,0,0,0, SDLK_RIGHT,  4, NULL,   GP_LIGHT, -1},
    {0,0,0,0, SDLK_SPACE,  0, "SPC",  GP_BLUE,  -1},
    {0,0,0,0, SDLK_LCTRL,  0, "CTRL", GP_ORANGE, -1},
    {0,0,0,0, SDLK_RETURN, 0, "ENTER", GP_GREY, -1},
    {0,0,0,0, SDLK_ESCAPE, 0, "ESC",  GP_RED,   -1},
};

static void gp_place(int index, int x, int y, int w, int h)
{
    gp_buttons[index].x = x;
    gp_buttons[index].y = y;
    gp_buttons[index].w = w;
    gp_buttons[index].h = h;
}

static void gp_layout(int W, int H)
{
    int bar = (W > H * 4 / 3) ? (W - H * 4 / 3) / 2 : 0;
    int S = bar * 2 / 7;
    int gap, m, small, x, y;

    if (S < H / 7) S = H / 7;
    if (S > H / 5) S = H / 5;
    gap = S / 8;
    m = S / 4;
    small = S * 2 / 3;

    /* the D-pad at the bottom left */
    x = m;
    y = H - m - (3 * S + 2 * gap);
    gp_place(0, x + S + gap, y, S, S);
    gp_place(1, x + S + gap, y + 2 * (S + gap), S, S);
    gp_place(2, x, y + S + gap, S, S);
    gp_place(3, x + 2 * (S + gap), y + S + gap, S, S);

    /* the race's buttons at the bottom right, Enter above them */
    x = W - m - (2 * S + gap);
    y = H - m - S;
    gp_place(4, x, y, S, S);
    gp_place(5, x + S + gap, y, S, S);
    gp_place(6, x, y - gap - S, 2 * S + gap, S);

    /* Esc in the top corner, away from the thumbs */
    gp_place(7, W - m - S, m, S, small);
}
