/* How far along the track, and how much of it may be skipped from here. The game's own functions say on which piece a place is, so it is what a race would count. Included by debugcam.c after undo.h.
   The rules (car.c, fn_1_8A1B4): in the air 10 checkpoints are looked at in one frame, starting with your own, so 9 further at most. On touching the road only the distance counts: 1000 m, on Serial Gaps 1500 m. Nothing is checked backwards, nor past the start line, where the numbers begin again (tried in a race: tools/try_skip.py). */
s32 progShow; /* 0 off, 1 distance, 2 with the limits */
s32 progRow = -1, progAir, progLand, progPast; f32 progAt, progLap; Vec progPos; static f32 progPart; /* progPast: the landing limit reaches the start line */
static f32 rowAt(s32 row, f32 part) { Gate *g = lbl_1_bss_3BE0->rows[row].gate; return g->start + part * (g->end - g->start); }
static f32 landLimit(void) { return course(loaded) == 3 ? 1500 : 1000; }
static s32 onRow(Vec *p, f32 *part) { /* the piece this place is on: the one the game would say is touched, else on from the nearest checkpoint */
    Course *c = lbl_1_bss_3BE0; s32 i, b = 0, r, sub = 0; f32 l = 1e12f;
    if (eye && takes()) { if (progRow >= 0 && progRow < c->count) { r = fn_1_16BA0(p, part, progRow, &sub, 0); sub = 0; if (r >= 0 && (r - progRow + c->count) % c->count < 12) return r; } }
    else if (eye && spots && !route) { r = fn_1_16BA0(p, part, spot[at((s32)(rideAt / ridLen))].row, &sub, 0); if (r >= 0) return r; sub = 0; } /* the machine knows its own place in the lap, also where the road is used twice */
    if (course(loaded) == 29 && gateUp) { /* Double Branches goes twice over the same stretch, on its two faces: take the face this place is on. The game knows it from where the machine was before */
        s32 n = 0, k;
        for (i = 0; i < c->count; i++) for (k = 0; k < c->rows[i].count; k++, n++) { const s8 *o = gateUp[n]; Gate *g = &c->rows[i].gate[k]; Vec e = less(g->pos1, g->pos0), d = less(*p, g->pos0), u; f32 q; if (!k && c->rows[i].count > 1) continue; d = along(d, e, -clamp(inner(d, e) / (inner(e, e) + 0.001f), 0, 1)); u.x = o[0]; u.y = o[1]; u.z = o[2]; q = inner(d, d); if (inner(d, u) < 0) q += 10000; if (q < l) { l = q; b = i; } }
        r = fn_1_16BA0(p, part, b, &sub, 0); if (r >= 0) return r; *part = 0; return b;
    }
    r = fn_1_20A5C(p, part); if (r >= 0) return r;
    for (i = 0; i < c->count; i++) { Vec d = less(c->rows[i].gate[0].pos0, *p); f32 q = inner(d, d); if (q < l) { l = q; b = i; } }
    r = fn_1_16BA0(p, part, b, &sub, 0); if (r >= 0) return r;
    *part = 0; return b;
}
static void progStep(void) { /* once a frame, after the camera and the machine moved */
    Course *c = lbl_1_bss_3BE0; s32 i; f32 most;
    if (!progShow || !c || c->count < 2 || !c->rows) { progRow = -1; return; }
    progPos = eye && carThere() ? along(carPos, carUp, 0.6f) : view.pos;
    progRow = onRow(&progPos, &progPart); progAt = rowAt(progRow, progPart); progLap = **(f32 **)((u8 *)c + 0x90);
    progAir = progRow + 9; if (progAir >= c->count) progAir = c->open_ ? c->count - 1 : progAir - c->count;
    most = progAt + landLimit(); progLand = progRow; progPast = 0;
    for (i = progRow; i < c->count && c->rows[i].gate[0].start <= most; i++) progLand = i;
    progPast = progLand == c->count - 1 && !c->open_;
}
static void limitDraw(s32 row, u32 colour) { /* a big frame round every branch of this checkpoint, with a post up to be seen from afar */
    GateRow *w = &lbl_1_bss_3BE0->rows[row]; s32 k, j, n = 0, i; if (!gateUp) return; for (i = 0; i < row; i++) n += lbl_1_bss_3BE0->rows[i].count;
    for (k = w->count > 1; k < w->count; k++) {
        Gate *g = &w->gate[k]; const s8 *o = gateUp[n + k]; Vec u, r, q[4], m; f32 h = g->width * 0.5f + 6, z = clamp(dist(&g->pos0, &view.pos) * 0.012f, 3.5f, 30);
        u.x = o[0]; u.y = o[1]; u.z = o[2]; r = unit(side(g->dir0, u)); u = unit(side(r, g->dir0)); if (inner(r, r) < 0.5f) continue;
        q[0] = along(along(g->pos0, r, -h), u, -4); q[1] = along(along(g->pos0, r, h), u, -4); q[2] = along(q[1], u, 30); q[3] = along(q[0], u, 30);
        GXBegin(0x80, 0, 8); for (j = 0; j < 4; j++) dotv(&q[j], (colour & ~0xFF) | 0x30); for (j = 3; j >= 0; j--) dotv(&q[j], (colour & ~0xFF) | 0x30);
        GXBegin(0xB0, 0, 5); for (j = 0; j < 5; j++) dotv(&q[j & 3], colour);
        m = along(g->pos0, u, 26); GXBegin(0xA8, 0, 2); dotv(&m, colour); m = along(m, u, z * 4); dotv(&m, colour); number(&m, z, row, colour);
    }
}
#define AIRC 0xFF9628FF
#define LANDC 0xFF4646FF
static void progressDraw(f32 fov) {
    if (progShow < 2 || progRow < 0 || playing) return;
    debug_draw_begin(); set_perspective(fov, get_aspect_ratio(), 0.5f, 90000); GXLoadPosMtxImm(world, 0); fn_800728A8(1, 4, 5, 0); GXSetLineWidth(24, 0); fn_80074918(1, 7, 0);
    limitDraw(progAir, AIRC); if (progLand != progRow && !progPast) limitDraw(progLand, LANDC);
    GXSetLineWidth(6, 0); fn_80074918(1, 7, 0); debug_draw_end();
}
static f32 pair(f32 x, f32 y, const char *name, const char *value, const Color *c) { text(x, y, &WHITE, 0.6f, 0, name); x += wide(0.6f, name) + 8; text(x, y, c, 0.6f, 0, value); return x + wide(0.6f, value) + 18; }
static void progressText(void) {
    static const Color OR = {255, 170, 60, 0}, RE = {255, 110, 100, 0}; char s[80]; f32 x, y = 58; s32 r = 0, k = 0, aim = byKeys && gateSel >= 0 && gateAt(gateSel, &r, &k) != 0;
    if (progRow < 0) return;
    box(30, 50, 580, progShow < 2 ? aim ? 42 : 22 : aim ? 82 : 62, 0x000614C8);
    sprintf(s, "%d OF %d M", (s32)progAt, (s32)(progLap + 0.5f)); x = pair(40, y, eye && carThere() ? "MACHINE AT" : "CAMERA AT", s, &CYAN); sprintf(s, "%d OF %d", progRow, (s32)lbl_1_bss_3BE0->count); pair(x < 330 ? 330 : x, y, "CHECKPOINT", s, &CYAN);
    if (progShow > 1) {
        y += 20; box(40, y, 9, 9, AIRC); sprintf(s, "9 AT ONCE, TO NUMBER %d", progAir); pair(56, y, "IN THE AIR", s, &OR);
        y += 20; box(40, y, 9, 9, LANDC); if (progPast) sprintf(s, "PAST THE START LINE NO LIMIT"); else sprintf(s, "%d M, TO NUMBER %d", (s32)landLimit(), progLand); pair(56, y, "LANDING", s, &RE);
    }
    if (aim) { /* the checkpoint picked with the mouse */
        f32 far_ = lbl_1_bss_3BE0->rows[r].gate[0].start - progAt; y += 20; sprintf(s, "PICKED %d", r); x = pair(40, y, s, "", &WHITE) - 18;
        if (r <= progRow) sprintf(s, "%d M BACK, NO LIMIT", (s32)(far_ < 0 ? -far_ : 0)); else sprintf(s, "%d M AHEAD, %s", (s32)far_, far_ > landLimit() ? "TOO FAR TO LAND" : "LANDING IS FINE");
        text(x, y, r > progRow && far_ > landLimit() ? &RE : &GREEN, 0.6f, 0, s);
    }
}
static void progNext(void) { progShow = step(progShow, 1, 3); say(progShow == 2 ? "DISTANCE AND SKIP LIMITS" : progShow ? "DISTANCE" : "DISTANCE HIDDEN"); }
