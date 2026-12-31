/* Replays, second half: one or two of them play in the viewer. They only read what replay.h wrote down; the track's own driving line has no part in it. Included by ride.h after replay.h. */
typedef struct { u8 course, machine, colour, flags; u32 frames; char when[24]; } Tape; /* a replay on the disc (gxr/01.bin and on). flags: 1 a machine from the garage, 2 made with the US or European game */
Tape TAPE[64] = {{0xFF, 0, 0, 0, 0, ""}}; /* filled in by the packer */
typedef struct { Moment *m; u8 *garage; s32 n, go, tape; } Take; /* go: the frame at which the race starts */
Take take[2];
s32 running, rateAt = 3, sizeAt = 3, trailOn = 1, camTake, tapePick[2] = {0, -1}, askSlot, askTape = -1, newTape, afterRun; f32 now; /* now: frames since GO, the same for both */
static const f32 RATE[] = {0.1f, 0.25f, 0.5f, 1, 2, 4}; static const char *const RATES[] = {"A TENTH", "A QUARTER", "HALF", "NORMAL", "DOUBLE", "4 TIMES"};
static const s16 SIZE[] = {25, 50, 75, 100, 125, 150, 200, 250, 300, 400, 500, 650, 800, 1000};
Vec carPos, carUp; static Vec facing; static s32 jumped;
extern s32 newCar, eye, machine; static s8 (*gateUp)[5]; static s32 gateSum;
typedef struct { u8 a[0x30]; void *start; u32 length; u8 b[8]; } DiscFile; s32 DVDOpen(const char *, DiscFile *), DVDReadPrio(DiscFile *, void *, s32 n, s32 at, s32 prio), DVDClose(DiscFile *);

static s32 tapes(void) { s32 i = 0; while (i < (s32)N(TAPE) && TAPE[i].course && TAPE[i].course != 0xFF) i++; return i; }
static s32 takes(void) { return (take[0].m != 0) + (take[1].m != 0); }
static const char *carName(s32 k) { return k < 41 ? MACHINE[k] : "OWN MACHINE"; }
static void takeFree(s32 k) { Take *t = &take[k]; if (t->m) fn_1_46B4(__OSCurrHeap, t->m, FILE_, __LINE__); if (t->garage) fn_1_46B4(__OSCurrHeap, t->garage, FILE_, __LINE__); t->m = 0; t->garage = 0; t->n = 0; if (k) camTake = 0; }
static void takesFree(void) { takeFree(1); takeFree(0); running = 0; }
static f32 takeEnd(void) { f32 e = 1; s32 k; for (k = 0; k < takes(); k++) if (take[k].n - take[k].go > e) e = take[k].n - take[k].go; return e; }
static f32 takeBegin(void) { f32 b = 0; s32 k; for (k = 0; k < takes(); k++) if (1 - take[k].go < b) b = 1 - take[k].go; return b; }
static void jumpTo(f32 t) { now = clamp(t, takeBegin(), takeEnd()); jumped = 1; }
static void runFlip(void) { running ^= 1; if (running && now >= takeEnd()) jumpTo(-60); say(running ? "REPLAY PLAYS" : "REPLAY PAUSED"); }
static void rateTo(s32 d) { rateAt = (s32)clamp(rateAt + d, 0, N(RATE) - 1); sprintf(line, "SPEED: %s", RATES[rateAt]); say(line + 0); }

