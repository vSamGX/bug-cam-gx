/* The look of the menus: a list of shapes, collected while the texts are written and drawn below them, button pictures in the colours of the GameCube controller, and menu rows. Included by debugcam.c. */
#define FIFO (*(volatile union { f32 f; u32 w; } *)0xCC008000)
static void dot(f32 x, f32 y, f32 z, u32 c) { FIFO.f = x; FIFO.f = y; FIFO.f = z; FIFO.w = c; }
enum { S_BOX, S_DISC, S_TRI, S_LINE, S_HAND };
static struct { s16 kind, x, y, w, h; u32 c; } shape_[800]; s32 shapes;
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
        case S_HAND: { static const s8 P_[2][7][2] = {{{-2, -4}, {-2, 24}, {5, 18}, {10, 29}, {16, 26}, {11, 16}, {20, 15}}, {{0, 0}, {0, 19}, {5, 14}, {10, 25}, {13, 23}, {8, 13}, {15, 13}}}; static const u8 T_[5][3] = {{0, 1, 2}, {0, 2, 5}, {0, 5, 6}, {2, 3, 4}, {2, 4, 5}}; s32 q, t; for (q = 0; q < 2; q++) { GXBegin(0x90, 0, 15); for (t = 0; t < 5; t++) for (k = 0; k < 3; k++) dot(x + P_[q][T_[t][k]][0], y + P_[q][T_[t][k]][1], 0, q ? 0xFFD628FF : 0x000614FF); } break; } /* the mouse pointer */
        case S_LINE: { f32 dx = w - x, dy = h - y, m = fabs_(dx) + fabs_(dy), px, py; if (m < 0.1f) break; if (fabs_(dx) > fabs_(dy) * 3) { px = 0; py = 1; } else { px = 1.2f; py = 0.6f; } GXBegin(0x80, 0, 4); dot(x - px, y - py, 0, c); dot(x + px, y + py, 0, c); dot(w + px, h + py, 0, c); dot(w - px, h - py, 0, c); break; }
        }
    }
    debug_draw_end();
}
static f32 wide(f32 size, const char *s) { fn_1_49410(); fn_1_494DC(5); fn_1_4955C(size, size); return fn_1_4B040(s); }

