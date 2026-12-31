/* Undo and redo for camera paths and checkpoint sizes, and what the mouse does in the world: pick, carry and size. Included by debugcam.c after gates.h. */
#define PAST 16 /* the largest track has 1081 checkpoints: 2 + 2 * 1081 bytes */
typedef struct { s32 gates, tag, at, sel; union { Path p; s8 g[2200]; } was; } Step; /* the state before a change; after an undo the state after it */
static Step past[PAST]; s32 pastAt, pastTop; static u32 pastBeat;
s32 gateSel = -1, aimGate = -1, aimKey = -1, grab; static f32 grabFar; static Vec grabOff; static s32 grabMoved, sizeX, sizeY; /* grab: 1 a path point is carried, 2 a checkpoint is sized */
static void swapStep(Step *h, s32 only) { /* trade places with the present state; only: just write the present down */
    s32 i, n;
    if (h->gates) {
        n = 2 + 2 * gateSum;
        for (i = 0; i < n; i++) { s8 now = i < 2 ? (s8)gateBig[i] : gateUp[(i - 2) >> 1][3 + (i & 1)], old = h->was.g[i]; h->was.g[i] = now; if (only) continue; if (i < 2) gateBig[i] = old; else gateUp[(i - 2) >> 1][3 + (i & 1)] = old; }
    } else {
        u32 *a = (u32 *)&h->was.p, *b = (u32 *)&paths[h->at]; s32 s = sel;
        for (i = 0; i < (s32)(sizeof(Path) / 4); i++) { u32 now = b[i]; if (!only) b[i] = a[i]; a[i] = now; }
        if (!only) { pathAt = h->at; sel = h->sel; if (sel >= paths[pathAt].n) sel = paths[pathAt].n ? paths[pathAt].n - 1 : 0; } h->sel = s;
    }
}
static void keep(s32 tag, s32 merge) { /* call this before a change. tag: below 1000 paths, from there on checkpoints. merge: one undo for many small steps in a row */
    s32 i, k; Step *h;
    if (tag >= 1000 && (!gateUp || 2 + 2 * gateSum > (s32)sizeof past[0].was.g)) return;
    if (merge && pastAt && pastAt == pastTop && past[pastAt - 1].tag == tag && beat - pastBeat < 60) { pastBeat = beat; return; }
    if (pastAt == PAST) { for (i = 1; i < PAST; i++) { u32 *a = (u32 *)&past[i - 1], *b = (u32 *)&past[i]; for (k = 0; k < (s32)(sizeof(Step) / 4); k++) a[k] = b[k]; } pastAt--; }
    h = &past[pastAt++]; pastTop = pastAt; pastBeat = beat; h->tag = tag; h->gates = tag >= 1000; h->at = pathAt; swapStep(h, 1);
}
static void undo(s32 back) {
    grab = 0; sure = 0;
    if (back ? !pastAt : pastAt == pastTop) { say(back ? "NOTHING TO UNDO" : "NOTHING TO REDO"); return; }
    if (back) swapStep(&past[--pastAt], 0); else swapStep(&past[pastAt++], 0);
    pastBeat = beat - 1000; say(back ? "UNDONE" : "DONE AGAIN");
}
static void aimReset(void) { pastAt = pastTop = grab = 0; gateSel = aimGate = aimKey = -1; }