/* the machine of a replay at a moment: its place, and the drawn model's matrix (3 rows of 4). On a whole frame both are exactly what was written down */
static const Moment *takeAt(const Take *t, f32 when, Vec *p, f32 *m) {
    f32 x = clamp(when + t->go - 1, 0, t->n - 1), u, q[4], r[9]; s32 i = (s32)x, k; const Moment *a = &t->m[i], *b = i + 1 < t->n ? a + 1 : a; Vec o;
    u = x - i; if (u > 0 && dist(&a->pos, &b->pos) > 60) u = 0; /* put back on the track: no gliding there */
    *p = a->pos; if (u > 0) *p = along(a->pos, less(b->pos, a->pos), u);
    if (!m) return a;
    { f32 s = 0; for (k = 0; k < 4; k++) s += (f32)a->turn[k] * b->turn[k]; for (k = 0; k < 4; k++) q[k] = a->turn[k] * (1 - u) + b->turn[k] * (s < 0 ? -u : u); }
    fromQuat(q, r); for (k = 0; k < 3; k++) (&o.x)[k] = (a->off[k] * (1 - u) + b->off[k] * u) / 400;
    for (k = 0; k < 9; k++) m[k / 3 * 4 + k % 3] = r[k]; m[3] = p->x + o.x; m[7] = p->y + o.y; m[11] = p->z + o.z; return a;
}
/* only the drawn model grows, upwards from the road below it */
static void sizeModel(Machine *c, Vec p) {
    f32 *m = (f32 *)((u8 *)c + 0x14C), s = SIZE[sizeAt] / 100.0f; s32 k; if (SIZE[sizeAt] == 100) return;
    for (k = 0; k < 3; k++) { f32 floor_ = (&p.x)[k] - m[4 * k + 1] * 0.6f; m[4 * k + 3] = floor_ + (m[4 * k + 3] - floor_) * s; }
    for (k = 0; k < 11; k++) if (k % 4 != 3) m[k] *= s;
}
static void takeStep(void) { /* once a frame: time goes on, the machines go to their places */
    static Vec z; s32 k; Vec p, up, f; f32 m[12]; f32 rate = RATE[rateAt], soft;
    if (running && !(menuOpen && page != 5)) { now += rate; if (now >= takeEnd()) { now = takeEnd(); running = 0; } }
    if (rateAt >= 3 && !jumped) now = (s32)(now + 1000.5f) - 1000; /* normal and faster: always whole frames */
    if (camTake >= takes()) camTake = 0;
    for (k = 0; k < takes(); k++) {
        const Moment *a = takeAt(&take[k], now, &p, m), *b = a + 1 < take[k].m + take[k].n ? a + 1 : a; Machine *c = body ? body + k : 0; s32 i;
        up.x = m[1]; up.y = m[5]; up.z = m[9]; f.x = -m[2]; f.y = -m[6]; f.z = -m[10];
        if (k == camTake) {
            soft = jumped ? 1 : clamp(0.16f * (rate > 1 ? rate : 1), 0, 1); carPos = p;
            if (inner(facing, f) < 0.2f || inner(carUp, up) < 0.2f) soft = 1;
            facing = unit(along(facing, less(f, facing), soft)); carUp = unit(along(carUp, less(up, carUp), soft)); carUp = unit(along(carUp, facing, -inner(carUp, facing))); /* the camera does not shake with the machine */
        }
        if (!c) continue;
        lbl_8006DAEC(); for (i = 0; i < 12; i++) ((f32 *)lbl_801A6D00)[i] = m[i]; fn_1_22F90(c, 1); lbl_8006DB30();
        c->pos = p; for (i = 0; i < 12; i++) ((f32 *)((u8 *)c + 0x14C))[i] = m[i];
        c->kmh = a->kmh; c->gas = a->gas > 15; c->lean = (a->gas >> 4) / 15.0f; c->flags = (c->flags & ~0x180020u) | (a->gas & 1) << 5 | (a->gas & 2) << 18 | (a->gas & 4) << 18; c->flame = a->flame / 8.0f; c->speed = running && dist(&a->pos, &b->pos) < 60 ? less(b->pos, a->pos) : z; sizeModel(c, p);
    }
    jumped = 0;
}

