/* Keyboard and mouse. The Windows program finds the block below in the running game and writes keys, mouse movement and wheel into it (app/hands.h);
   the mod answers with "want": 1 = catch the mouse. Without the program nothing is ever written there and only the controller counts, as on a console. Included by debugcam.c. */
typedef struct { char mark[16]; u32 self, frame, want, rest; u32 dx, dy, wheel; u8 held[32], queue[64]; u32 queued, beat; } Hands; /* the layout is also in app/hands.h: change both and the number in the mark */
volatile Hands hands = {"BUG CAM HANDS 1"};
enum { H_LEFT = 1, H_RIGHT = 2, H_MIDDLE = 4, H_BACK = 8, H_ENTER = 13, H_SHIFT = 16, H_CTRL = 17, H_SPACE = 32, H_HOME = 36, H_AL, H_AU, H_AR, H_AD, H_DEL = 46 }; /* Windows key numbers; letters and digits are their own */
s32 byKeys, control; f32 curX = 320, curY = 240; /* keyboard and mouse in use now; the setting: 0 automatic, 1 keyboard and mouse, 2 controller */
static u8 tapped[32]; static s32 moveX, moveY, turned, handsThere, overRow; static Pad ownPad; static Axes ownAxes; extern s32 playing;
static struct { s16 x0, x1, y, b; } hot[24]; static struct { s16 y, kind; } rows_[20]; static s32 hots, rowsN; /* what the menu drew in the last frame: hints and rows that can be clicked */

