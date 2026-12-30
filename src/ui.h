/* The look of the menus: a list of shapes, collected while the texts are written and drawn below them, button pictures in the colours of the GameCube controller, and menu rows. Included by debugcam.c. */
#define FIFO (*(volatile union { f32 f; u32 w; } *)0xCC008000)
static void dot(f32 x, f32 y, f32 z, u32 c) { FIFO.f = x; FIFO.f = y; FIFO.f = z; FIFO.w = c; }
enum { S_BOX, S_DISC, S_TRI, S_LINE };
static struct { s16 kind, x, y, w, h; u32 c; } shape_[300]; s32 shapes;
static void shapeAdd(s32 kind, f32 x, f32 y, f32 w, f32 h, u32 c) { if (shapes >= (s32)N(shape_)) return; shape_[shapes].kind = kind; shape_[shapes].x = (s16)(s32)(x * 8); shape_[shapes].y = (s16)(s32)(y * 8); shape_[shapes].w = (s16)(s32)(w * 8); shape_[shapes].h = (s16)(s32)(h * 8); shape_[shapes++].c = c; }
static void box(f32 x, f32 y, f32 w, f32 h, u32 c) { shapeAdd(S_BOX, x, y, w, h, c); }
static void disc(f32 x, f32 y, f32 r, u32 c) { shapeAdd(S_DISC, x, y, r, 0, c); }
static void tri(f32 x, f32 y, f32 size, u32 c) { shapeAdd(S_TRI, x, y, size, 0, c); } /* points right, or left with a size below 0 */
static void stroke(f32 x, f32 y, f32 x2, f32 y2, u32 c) { shapeAdd(S_LINE, x, y, x2, y2, c); }
static void shapesDraw(void) {
    s32 i, k;
    if (!shapes) return;
    debug_draw_begin(); fn_800728A8(1, 4, 5, 0);
    for (i = 0; i < shapes; i++) {
        f32 x = shape_[i].x / 8.0f, y = shape_[i].y / 8.0f, w = shape_[i].w / 8.0f, h = shape_[i].h / 8.0f; u32 c = shape_[i].c;
        switch (shape_[i].kind) {
        case S_BOX: GXBegin(0x80, 0, 4); dot(x, y, 0, c); dot(x + w, y, 0, c); dot(x + w, y + h, 0, c); dot(x, y + h, 0, c); break;
        case S_DISC: GXBegin(0xA0, 0, 18); dot(x, y, 0, c); for (k = 0; k <= 16; k++) dot(x + w * fcos(k * PI / 8), y + w * fsin(k * PI / 8), 0, c); break;
        case S_TRI: GXBegin(0x90, 0, 3); dot(x, y - fabs_(w), 0, c); dot(x + w * 1.1f, y, 0, c); dot(x, y + fabs_(w), 0, c); break;
        case S_LINE: { f32 dx = w - x, dy = h - y, m = fabs_(dx) + fabs_(dy), px, py; if (m < 0.1f) break; if (fabs_(dx) > fabs_(dy) * 3) { px = 0; py = 1; } else { px = 1.2f; py = 0.6f; } GXBegin(0x80, 0, 4); dot(x - px, y - py, 0, c); dot(x + px, y + py, 0, c); dot(w + px, h + py, 0, c); dot(w - px, h - py, 0, c); break; }
        }
    }
    debug_draw_end();
}
static f32 wide(f32 size, const char *s) { fn_1_49410(); fn_1_494DC(5); fn_1_4955C(size, size); return fn_1_4B040(s); }

/* ---------- buttons ---------- */
enum { I_NONE, I_A, I_B, I_X, I_Y, I_Z, I_START, I_L, I_R, I_STICK, I_C, I_PAD, I_SIDE, I_UPDOWN };
#define CGREY 0xB4BCC8FF
static f32 icon(s32 k, f32 x, f32 y) { /* x: left edge, y: middle; gives back its width */
    static const Color W = {255, 255, 255, 0}, D = {20, 24, 34, 0};
    switch (k) {
    case I_A: disc(x + 9, y, 9, 0x1E9E62FF); text(x + 9, y, &W, 0.6f, 9, "A"); return 18;
    case I_B: disc(x + 8, y, 8, 0xD22D3CFF); text(x + 8, y, &W, 0.55f, 9, "B"); return 16;
    case I_X: case I_Y: disc(x + 8, y, 8, CGREY); text(x + 8, y, &D, 0.55f, 9, k == I_X ? "X" : "Y"); return 16;
    case I_Z: box(x, y - 7, 20, 14, 0x6A50D2FF); stroke(x + 5, y - 4, x + 15, y - 4, 0xFFFFFFFF); stroke(x + 14, y - 4, x + 6, y + 4, 0xFFFFFFFF); stroke(x + 5, y + 4, x + 15, y + 4, 0xFFFFFFFF); return 20; /* drawn: the font's Z looks like a 2 */
    case I_START: disc(x + 7, y, 7, CGREY); box(x + 7, y - 7, 34, 14, CGREY); disc(x + 41, y, 7, CGREY); text(x + 24, y, &D, 0.45f, 9, "START"); return 48;
    case I_L: case I_R: box(x, y - 7, 18, 14, CGREY); text(x + 9, y, &D, 0.55f, 9, k == I_L ? "L" : "R"); return 18;
    case I_STICK: disc(x + 9, y, 9, 0x6E7684FF); disc(x + 9, y, 6.5f, CGREY); disc(x + 9, y, 4, 0x8A93A2FF); return 18;
    case I_C: disc(x + 9, y, 9, 0xF0C31EFF); text(x + 9, y, &D, 0.55f, 9, "C"); return 18;
    case I_PAD: case I_SIDE: case I_UPDOWN: { u32 a = k == I_UPDOWN ? 0x6E7684FF : 0xFFFFFFFF, b = k == I_SIDE ? 0x6E7684FF : 0xFFFFFFFF; box(x, y - 3, 6, 6, a); box(x + 12, y - 3, 6, 6, a); box(x + 6, y - 9, 6, 6, b); box(x + 6, y + 3, 6, 6, b); box(x + 6, y - 3, 6, 6, 0x6E7684FF); return 18; }
    }
    return 0;
}
static f32 hint(f32 x, f32 y, s32 a, s32 b, const char *s) { /* one or two buttons and what they do; gives back where the next one starts */
    x += icon(a, x, y); if (b) { x += 3; x += icon(b, x, y); }
    text(x + 5, y - 5, &WHITE, 0.58f, 0, s); return x + 5 + wide(0.58f, s) + 15;
}