/* ---------- getting one from the disc: the viewer closes, the race program runs, the viewer opens again ---------- */
static s32 noTape, runStop, lastTrack, sameTrack, viewKept; static View keptView, keptSaved[4]; static u8 keptOn[4]; static s8 keptGates[2200]; static s32 keptSum;
static void takeAsk(s32 slot_, s32 tape) { askSlot = slot_; askTape = tape; newTape = 3; }
static void takeGo(void) { /* called while the track is still open */
    s32 i, n = TAPE[askTape].course; if (askSlot == 0) { s32 other = take[1].m && TAPE[take[1].tape].course != n; if (other) takeFree(1); }
    sameTrack = loaded >= 0 && course(loaded) == n; lastTrack = loaded; if (!sameTrack) for (i = 0; i < (s32)GAME; i++) if (TRACK[i].n == n) lastTrack = i;
    viewKept = sameTrack; keptView = view; for (i = 0; i < 4; i++) { keptSaved[i] = saved[i]; keptOn[i] = savedOn[i]; }
    keptSum = 0; if (gateUp && sameTrack && gateSum <= (s32)N(keptGates) / 2) { keptSum = gateSum; for (i = 0; i < gateSum; i++) { keptGates[2 * i] = gateUp[i][3]; keptGates[2 * i + 1] = gateUp[i][4]; } }
    lbl_1_bss_96A = SUB_REPLAY;
}
static s32 largest(void) { /* the biggest piece of memory that can still be had at once */
    s32 lo = 0, hi = 0x1800000, m; void *p;
    while (hi - lo > 1024) { m = (lo + hi) / 2; p = OSAllocFromHeap(__OSCurrHeap, m); if (p) { OSFreeToHeap(__OSCurrHeap, p); lo = m; } else hi = m; }
    return lo;
}
static void runInit(void) {
    static DiscFile f; char name[24]; s32 n; runStop = 0; noTape = 1; takeFree(askSlot);
    sprintf(name, "gxr/%02d.bin", askTape + 1);
    if (!DVDOpen(name, &f)) return;
    n = (f.length + 31) & ~31; if (n <= 0x8C000 && DVDReadPrio(&f, lbl_801A63D0, n, 0, 2) >= 0) noTape = 0;
    DVDClose(&f); OSReport("BUG CAM GX: replay %d, %d bytes free, largest piece %d\n", askTape + 1, OSCheckHeap(__OSCurrHeap), largest()); if (!noTape) replayStart(lbl_801A63D0);
}
static void runMain(void) {
    Take *t = &take[askSlot]; Pad *p; s32 i; f32 part_ = 0; char s[64];
    handsStep(1); p = pad(); shapes = 0; if (p->pressed.buttons & B && runTask) runStop = 1;
    for (i = 0; i < 4; i++) { u32 *a = (u32 *)&lbl_1_bss_9F8[i]; a[0] = a[1] = a[2] = a[3] = a[4] = 0; } /* the race must not feel the controller */
    if (!noTape && runTask && momentRoom) part_ = clamp((f32)momentCount / momentRoom, 0, 1);
    box(0, 0, 640, 480, 0x040A1EFF); box(0, 156, 640, 168, 0x00285AFF); box(0, 156, 640, 2, 0x5ADCFFFF); box(0, 322, 640, 2, 0x5ADCFFFF);
    text(320, 186, &GOLD, 1, 9, runStop ? "STOPPING" : "READING THE REPLAY"); sprintf(s, "%s  %s", nameOf(lastTrack), carName(TAPE[askTape].machine)); text(320, 216, &WHITE, 0.8f, 9, s);
    box(148, 246, 344, 16, 0x5ADCFFFF); box(150, 248, 340, 12, 0x000614FF); box(150, 248, 340 * part_, 12, 0xFFC828FF);
    text(320, 282, &GREY, 0.65f, 9, "THE GAME DRIVES IT ONCE, UNSEEN"); hint(280, 306, I_B, 0, "STOP");
    if (!noTape && !replayStep(runStop)) return;
    if (noTape) say("THIS REPLAY IS NOT ON THE DISC");
    else if (runStop || momentWrong || momentCount < 60) { fn_1_46B4(__OSCurrHeap, moments, FILE_, __LINE__); say(runStop ? "STOPPED" : "THIS REPLAY GOES WRONG IN THE GAME ITSELF"); }
    else {
        t->m = moments; t->n = momentCount; t->go = momentGo ? momentGo : 1; t->tape = askTape;
        if (TAPE[askTape].machine > 40) { t->garage = fn_1_45D0(__OSCurrHeap, RECORD, FILE_, __LINE__); fn_80008BA8(t->garage, fn_1_36AD0(), RECORD); }
        now = -60; jumped = 1; running = 1; if (!askSlot && !sameTrack) camTake = 0; if (eye == 0 && takes() == 1) { eye = 2; viewKept = 0; } say(takes() == 2 ? "BOTH START TOGETHER" : "REPLAY READY");
    }
    moments = 0; if (!take[0].m && take[1].m) { take[0] = take[1]; take[1].m = 0; take[1].garage = 0; camTake = 0; }
    afterRun = 1; lbl_1_bss_96A = 0x3A;
}
static void runBack(void) { /* the track is open again: the player's own things go back to their places */
    s32 i; if (!afterRun) return; afterRun = 0;
    if (sameTrack) { for (i = 0; i < 4; i++) { saved[i] = keptSaved[i]; savedOn[i] = keptOn[i]; } if (keptSum && keptSum == gateSum && gateUp) for (i = 0; i < gateSum; i++) { gateUp[i][3] = keptGates[2 * i]; gateUp[i][4] = keptGates[2 * i + 1]; } }
    if (viewKept) view = keptView; else view.fov = 55;
}