static s32 down(s32 k) { return hands.held[k >> 3] >> (k & 7) & 1; }
static s32 tap(s32 k) { return tapped[k >> 3] >> (k & 7) & 1; }
static Pad *pad(void) { return byKeys ? &ownPad : &lbl_1_bss_9F8[0]; }
static Axes *axes(void) { return byKeys ? &ownAxes : &lbl_1_bss_A48[0].held; }
static s32 meant(s32 k) { return k == H_LEFT || k == H_RIGHT || k == H_MIDDLE || k == H_BACK || k == H_ENTER || (k >= H_SPACE && k <= H_AD) || k == H_DEL || (k >= '0' && k <= '9') || (k >= 'A' && k <= 'Z'); }
static s32 under(s32 x0, s32 x1, s32 y) { return curX >= x0 && curX <= x1 && curY >= y - 11 && curY <= y + 11; }
static void hotAdd(f32 x0, f32 x1, f32 y, s32 b) { if (b && hots < (s32)N(hot)) { hot[hots].x0 = (s16)(s32)x0; hot[hots].x1 = (s16)(s32)x1; hot[hots].y = (s16)(s32)y; hot[hots++].b = (s16)b; } }
static void handsStep(s32 pointing) { /* once a frame, before anything looks at the controller. pointing: a menu is open */
    static u32 beatWas, seen, x, y, w; static s32 quiet = 999, still, live, arrow, pageWas, byMouse, drag, dragged, dragFrom; static f32 dragX; s32 i, any = 0, b = 0, h = 0; Pad *p = &lbl_1_bss_9F8[0]; Axes *a = &lbl_1_bss_A48[0].held;
    hands.self = (u32)&hands; hands.frame++; overRow = -1; moveX = moveY = 0; for (i = 0; i < 32; i++) tapped[i] = 0;
    if (hands.beat != beatWas) { beatWas = hands.beat; if (quiet >= 120) { seen = hands.queued; x = hands.dx; y = hands.dy; w = hands.wheel; } quiet = 0; } else if (quiet < 999) quiet++;
    handsThere = quiet < 120;
    if (handsThere) {
        u32 q = hands.queued, nx = hands.dx, ny = hands.dy, nw = hands.wheel; s32 on = 0;
        moveX = (s32)(nx - x); moveY = (s32)(ny - y); turned = (s32)(nw - w); x = nx; y = ny; w = nw;
        if (q - seen > 64) seen = q - 64;
        for (; seen != q; seen++) { u8 k = hands.queue[seen & 63]; tapped[k >> 3] |= 1 << (k & 7); any |= meant(k); }
        for (i = 1; i < 32; i++) on |= hands.held[i];
        if (on) still = 0; else if (still < 99) still++;
    } else turned = 0;
    if (control == 2 && tap('M')) { control = 0; if (pointing) tapped['M' >> 3] &= ~(1 << ('M' & 7)); } /* the way back without a controller */
    if (!handsThere || control == 2) byKeys = 0;
    else if (control == 1) byKeys = 1;
    else if (any) { if (!byKeys) tapped[0] &= ~0x16; byKeys = 1; live = 0; } /* the click that catches the mouse does nothing else */
    else if (byKeys && still > 10 && (p->held.buttons || a->stickX > 40 || a->stickX < -40 || a->stickY > 40 || a->stickY < -40 || a->substickX > 40 || a->substickX < -40 || a->substickY > 40 || a->substickY < -40)) { if (++live >= 4) byKeys = live = 0; } /* not while a key is down: Dolphin may have the same key as a controller button */
    else live = 0;
    hands.want = byKeys;
    if (byKeys) {
        if (pointing) { curX = clamp(curX + moveX * 0.5f, 0, 639); curY = clamp(curY + moveY * 0.5f, 0, 479); }
        if (tap(H_AL)) b |= LEFT; if (tap(H_AR)) b |= RIGHT; if (tap(H_AU)) b |= UP; if (tap(H_AD)) b |= DOWN;
        if (tap(H_ENTER) || (playing && (tap(H_LEFT) || tap(H_SPACE)))) b |= A; if (tap(H_BACK) || tap(H_RIGHT)) b |= B; if (tap('X')) b |= X; if (tap('Y') && !down(H_CTRL)) b |= Y; if (tap('M') || tap(H_MIDDLE)) b |= START;
        h = (down(H_AL) ? LEFT : 0) | (down(H_AR) ? RIGHT : 0) | (down(H_AU) ? UP : 0) | (down(H_AD) ? DOWN : 0);
        if (pointing) {
            s32 click = tap(H_LEFT), hit = 0, fresh; if (h) byMouse = 0; if (click || moveX || moveY) byMouse = 1; fresh = byMouse && page != pageWas; if (page != pageWas) drag = 0; pageWas = page; /* a new page under a resting pointer */
            if (click) for (i = 0; i < hots; i++) if (under(hot[i].x0, hot[i].x1, hot[i].y)) { b |= hot[i].b; hit = 1; break; }
            if (drag) { /* a value is held: pulling it left or right changes it, letting go at once is one step */
                overRow = drag - 1; dragX = clamp(dragX + moveX * 0.5f, -90, 90);
                if (dragX >= 14) { b |= RIGHT; dragX -= 14; dragged = 1; } else if (dragX <= -14) { b |= LEFT; dragX += 14; dragged = 1; }
                if (!down(H_LEFT)) { if (!dragged) b |= dragFrom; drag = 0; }
            } else if (!hit && (click || moveX || moveY || turned || fresh)) for (i = 0; i < rowsN; i++) if (under(52, 588, rows_[i].y)) {
                overRow = i;
                if (rows_[i].kind == 1) { if (click && curX > 300) { dragFrom = curX < 329 ? LEFT : RIGHT; if (down(H_LEFT)) { drag = i + 1; dragged = 0; dragX = 0; } else b |= dragFrom; } else if (click && page == 5 && i < 2) b |= A; /* a click on the name of the two replay lines opens the one shown */ if (turned) b |= turned > 0 ? RIGHT : LEFT; } /* V_LIST: the arrows, or the wheel */
                else if (click) b |= A;
                break;
            }
        }
        else drag = 0;
        arrow = h && !(b & h) ? arrow + 1 : 0;
        ownPad.pressed.buttons = b; ownPad.repeat.buttons = b | (arrow > 20 && arrow % 5 == 0 ? h : 0); ownPad.held.buttons = b | h | (down('Z') && !down(H_CTRL) ? Z : 0);
    }
    hots = rowsN = 0;
}