/* ---------- menu panels ---------- */
enum { V_SUB, V_LIST, V_SWITCH, V_DO, V_NONE };
static const Color GREEN = {120, 255, 150, 0}, RED = {255, 90, 80, 0};
s32 peek; /* Z held in a menu: only the chosen row, at the bottom, so the track can be seen */
static void panel(const char *name, s32 sub, f32 high) {
    if (peek) { box(50, 424, 540, 32, 0x000614C8); return; }
    box(50, 34, 540, high, 0x000614B4); box(50, 66, 540, 2, sub ? 0x78FF96FF : 0xFFBE1EFF);
    if (sub) { text(70, 46, &GREY, 0.7f, 0, "BUG CAM GX"); tri(76 + wide(0.7f, "BUG CAM GX"), 51, 5, 0x78FF96FF); text(92 + wide(0.7f, "BUG CAM GX"), 43, &GOLD, 0.95f, 0, name); }
    else text(70, 43, &GOLD, 1, 0, name);
}
static void row(f32 y, s32 on, s32 kind, const char *label, const char *s, s32 state) {
    f32 m, w;
    if (peek) { if (!on) return; y = 433; }
    m = y + 6.5f;
    if (on) { box(52, m - 10, 536, 20, kind == V_SUB ? 0x3CC86446 : 0xFFBE1E3C); box(52, m - 10, 4, 20, kind == V_SUB ? 0x78FF96FF : 0xFFBE1EFF); }
    else if (kind == V_SUB) box(52, m - 9, 3, 18, 0x78FF9678);
    text(70, y, on ? &GOLD : kind == V_SUB ? &GREEN : kind == V_NONE ? &GREY : &WHITE, 0.8f, 0, label);
    if (kind == V_SWITCH) { u32 c = state ? 0x32BE5AFF : 0x505A6EFF; disc(337, m, 7, c); box(337, m - 7, 14, 14, c); disc(351, m, 7, c); disc(state ? 351 : 337, m, 5, 0xFFFFFFFF); text(368, y, state ? &GREEN : &GREY, 0.8f, 0, s && s[0] ? s : state ? "ON" : "OFF"); return; }
    if (s && s[0]) { text(330, y, on ? &GOLD : &CYAN, 0.8f, 0, s); }
    w = s && s[0] ? wide(0.8f, s) : 0;
    if (kind == V_LIST && on) { tri(320, m, -6, 0xFFD628FF); if (w) tri(338 + w, m, 6, 0xFFD628FF); }
    if (kind == V_SUB) tri(568, m, on ? 8 : 6, 0x78FF96FF);
    if (kind == V_DO && on) icon(I_A, w ? 340 + w : 330, m);
}
static void steps(f32 x, f32 y, s32 now, s32 all, f32 w) { s32 i; for (i = 0; i < all; i++) box(x + i * (w + 3), y - 5, w, 10, i < now ? 0x5ADCFFFF : 0x64708CB4); }
static void foot(f32 y, s32 kind, s32 jump) { /* what the buttons do on this row */
    f32 x = 70;
    if (peek) return;
    if (kind == V_SUB || kind == V_DO) x = hint(x, y, I_A, 0, kind == V_SUB ? "OPEN" : "DO IT"); else if (kind == V_LIST) x = hint(x, y, I_SIDE, 0, "CHANGE"); else if (kind == V_SWITCH) x = hint(x, y, I_A, 0, "SWITCH");
    if (jump) x = hint(x, y, I_Y, I_X, jump == 5 ? "5 AT ONCE" : "10 AT ONCE");
    x = hint(x, y, I_B, 0, page ? "BACK" : "CLOSE"); hint(x, y, I_Z, 0, "HOLD: SEE TRACK");
}
static s32 leap(Pad *p) { return p->pressed.buttons & X ? 1 : p->pressed.buttons & Y ? -1 : 0; }