/* ---------- on the track and on the screen ---------- */
static const u32 TAKEC[2] = {0xFFC828FF, 0x5ADCFFFF};
static Vec under_(const Moment *m) { /* just above the road below the machine */
    f32 x = m->turn[0], y = m->turn[1], z = m->turn[2], w = m->turn[3], l = 2 / (x * x + y * y + z * z + w * w + 1); Vec u;
    u.x = l * (x * y - z * w); u.y = 1 - l * (x * x + z * z); u.z = l * (y * z + x * w); return along(m->pos, u, -0.5f);
}
static f32 far2(const Vec *a, const Vec *b) { f32 x = a->x - b->x, y = a->y - b->y, z = a->z - b->z; return x * x + y * y + z * z; }
static void trailDraw(f32 fov) { /* the way each machine took */
    s32 k, i, n; Vec p[64];
    if (!trailOn || playing) return;
    debug_draw_begin(); set_perspective(fov, get_aspect_ratio(), 0.5f, 90000); GXLoadPosMtxImm(world, 0); fn_800728A8(1, 4, 5, 0); GXSetLineWidth(16, 0); fn_80074918(1, 3, 0);
    for (k = 0; k < takes(); k++) for (i = n = 0; i < take[k].n; i += 3) {
        const Vec *q = &take[k].m[i].pos; s32 far_ = far2(q, &view.pos) > 3500.0f * 3500, cut = n && far2(q, &p[n - 1]) > 150.0f * 150;
        if (!far_ && !cut) p[n++] = under_(&take[k].m[i]);
        if (far_ || cut || n == 64 || i + 3 >= take[k].n) { s32 j; if (n > 1) { GXBegin(0xB0, 0, n); for (j = 0; j < n; j++) dotv(&p[j], TAKEC[k]); } if (n == 64 && !far_ && !cut) { p[0] = p[63]; n = 1; } else n = 0; if (cut && !far_) p[n++] = under_(&take[k].m[i]); }
    }
    GXSetLineWidth(6, 0); fn_80074918(1, 7, 0); debug_draw_end();
}
static f32 clock(f32 x, f32 y, f32 size, const Color *c, f32 t) { /* minutes ' seconds " hundredths; the marks are drawn, the font has none */
    char s[8]; s32 cs, m = t < 0; u32 k = (u32)c->r << 24 | c->g << 16 | c->b << 8 | 255; f32 h = 4 * size; if (m) { box(x, y + 6 * size, 6 * size, 2 * size, k); x += 9 * size; t = -t; }
    cs = (s32)(t * 100 / 60 + 0.5f);
    sprintf(s, "%d", cs / 6000); text(x, y, c, size, 0, s); x += wide(size, s) + 2; box(x, y, 2 * size, h, k); x += 4 * size + 1;
    sprintf(s, "%02d", cs / 100 % 60); text(x, y, c, size, 0, s); x += wide(size, s) + 2; box(x, y, 2 * size, h, k); box(x + 3.5f * size, y, 2 * size, h, k); x += 7.5f * size + 1;
    sprintf(s, "%02d", cs % 100); text(x, y, c, size, 0, s); return x + wide(size, s);
}
static f32 barTop(void) { return !helpOn ? 426 : byKeys ? 294 : 344; }
static void takeText(void) { /* the bar with the time */
    f32 y = barTop(), a = takeBegin(), e = takeEnd(), x, w; char s[32]; const Moment *m; Vec p; s32 k;
    box(30, y, 580, 24, 0x000614B4);
    if (running) tri(42, y + 12, 7, 0xFFD628FF); else { box(41, y + 5, 4, 14, 0xFFD628FF); box(48, y + 5, 4, 14, 0xFFD628FF); }
    clock(60, y + 6, 0.7f, &WHITE, now); x = 146; w = 270; box(x, y + 9, w, 6, 0x64708CFF); box(x, y + 9, w * (now - a) / (e - a), 6, 0xFFC828FF); box(x + w * (0 - a) / (e - a), y + 5, 2, 14, 0xFFFFFFFF); box(x + w * (now - a) / (e - a) - 2, y + 5, 5, 14, 0xFFD628FF);
    for (k = 0, x = 426; k < takes(); k++) { Color c; c.r = TAKEC[k] >> 24; c.g = TAKEC[k] >> 16; c.b = TAKEC[k] >> 8; c.a = 0; m = takeAt(&take[k], now, &p, 0); sprintf(s, "%d", m->kmh); if (takes() == 2 && k == camTake) tri(x, y + 12, 5, TAKEC[k]); text(x + 9, y + 7, &c, 0.62f, 0, s); x += 14 + wide(0.62f, "0000"); }
    text(x + 4, y + 7, &WHITE, 0.62f, 0, "KM H");
}