static Vec ahead(void) { Vec f; f32 c = fcos(view.pitch); f.x = -fsin(view.yaw) * c; f.y = fsin(view.pitch); f.z = -fcos(view.yaw) * c; return f; }
static void aimClick(void) { /* before the camera moves: what the left button does to the thing under the cross */
    if (grab && !down(H_LEFT)) grab = 0;
    if (!tap(H_LEFT)) return;
    if (aimKey >= 0 && aimKey < paths[pathAt].n) {
        Vec d = less(paths[pathAt].k[aimKey].v.pos, view.pos), f = ahead();
        sel = aimKey; gateSel = -1; grabFar = inner(d, f); grabOff = less(d, along(less(d, d), f, grabFar)); grabMoved = 0; tell("KEYFRAME %d"); if (down(H_LEFT)) grab = 1;
    } else if (aimGate >= 0) { s32 r = 0, k = 0; gateSel = gatePick = aimGate; gateAt(gatePick, &r, &k); if (k) sprintf(line, "CHECKPOINT %d  BRANCH %d", r, k); else sprintf(line, "CHECKPOINT %d", r); say(line); sizeX = sizeY = 0; if (down(H_LEFT)) grab = 2; }
    else gateSel = -1;
}
static void sizeBy(s32 a, s32 d) { s8 *own = &gateUp[gateSel][3]; own[a] = (s8)sized(own[a] ? own[a] : gateBig[a], d); }
static void aimCarry(void) { /* after the camera moved */
    static View was; Vec f = ahead(), d; s32 i, a; f32 best = 1e12f;
    if (grab == 1) {
        Key *k = &paths[pathAt].k[sel];
        if (sel >= paths[pathAt].n) grab = 0;
        else {
            if (turned) grabFar = clamp(grabFar * clamp(1 + turned * 0.1f, 0.4f, 2), 6, 8000);
            if (!grabMoved && (turned || dist(&was.pos, &view.pos) > 0.05f || fabs_(wrap(was.yaw - view.yaw)) + fabs_(was.pitch - view.pitch) > 0.004f)) { keep(sel + 100, 0); grabMoved = 1; } /* a click alone moves nothing */
            if (grabMoved) note = 0; /* the hints instead */
            if (grabMoved) k->v.pos = along(along(view.pos, f, grabFar), grabOff, 1); else return;
        }
    } else if (grab == 2) {
        if (gateSel < 0 || gateSel >= gateSum || !gateUp) grab = 0;
        else {
            s32 did = 0; s8 *own = &gateUp[gateSel][3]; sizeX += moveX; sizeY -= moveY;
            for (a = 0; a < 2; a++) { s32 *m = a ? &sizeY : &sizeX; while (*m >= 24 || *m <= -24) { s32 q = *m > 0 ? 1 : -1; if (!did++) keep(1000 + gateSel, 1); sizeBy(a, q); *m -= q * 24; } }
            if (turned) { if (!did++) keep(1000 + gateSel, 1); for (i = turned; i; i += i > 0 ? -1 : 1) { sizeBy(0, i > 0 ? 1 : -1); sizeBy(1, i > 0 ? 1 : -1); } }
            if (did) { sprintf(line, "WIDTH %d  HEIGHT %d PERCENT", (own[0] ? own[0] : gateBig[0]) * 25, (own[1] ? own[1] : gateBig[1]) * 25); say(line); }
        }
    }
    was = view; if (grab) return;
    aimKey = -1; if (!showOn || !paths[pathAt].n || paths[pathAt].track != loaded) return;
    for (i = 0; i < paths[pathAt].n; i++) {
        f32 t, l, z; d = less(paths[pathAt].k[i].v.pos, view.pos); t = inner(d, f); if (t < 4) continue;
        z = clamp(t * 0.035f, 0.5f, 40); d = along(d, f, -t); l = root(inner(d, d)); if (l > z * 1.1f) continue; /* on the little camera */
        if (l / t < best) { best = l / t; aimKey = i; }
    }
}
static void aimText(void) { /* the cross, and what the mouse can do with the thing under it */
    s32 hit = grab || aimKey >= 0 || aimGate >= 0; u32 c = hit ? 0xFFD628FF : 0xFFFFFFFF; f32 x = 42; char s[40];
    if (!helpOn && !hit) return;
    { s32 i; for (i = 0; i < 2; i++) { f32 e = i ? 0 : 1.25f; u32 k = i ? c : 0x000614FF; box(306 - e, 239 - e, 9 + 2 * e, 2 + 2 * e, k); box(325 - e, 239 - e, 9 + 2 * e, 2 + 2 * e, k); box(319 - e, 226 - e, 2 + 2 * e, 9 + 2 * e, k); box(319 - e, 245 - e, 2 + 2 * e, 9 + 2 * e, k); } } /* with a dark edge, to be seen on anything */
    if (!helpOn || note || (!hit && gateSel < 0 && !pastAt)) return;
    if (grab == 2) return; /* its numbers are in the message */
    box(30, 322, 580, 27, 0x000614B4);
    if (grab == 1) { x = mouse(x, 336, 0, "MOVE IT"); mouse(x, 336, 2, "NEARER, FARTHER"); return; }
    if (aimKey >= 0) { sprintf(s, "POINT %d", aimKey + 1); x = mouse(x, 336, 4, s); x = mouse(x, 336, 4, "HOLD: MOVE IT"); }
    else if (aimGate >= 0) { x = mouse(x, 336, 4, "THIS CHECKPOINT"); x = mouse(x, 336, 4, "HOLD: SIZE"); }
    if (gateSel >= 0) x = cap(x, 336, "M", "ITS PAGE");
    if (pastAt) { x = cap(x, 336, "CTRL", 0); x += icon(I_Z, x, 336) + 3; text(x + 2, 331, &WHITE, 0.58f, 0, "UNDO"); }
}
