/* Checkpoints made visible: a frame across the road at each one. Read from the open track, so they fit every track. Included by debugcam.c after ride.h. */
extern s32 hazards, hazardOn, gateSel, aimGate, grab, helpOn, progShow; s32 gitem;
enum { G_SHOW, G_WIDE, G_TALL, G_PICK, G_OWNW, G_OWNT, G_SAME, G_NUM, G_HAZ, G_DIST, G_COUNT };
s32 gateShow, gateBig[2] = {4, 4}, gateNums = 1, gateNear; static s8 (*gateUp)[5]; static s32 gateSum, gatePick; /* sizes are width and height, in quarters. gateUp: the way up, and a width and height of its own (0: like the others) */
static const s16 GATES[] = {0, 3, 5, 10, 20, 50, 100, 2000};
static void gatesFree(void) { if (gateUp) fn_1_46B4(__OSCurrHeap, gateUp, FILE_, __LINE__); gateUp = 0; }
static void gatesFind(void) { /* the way up at every checkpoint */
    Course *c = lbl_1_bss_3BE0; s32 i, k, n = 0; Frame *f = fn_1_14F04();
    gatesFree(); gateSum = 0; if (!c || !c->count || !c->rows) return;
    for (i = 0; i < c->count; i++) n += c->rows[i].count;
    gateUp = fn_1_45D0(__OSCurrHeap, n * 5 + 32, FILE_, __LINE__); if (!gateUp) return;
    lbl_8006DAEC();
    for (i = n = 0; i < c->count; i++) for (k = 0; k < c->rows[i].count; k++, n++) {
        const f32 *m; Vec x, z; fn_1_17920(i, 0, 0); m = f->at[k & 7]; x.x = m[0]; x.y = m[4]; x.z = m[8]; z.x = m[2]; z.y = m[6]; z.z = m[10]; x = unit(side(z, x));
        gateUp[n][0] = (s8)(s32)(x.x * 127); gateUp[n][1] = (s8)(s32)(x.y * 127); gateUp[n][2] = (s8)(s32)(x.z * 127); gateUp[n][3] = gateUp[n][4] = 0;
    }
    lbl_8006DB30(); gateSum = n; gatePick = lbl_1_bss_3BE0->rows[0].count > 1;
}
static Gate *gateAt(s32 n, s32 *row, s32 *k) { Course *c = lbl_1_bss_3BE0; s32 i; for (i = 0; i < c->count; i++) { if (n < c->rows[i].count) { *row = i; *k = n; return &c->rows[i].gate[n]; } n -= c->rows[i].count; } return 0; }
typedef struct { Vec q[4]; s32 own; } Pane;
static s32 inside(const Pane *b, Vec p) { Vec d = less(p, b->q[0]), x = less(b->q[1], b->q[0]), y = less(b->q[3], b->q[0]); f32 s = inner(d, x) / inner(x, x), t = inner(d, y) / inner(y, y); return s >= 0 && s <= 1 && t >= 0 && t <= 1; }
static s32 cross(const Pane *a, const Pane *b, Vec *out, s32 n) { /* where the edges of a go through b */
    Vec m = unit(side(less(b->q[1], b->q[0]), less(b->q[3], b->q[0]))); s32 i;
    for (i = 0; i < 4 && n < 2; i++) { Vec e = a->q[i], f = a->q[(i + 1) & 3], p; f32 s = inner(less(e, b->q[0]), m), t = inner(less(f, b->q[0]), m); if ((s > 0) == (t > 0)) continue; p = along(e, less(f, e), s / (s - t)); if (inside(b, p) && (!n || dist(&p, &out[0]) > 0.5f)) out[n++] = p; }
    return n;
}
static void gatesDraw(f32 fov) {
    s32 aimWas = aimGate; static Pane pane[64]; Course *c = lbl_1_bss_3BE0; s32 i, j, k, n, show = GATES[gateShow], panes = 0, choosing = menuOpen && page == 3 && gitem >= G_PICK && gitem <= G_OWNT; f32 best = 1e12f, hitAt = 1e12f; Vec eyeAt = view.pos, aim; f32 cp = fcos(view.pitch);
    if (!grab) aimGate = -1; aim.x = -fsin(view.yaw) * cp; aim.y = fsin(view.pitch); aim.z = -fcos(view.yaw) * cp;
    if ((!show && !choosing) || !gateUp || playing) return;
    if (eye && spots) eyeAt = rideSpot(rideAt, 0, 0);
    for (i = 0; i < c->count; i++) for (k = 0; k < c->rows[i].count; k++) { Vec d = less(c->rows[i].gate[k].pos0, eyeAt); f32 l = inner(d, d); if (l < best) { best = l; gateNear = i; } }
    debug_draw_begin(); set_perspective(fov, get_aspect_ratio(), 0.5f, 90000); GXLoadPosMtxImm(world, 0); fn_800728A8(1, 4, 5, 0); GXSetLineWidth(12, 0); fn_80074918(1, 3, 0);
    for (i = n = 0; i < c->count; i++) {
        GateRow *w = &c->rows[i]; s32 past = (i - gateNear + c->count) % c->count, first = w->count > 1; /* at a fork the first one is the whole road: show the branches */
        for (k = first; k < w->count; k++) {
            Gate *g = &w->gate[k]; Vec u, r, q[4], m; u32 line = i ? k ? 0xFF50C8FF : 0x5ADCFFFF : 0xFFC828FF; const s8 *o = gateUp[n + k]; s32 own = o[3] || o[4], chosen = (choosing && n + k == gatePick) || (byKeys && n + k == gateSel); f32 half, high, low, wide_ = (o[3] ? o[3] : gateBig[0]) * 0.25f, tall = (o[4] ? o[4] : gateBig[1]) * 0.25f, big = wide_ > tall ? wide_ : tall;
            if (!chosen && !(show && (own || past < show || past == c->count - 1))) continue;
            if (chosen) line = 0xFFFFFFFF; else if (own) line = 0x78FF5AFF;
            u.x = gateUp[n + k][0]; u.y = gateUp[n + k][1]; u.z = gateUp[n + k][2]; r = unit(side(g->dir0, u)); u = unit(side(r, g->dir0)); if (inner(r, r) < 0.5f) continue;
            half = g->width * 0.5f * wide_; high = 18 * tall; low = tall > 1 ? -18 * (tall - 1) : 0; /* a high one also grows down, to lower roads */
            m = along(g->pos0, u, low); q[0] = along(m, r, -half); q[1] = along(m, r, half); q[2] = along(q[1], u, high - low); q[3] = along(q[0], u, high - low);
            if (byKeys && !menuOpen && !grab) { /* under the cross in the middle of the picture? the nearest one counts */
                Pane a; Vec w_ = unit(side(less(q[1], q[0]), less(q[3], q[0]))); f32 e = inner(aim, w_), t; for (j = 0; j < 4; j++) a.q[j] = q[j];
                if (fabs_(e) > 0.02f) { t = inner(less(q[0], view.pos), w_) / e; if (t > 2 && t < hitAt && inside(&a, along(view.pos, aim, t))) { hitAt = t; aimGate = n + k; } }
            }
            if (n + k == aimWas && !chosen && byKeys && !menuOpen) line = 0xFFF0A0FF;
            if (panes < (own || chosen ? 64 : 48)) { for (j = 0; j < 4; j++) pane[panes].q[j] = q[j]; pane[panes++].own = own || chosen || gateBig[0] > 4 || gateBig[1] > 4; }
            GXBegin(0x80, 0, 8); for (j = 0; j < 4; j++) dotv(&q[j], (line & ~0xFF) | 0x20); for (j = 3; j >= 0; j--) dotv(&q[j], (line & ~0xFF) | 0x20);
            GXBegin(0xB0, 0, 5); for (j = 0; j < 5; j++) dotv(&q[j & 3], line);
            m = along(g->pos0, u, high); if (gateNums && dist(&m, &view.pos) < 1500) number(&m, 3.5f * (big > 4 ? 4 : big), i, line);
        }
        n += w->count;
    }
    GXSetLineWidth(36, 0); fn_80074918(1, 7, 0); /* where two of them cross: a thick red line, also seen through walls */
    for (i = 0; i < panes; i++) for (j = i + 1; j < panes; j++) if (pane[i].own || pane[j].own) { Vec e[2]; s32 h = cross(&pane[i], &pane[j], e, 0); if (h < 2) h = cross(&pane[j], &pane[i], e, h); if (h == 2) { GXBegin(0xA8, 0, 2); dotv(&e[0], 0xFF3C28FF); dotv(&e[1], 0xFF3C28FF); } }
    GXSetLineWidth(6, 0); fn_80074918(1, 7, 0); debug_draw_end();
}
static const char *const GLABEL[G_COUNT] = {"CHECKPOINTS", "WIDTH OF ALL", "HEIGHT OF ALL", "PICK ONE", "WIDTH OF THIS", "HEIGHT OF THIS", "ALL THE SAME SIZE", "NUMBERS", "HAZARD MARKERS", "DISTANCE"};
static s32 sized(s32 v, s32 d) { v += d * (v + (d < 0 ? -1 : 0) >= 16 ? 4 : 1); return v < 1 ? 1 : v > 120 ? 120 : v; } /* a step of 25 percent, above 400 percent of 100 */
static void gateKeys(Pad *p) {
    s32 b = keys(), d = b & RIGHT ? 1 : b & LEFT ? -1 : 0, ok = p->pressed.buttons & A;
    if (b & (UP | DOWN)) gitem = step(gitem, b & UP ? -1 : 1, G_COUNT);
    if (p->pressed.buttons & B) { page = 0; return; }
    if (gitem == G_SHOW && (d || ok)) gateShow = step(gateShow, d ? d : 1, N(GATES));
    if ((gitem == G_WIDE || gitem == G_TALL) && (d || ok || leap(p))) { /* X and Y change width and height together */
        s32 a = gitem - G_WIDE, j = leap(p), q; keep(3000, 1); for (q = 0; q < 2; q++) { if (j || (d && q == a)) gateBig[q] = sized(gateBig[q], j ? j : d); if (ok && q == a) gateBig[q] = 4; }
        if ((d || j) && !gateShow) gateShow = 1;
    }
    if (gateUp && gateSum) {
        s32 row, k; Gate *g; s8 *own = &gateUp[gatePick][3];
        s32 jump = gitem == G_PICK ? leap(p) * 10 : 0, q = jump ? jump < 0 ? -jump : jump : 1; if (jump) d = jump < 0 ? -1 : 1;
        if (gitem == G_PICK && d) while (q--) do { gatePick = step(gatePick, d, gateSum); g = gateAt(gatePick, &row, &k); } while (!g || (!k && lbl_1_bss_3BE0->rows[row].count > 1));
        if (gitem == G_PICK && ok && (g = gateAt(gatePick, &row, &k))) { Vec u, f, z = {0, 0, 0}; u.x = gateUp[gatePick][0]; u.y = gateUp[gatePick][1]; u.z = gateUp[gatePick][2]; u = unit(u); f = unit(less(g->pos1, g->pos0)); if (inner(f, f) < 0.5f) f = along(z, g->dir0, 1); eye = 0; halt(); look(along(along(g->pos0, f, -110), u, 45), along(f, u, -0.3f), u); view.fov = 60; }
        if ((gitem == G_OWNW || gitem == G_OWNT) && (d || ok || leap(p))) {
            s32 a = gitem - G_OWNW, j = leap(p); keep(1000 + gatePick, 1); for (k = 0; k < 2; k++) { if (j || (d && k == a)) own[k] = (s8)sized(own[k] ? own[k] : gateBig[k], j ? j : d); if (ok && k == a) own[k] = 0; }
            if ((d || j) && !gateShow) gateShow = 1;
        }
        if (gitem == G_SAME && ok) { keep(3001, 0); for (k = 0; k < gateSum; k++) gateUp[k][3] = gateUp[k][4] = 0; say("ALL THE SAME SIZE"); }
    }
    if (gitem == G_NUM && (d || ok)) gateNums ^= 1;
    if (gitem == G_HAZ && (d || ok)) hazardOn ^= 1;
    if (gitem == G_DIST && (d || ok)) progShow = step(progShow, d ? d : 1, 3);
}
static void gatePickNear(void) { /* choosing starts at the nearest one */
    s32 n, row, k, b = gatePick; f32 l = 1e12f; if (!gateUp || !gateSum) return;
    for (n = 0; n < gateSum; n++) { Gate *g = gateAt(n, &row, &k); Vec d; f32 q; if (!g || (!k && lbl_1_bss_3BE0->rows[row].count > 1)) continue; d = less(g->pos0, view.pos); q = inner(d, d); if (q < l) { l = q; b = n; } }
    gatePick = b;
}
static void gateText(void) {
    static const u8 KIND[G_COUNT] = {V_LIST, V_LIST, V_LIST, V_LIST, V_LIST, V_LIST, V_DO, V_SWITCH, V_SWITCH, V_LIST};
    char s[64]; s32 i, r = 0, k = 0, own; f32 y = 78, x; if (gateUp && gateSum) gateAt(gatePick, &r, &k);
    panel("MARKERS", 1, 334);
    for (i = 0; i < G_COUNT; i++, y += 24) {
        s[0] = 0; if (i == G_PICK) { if (k) sprintf(s, "NUMBER %d  BRANCH %d", r, k); else sprintf(s, "NUMBER %d", r); } else if (i == G_OWNW || i == G_OWNT) { own = gateUp && gateSum ? gateUp[gatePick][3 + i - G_OWNW] : 0; if (own) sprintf(s, "%d PERCENT", own * 25); else sprintf(s, "LIKE THE OTHERS"); }
        else if (i == G_WIDE || i == G_TALL) sprintf(s, "%d PERCENT", gateBig[i - G_WIDE] * 25);
        else if (i == G_DIST) sprintf(s, progShow == 2 ? "AND SKIP LIMITS" : progShow ? "SHOWN" : "OFF");
        else if (i == G_SHOW) { if (!gateShow) sprintf(s, "OFF"); else if (gateShow == N(GATES) - 1) sprintf(s, "ALL"); else sprintf(s, "THE NEXT %d", GATES[gateShow]); }
        row(y, i == gitem, KIND[i], GLABEL[i], s, i == G_NUM ? gateNums : hazardOn);
    }
    if (peek) return;
    sprintf(s, "HERE: %d CHECKPOINTS, %d MINES, PLATES, ROCKS", lbl_1_bss_3BE0 ? (s32)lbl_1_bss_3BE0->count : 0, hazards); text(70, 322, &GREY, 0.6f, 0, s);
    if (gitem == G_PICK) { x = hint(70, 351, I_SIDE, 0, "CHOOSE"); x = hint(x, 351, I_Y, I_X, "10 AT ONCE"); x = hint(x, 351, I_A, 0, "FLY THERE"); hint(x, 351, I_B, 0, "BACK"); }
    else if (gitem == G_WIDE || gitem == G_TALL || gitem == G_OWNW || gitem == G_OWNT) { x = hint(70, 351, I_SIDE, 0, "CHANGE"); x = hint(x, 351, I_Y, I_X, "BOTH"); x = hint(x, 351, I_A, 0, "RESET"); hint(x, 351, I_Z, 0, "HOLD: SEE TRACK"); }
    else foot(351, KIND[gitem], 0);
}