/* ---------- the menu page ---------- */
enum { Q_FIRST, Q_SECOND, Q_PLAY, Q_TIME, Q_RATE, Q_CAM, Q_SIZE, Q_TRAIL, Q_CLOSE, Q_COUNT };
static const char *const QLABEL[Q_COUNT] = {"REPLAY", "SECOND REPLAY", "PLAYING", "TIME", "SPEED", "CAMERA ON", "MACHINE SIZE", "LINES DRIVEN", "CLOSE REPLAYS"};
static const u8 QKIND[Q_COUNT] = {V_LIST, V_LIST, V_SWITCH, V_LIST, V_LIST, V_LIST, V_LIST, V_SWITCH, V_DO};
s32 vitem;
static s32 fits(s32 i) { return i >= 0 && i < tapes() && take[0].m && TAPE[i].course == TAPE[take[0].tape].course && i != take[0].tape; }
static s32 nextFit(s32 i, s32 d) { s32 n = tapes(), k; for (k = 0; k <= n; k++) { i = step(i + 1, d, n + 1) - 1; if (i < 0 || fits(i)) return i; } return -1; }
static void takesClose(void) { if (!takes()) return; takesFree(); newCar = 3; if (eye == 0) return; }
static void takeKeys(Pad *p) {
    s32 b = keys(), d = b & RIGHT ? 1 : b & LEFT ? -1 : 0, ok = p->pressed.buttons & A, any = d || ok, j = leap(p), q;
    if (b & (UP | DOWN)) vitem = step(vitem, b & UP ? -1 : 1, Q_COUNT);
    if (p->pressed.buttons & B) { page = 0; return; }
    if (!tapes()) return;
    if (vitem >= Q_PLAY && vitem != Q_SIZE && !takes()) { if (any) say("CHOOSE A REPLAY FIRST"); return; }
    switch (vitem) {
    case Q_FIRST: for (q = 0; j && q < 5; q++) tapePick[0] = step(tapePick[0], j, tapes()); if (d) tapePick[0] = step(tapePick[0], d, tapes()); if (ok) { if (take[0].m && take[0].tape == tapePick[0]) menuOpen = 0; else takeAsk(0, tapePick[0]); } break;
    case Q_SECOND:
        if (!take[0].m) { if (any) say("CHOOSE THE FIRST ONE FIRST"); break; }
        if (d) tapePick[1] = nextFit(tapePick[1], d);
        if (ok) { if (tapePick[1] < 0 || !fits(tapePick[1])) { tapePick[1] = -1; if (take[1].m) { takeFree(1); newCar = 3; } else say("NO OTHER REPLAY CHOSEN"); } else if (take[1].m && take[1].tape == tapePick[1]) menuOpen = 0; else takeAsk(1, tapePick[1]); }
        break;
    case Q_PLAY: if (any) { runFlip(); note = 0; } break;
    case Q_TIME: if (d) jumpTo(now + d * 60); if (j) jumpTo(now + j * 600); break;
    case Q_RATE: if (d) { rateTo(d); note = 0; } break;
    case Q_CAM: if (any && takes() == 2) { camTake ^= 1; jumped = 1; } break;
    case Q_SIZE: if (d) sizeAt = (s32)clamp(sizeAt + d, 0, N(SIZE) - 1); break;
    case Q_TRAIL: if (any) trailOn ^= 1; break;
    case Q_CLOSE: if (ok) takesClose(); break;
    }
}
static void tapeLine(f32 y, s32 i, const Color *c) { char s[64]; Tape *t = &TAPE[i]; sprintf(s, "%s", carName(t->machine)); text(70, y, c, 0.65f, 0, s); sprintf(s, "%d SEC", (s32)t->frames > 182 ? (t->frames - 182) / 60 : 0); text(262, y, c, 0.65f, 0, s); text(358, y, c, 0.65f, 0, t->when); }
static void takeMenu(void) {
    char s[64]; s32 i, n = tapes(); f32 y = 78, x;
    panel("REPLAYS", 1, 340);
    for (i = 0; i < Q_COUNT; i++, y += 24) {
        s32 t = i == Q_FIRST ? tapePick[0] : tapePick[1], on = i == Q_PLAY ? running : trailOn; s[0] = 0;
        switch (i) {
        case Q_FIRST: if (n) { s32 k; for (k = 0; k < (s32)GAME && TRACK[k].n != TAPE[t].course; k++) {} sprintf(s, "%d  %s", t + 1, k < (s32)GAME ? TRACK[k].name : "?"); } else sprintf(s, "NONE ON THE DISC"); break;
        case Q_SECOND: if (fits(t)) sprintf(s, "%d  %s", t + 1, carName(TAPE[t].machine)); else sprintf(s, "NONE"); break;
        case Q_RATE: sprintf(s, "%s", RATES[rateAt]); break;
        case Q_CAM: sprintf(s, takes() < 2 ? "FIRST" : camTake ? "SECOND" : "FIRST"); break;
        case Q_SIZE: sprintf(s, "%d PERCENT", SIZE[sizeAt]); break;
        }
        row(y, i == vitem, QKIND[i], QLABEL[i], s, on);
        if (i == Q_TIME && takes() && (!peek || i == vitem)) { f32 yy = peek ? 433 : y; x = clock(330, yy, 0.8f, i == vitem ? &GOLD : &CYAN, now); if (i == vitem) tri(x + 9, yy + 6.5f, 6, 0xFFD628FF); }
    }
    if (peek) return;
    box(70, 298, 500, 1, 0x5ADCFF80);
    if (!n) { text(70, 308, &GOLD, 0.65f, 0, "ADD REPLAY FILES IN THE BUG CAM GX WINDOW,"); text(70, 326, &GOLD, 0.65f, 0, "THEN START THE GAME FROM THERE"); foot(356, V_NONE, 0); return; }
    if (vitem == Q_FIRST || !takes()) tapeLine(308, tapePick[0], take[0].m && take[0].tape == tapePick[0] ? &GREEN : &WHITE);
    else { Color c = {255, 200, 40, 0}; tapeLine(308, take[0].tape, &c); }
    if (vitem == Q_SECOND ? fits(tapePick[1]) : take[1].m != 0) tapeLine(326, vitem == Q_SECOND ? tapePick[1] : take[1].tape, vitem == Q_SECOND && !(take[1].m && take[1].tape == tapePick[1]) ? &WHITE : &CYAN);
    if (vitem == Q_FIRST && !(take[0].m && take[0].tape == tapePick[0])) { x = hint(70, 356, I_CLICK, 0, "PLAY IT"); x = hint(x, 356, I_SIDE, 0, "CHOOSE"); x = hint(x, 356, I_Y, I_X, "5 AT ONCE"); hint(x, 356, I_B, 0, "BACK"); }
    else if (vitem == Q_SECOND && take[0].m) { x = hint(70, 356, I_CLICK, 0, fits(tapePick[1]) ? "PLAY BOTH" : take[1].m ? "TAKE IT OUT" : "NONE"); x = hint(x, 356, I_SIDE, 0, "CHOOSE, SAME TRACK"); hint(x, 356, I_B, 0, "BACK"); }
    else if (vitem == Q_TIME) { x = hint(70, 356, I_SIDE, 0, "1 SECOND"); x = hint(x, 356, I_Y, I_X, "10 SECONDS"); hint(x, 356, I_B, 0, "BACK"); }
    else foot(356, QKIND[vitem], 0);
}