/* ---------- buttons ---------- */
enum { I_NONE, I_A, I_B, I_X, I_Y, I_Z, I_START, I_L, I_R, I_STICK, I_C, I_PAD, I_SIDE, I_UPDOWN, I_CLICK };
#define CGREY 0xB4BCC8FF
/* our own letters for the keys: strokes from x, y to x, y on a field of 4 by 6. The game's font is hard to read this small, and its Q and 9, I and 1, Z and 2 look alike */
static const char *const GLYPH[37] = {"06010120204141460444", "0006003030414142423333033344444545363606", "4130301010010105051616363645", "000600303041414545363606", "4000000606460333", "400000060333", "413030101001010505161636364545434323", "000640460343", "103020261636", "4045453636161605", "000640030346", "00060646", "0600002323404046", "060000464640", "10303041414545363616160505010110", "060000303041414242333303", "103030414145453636161605050101102457", "0600003030414142423333032346", "41303010100101020213133333444445453636161605", "00402026", "00050516163636454540", "00262640", "0016162222363640", "00464006", "002340232326", "004040060646", "10303041414545363616160505010110", "112020261636", "011010303041414242060646", "00404023233333444445453636161605", "303630040444", "40000002023232434345453636161605", "301010010105051616363645454444333303", "00404016", "103030414142423333444445453636161605050404131333130202010110", "4313130202010110103030414145453636161605", "0343"};
static void glyph(f32 x, f32 y, s32 c, u32 k) {
    const char *s; c = c >= 'A' && c <= 'Z' ? c - 'A' : c >= '0' && c <= '9' ? c - '0' + 26 : c == '-' ? 36 : -1; if (c < 0) return;
    for (s = GLYPH[c]; *s; s += 4) stroke(x + (s[0] - '0') * 1.75f, y + (s[1] - '0') * 1.75f, x + (s[2] - '0') * 1.75f, y + (s[3] - '0') * 1.75f, k);
}
static f32 cap(f32 x, f32 y, const char *k, const char *s) { /* a key and what it does; gives back where the next one starts */
    s32 n = 0, i; f32 w; while (k[n]) n++; w = n * 10.5f + 9; if (n == 1) w = 21;
    box(x, y - 11, w, 22, 0x0A1020FF); box(x + 1, y - 10, w - 2, 20, 0x8C96AAFF); box(x + 1, y - 10, w - 2, 17, 0xF4F7FFFF); for (i = 0; i < n; i++) glyph(x + (n == 1 ? 7 : 6) + i * 10.5f, y - 7, k[i], 0x0A1020FF); x += w;
    if (!s) return x + 3;
    text(x + 5, y - 5, &WHITE, 0.58f, 0, s); return x + 5 + wide(0.58f, s) + 13;
}
static f32 mouse(f32 x, f32 y, s32 k, const char *s) { /* 0 moved, 1 right button, 2 wheel, 3 right button and wheel, 4 left button */
    if (!k) { tri(x + 7, y, -5, 0xFFD628FF); x += 10; } /* arrows: moving it */
    box(x, y - 12, 18, 24, 0x0A1020FF); box(x + 1, y - 11, 16, 22, 0xF4F7FFFF); box(x + 1, y - 2, 16, 1.5f, 0x0A1020FF); box(x + 8.25f, y - 11, 1.5f, 9, 0x0A1020FF);
    if (k & 1) box(x + 9.75f, y - 11, 7.25f, 9, 0xFF6400FF); if (k & 4) box(x + 1, y - 11, 7.25f, 9, 0xFF6400FF); if (k & 2) { box(x + 5.5f, y - 11, 7, 9, 0x0A1020FF); box(x + 6.5f, y - 10, 5, 7, 0xFF6400FF); } x += 18;
    if (!k) { tri(x + 3, y, 5, 0xFFD628FF); x += 10; }
    if (!s) return x;
    text(x + 5, y - 5, &WHITE, 0.58f, 0, s); return x + 5 + wide(0.58f, s) + 13;
}
static f32 icon(s32 k, f32 x, f32 y) { /* x: left edge, y: middle; gives back its width */
    static const Color W = {255, 255, 255, 0}, D = {20, 24, 34, 0};
    if (byKeys) switch (k) { /* the same thing on the keyboard */
    case I_CLICK: return mouse(x, y, 4, 0) - x;
    case I_A: return cap(x, y, "ENTER", 0) - x - 3;
    case I_B: return mouse(x, y, 1, 0) - x;
    case I_X: case I_Y: return cap(x, y, k == I_X ? "X" : "Y", 0) - x - 3;
    case I_START: return cap(x, y, "M", 0) - x - 3;
    case I_SIDE: return mouse(x, y, 2, 0) - x;
    case I_Z: return cap(x, y, "Z", 0) - x - 3;
    }
    switch (k) {
    case I_A: case I_CLICK: disc(x + 9, y, 9, 0x1E9E62FF); text(x + 9, y, &W, 0.6f, 9, "A"); return 18;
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
    static const s16 DOES[] = {0, A, B, X, Y, 0, START, 0, 0, 0, 0, 0, RIGHT, 0, A}; f32 from = x, end; /* a hint can be clicked */
    x += icon(a, x, y); if (b) { hotAdd(from - 2, x, y, DOES[a]); x += 3; from = x + 1; x += icon(b, x, y); a = b; }
    end = x + 5 + wide(0.58f, s); hotAdd(from - 2, end + 4, y, DOES[a]); if (byKeys && DOES[a] && under((s32)from - 2, (s32)end + 4, (s32)y)) box(from - 4, y - 11, end - from + 8, 22, 0xFFBE1E46);
    text(x + 5, y - 5, &WHITE, 0.58f, 0, s); return end + 15;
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
    m = y + 6.5f; if (!peek && rowsN < (s32)N(rows_)) { rows_[rowsN].y = (s16)(s32)m; rows_[rowsN++].kind = (s16)kind; }
    if (on) { box(52, m - 10, 536, 20, kind == V_SUB ? 0x3CC86446 : 0xFFBE1E3C); box(52, m - 10, 4, 20, kind == V_SUB ? 0x78FF96FF : 0xFFBE1EFF); }
    else if (kind == V_SUB) box(52, m - 9, 3, 18, 0x78FF9678);
    text(70, y, on ? &GOLD : kind == V_SUB ? &GREEN : kind == V_NONE ? &GREY : &WHITE, 0.8f, 0, label);
    if (kind == V_SWITCH) { u32 c = state ? 0x32BE5AFF : 0x505A6EFF; disc(337, m, 7, c); box(337, m - 7, 14, 14, c); disc(351, m, 7, c); disc(state ? 351 : 337, m, 5, 0xFFFFFFFF); text(368, y, state ? &GREEN : &GREY, 0.8f, 0, s && s[0] ? s : state ? "ON" : "OFF"); return; }
    if (s && s[0]) { text(330, y, on ? &GOLD : &CYAN, 0.8f, 0, s); }
    w = s && s[0] ? wide(0.8f, s) : 0;
    if (kind == V_LIST && on) { tri(320, m, -6, 0xFFD628FF); if (w) tri(338 + w, m, 6, 0xFFD628FF); }
    if (kind == V_SUB) tri(568, m, on ? 8 : 6, 0x78FF96FF);
    if (kind == V_DO && on) icon(I_CLICK, w ? 340 + w : 330, m);
}
static void steps(f32 x, f32 y, s32 now, s32 all, f32 w) { s32 i; for (i = 0; i < all; i++) box(x + i * (w + 3), y - 5, w, 10, i < now ? 0x5ADCFFFF : 0x64708CB4); }
static void foot(f32 y, s32 kind, s32 jump) { /* what the buttons do on this row */
    f32 x = 70;
    if (peek) return;
    if (kind == V_SUB || kind == V_DO) x = hint(x, y, I_CLICK, 0, kind == V_SUB ? "OPEN" : "DO IT"); else if (kind == V_LIST) x = hint(x, y, I_SIDE, 0, "CHANGE"); else if (kind == V_SWITCH) x = hint(x, y, I_CLICK, 0, "SWITCH");
    if (jump) x = hint(x, y, I_Y, I_X, jump == 5 ? "5 AT ONCE" : "10 AT ONCE");
    x = hint(x, y, I_B, 0, page ? "BACK" : "CLOSE"); hint(x, y, I_Z, 0, "HOLD: SEE TRACK");
}
static s32 leap(Pad *p) { return p->pressed.buttons & X ? 1 : p->pressed.buttons & Y ? -1 : 0; }
