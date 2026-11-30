/* The on-screen gamepad (see touchgamepad.c): the buttons sit in the black
 * bars beside the 4:3 picture.  The keys are the game's defaults (its controls
 * screen): the arrows steer and accelerate/brake and walk the menus, right
 * Shift boosts, / and . change gear, ' is the rear view; Enter picks, Esc goes
 * back, Y and N answer its questions.
 *
 * As the racing games of phones have it: the left thumb steers (left and right
 * at the bottom left), the right thumb drives (the pedals one over the other at
 * the right edge: accelerate, Up, on top, brake, Down, under it), the boost
 * beside the accelerator and the gears beside the brake, within the thumb's
 * reach; what a race seldom needs (the view, the menus' Enter and Esc, Y and N)
 * is farther, and the upper right corner is left to the frame rate. */

#define GP_NBUTTONS 12

static GPButton gp_buttons[GP_NBUTTONS] = {
    {0,0,0,0, SDLK_LEFT,   3, NULL,    GP_LIGHT,  -1},
    {0,0,0,0, SDLK_RIGHT,  4, NULL,    GP_LIGHT,  -1},
    {0,0,0,0, SDLK_UP,     0, "GAS",   GP_LIGHT,  -1},
    {0,0,0,0, SDLK_DOWN,   0, "BRAKE", GP_LIGHT,  -1},
    {0,0,0,0, SDLK_RSHIFT, 0, "BOOST", GP_RED,    -1},
    {0,0,0,0, SDLK_SLASH,  0, "GEAR+", GP_ORANGE, -1},
    {0,0,0,0, SDLK_PERIOD, 0, "GEAR-", GP_ORANGE, -1},
    {0,0,0,0, SDLK_QUOTE,  0, "VIEW",  GP_BLUE,   -1},
    {0,0,0,0, SDLK_ESCAPE, 0, "ESC",   GP_RED,    -1},
    {0,0,0,0, SDLK_RETURN, 0, "ENTER", GP_GREY,   -1},
    {0,0,0,0, SDLK_y,      0, "Y",     GP_GREY,   -1},
    {0,0,0,0, SDLK_n,      0, "N",     GP_GREY,   -1},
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
    int gap, m, small, big, bigh, x, y, yg;

    if (S < H / 9) S = H / 9;
    if (S > H / 5) S = H / 5;
    gap = S / 8;
    m = S / 4;
    small = S * 2 / 3;
    /* the pedals and the steering: as wide as the bar holds two, and taller */
    big = (bar - 2 * m - gap) / 2;
    if (big < S) big = S;
    if (big > S * 2) big = S * 2;
    bigh = S * 3 / 2;

    /* the left thumb: steering at the bottom left */
    y = H - m - bigh;
    gp_place(0, m, y, big, bigh);
    gp_place(1, m + big + gap, y, big, bigh);

    /* the right thumb: the pedals at the right edge, the accelerator over
     * the brake */
    x = W - m - big;
    yg = y - gap - bigh;
    gp_place(3, x, y, big, bigh);
    gp_place(2, x, yg, big, bigh);

    /* beside them: the gears beside the brake, the boost beside the
     * accelerator, the view over it */
    x -= gap + big;
    gp_place(6, x, y + bigh - small, big, small);
    gp_place(5, x, y, big, small);
    gp_place(4, x, yg + bigh - S, big, S);
    gp_place(7, x, yg + bigh - S - gap - small, big, small);

    /* the upper left corner, away from the thumbs: the menus' Esc and Enter,
     * the answers under them */
    gp_place(8, m, m, big, small);
    gp_place(9, m + big + gap, m, big, small);
    gp_place(10, m, m + small + gap, big, small);
    gp_place(11, m + big + gap, m + small + gap, big, small);
}
