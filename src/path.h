/* Camera paths: keyframes, a smooth curve through them, playback, and the path drawn on the track. Included by debugcam.c. */
#define KEYS 32
#define PATHS 4
typedef struct { View v; f32 sec; } Key;               /* sec: time to the next keyframe */
typedef struct { Key k[KEYS]; s32 n, track; } Path;    /* a path belongs to the track it was made on */
static Path paths[PATHS];
s32 pathAt, sel, playing, playSeg, loopOn, straightOn, softOn = 1, showOn = 1;
f32 playT;
static s32 zUsed, sure;
static char line[64];
/* the game's font has no point */
static void tenths(char *s, f32 v) { s32 t = (s32)(v * 10 + 0.5f); if (t % 10) sprintf(s, "%d SEC %d TENTHS", t / 10, t % 10); else sprintf(s, "%d SEC", t / 10); }

#define P (&paths[pathAt])
static f32 wrap(f32 a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
static f32 root(f32 v) { union { f32 f; u32 i; } u; s32 i; if (v < 1e-12f) return 0; u.f = v; u.i = 0x1FBD1DF5 + (u.i >> 1); for (i = 0; i < 3; i++) u.f = 0.5f * (u.f + v / u.f); return u.f; }
static f32 dist(const Vec *a, const Vec *b) { f32 x = a->x - b->x, y = a->y - b->y, z = a->z - b->z; return root(x * x + y * y + z * z); }
static s32 legs(void) { return P->n < 2 ? 0 : loopOn ? P->n : P->n - 1; }
static f32 total(void) { f32 t = 0; s32 i; for (i = 0; i < legs(); i++) t += P->k[i].sec; return t; }

/* how fast one value changes at a keyframe: d0, h0 the step and time before it, d1, h1 after it. A value that stands still on either side stays still. */
static f32 slope(f32 d0, f32 h0, f32 d1, f32 h1) { return fabs_(d0) < 1e-4f || fabs_(d1) < 1e-4f ? 0 : (d0 / h0 * h1 + d1 / h1 * h0) / (h0 + h1); }
/* the camera at part u (0 to 1) of the way from keyframe i to the next */
static void sample(s32 i, f32 u, View *out) {
    s32 n = P->n, j = (i + 1) % n, before = i > 0 || loopOn, after = i + 2 < n || loopOn, c;
    const Key *a = &P->k[(i + n - 1) % n], *b = &P->k[i], *e = &P->k[j], *d = &P->k[(j + 1) % n];
    const f32 *A0 = &a->v.pos.x, *B0 = &b->v.pos.x, *E0 = &e->v.pos.x, *D0 = &d->v.pos.x; f32 *o = &out->pos.x, u2 = u * u, u3 = u2 * u, h = b->sec;
    for (c = 0; c < 7; c++) {
        f32 s0 = B0[c] - A0[c], s = E0[c] - B0[c], s1 = D0[c] - E0[c], m0, m1;
        if (c == 3 || c == 5) { s0 = wrap(s0); s = wrap(s); s1 = wrap(s1); } /* yaw and roll take the short way round */
        if (straightOn) { o[c] = B0[c] + s * u; continue; }
        m0 = before ? slope(s0, a->sec, s, h) : softOn ? 0 : s / h; m1 = after ? slope(s, h, s1, e->sec) : softOn ? 0 : s / h;
        o[c] = B0[c] + s * (3 * u2 - 2 * u3) + h * (m0 * (u3 - 2 * u2 + u) + m1 * (u3 - u2));
    }
    out->yaw = wrap(out->yaw); out->roll = wrap(out->roll); out->pitch = clamp(out->pitch, -1.55f, 1.55f); out->fov = clamp(out->fov, 3, 130);
}

static s32 mine(void) { /* may this path be changed here? */
    if (!P->n || P->track == loaded) return 1;
    say("THIS PATH IS FROM ANOTHER TRACK"); return 0;
}
static void tell(const char *f) { sprintf(line, f, sel + 1); say(line); }
static void addKey(void) { /* after the chosen one */
    s32 i, at = P->n ? sel + 1 : 0;
    if (!mine()) return;
    if (P->n >= KEYS) { say("THIS PATH IS FULL"); return; }
    for (i = P->n; i > at; i--) P->k[i] = P->k[i - 1];
    P->k[at].v = view; P->k[at].sec = 3;
    if (at && at < P->n) { P->k[at].sec = P->k[at - 1].sec *= 0.5f; if (P->k[at].sec < 0.1f) P->k[at].sec = P->k[at - 1].sec = 0.1f; } /* in between: the whole keeps its length */
    P->n++; P->track = loaded; sel = at; tell("KEYFRAME %d ADDED");
}
static void moveKey(void) { if (!mine()) return; if (!P->n) { say("NO KEYFRAMES YET"); return; } P->k[sel].v = view; tell("KEYFRAME %d MOVED HERE"); }
static void dropKey(void) {
    s32 i;
    if (!mine()) return;
    if (!P->n) { say("NO KEYFRAMES YET"); return; }
    tell("KEYFRAME %d DELETED");
    if (sel && sel < P->n - 1) P->k[sel - 1].sec += P->k[sel].sec;
    for (i = sel; i < P->n - 1; i++) P->k[i] = P->k[i + 1];
    P->n--; if (sel >= P->n) sel = P->n ? P->n - 1 : 0;
}
static void goKey(s32 d) {
    if (!mine()) return;
    if (!P->n) { say("NO KEYFRAMES YET"); return; }
    sel = step(sel, d, P->n); view = P->k[sel].v; halt(); tell("KEYFRAME %d");
}
static void addTime(f32 d) {
    if (!P->n || !mine()) return;
    P->k[sel].sec = clamp(P->k[sel].sec + d, d > 0 && P->k[sel].sec < 0.45f ? 0.5f : 0.1f, 60);
    tenths(line, P->k[sel].sec); say(line);
}
static void scaleTime(f32 d) {
    f32 t = total(), k; s32 i;
    if (t <= 0 || !mine()) return;
    k = clamp(t + d, 0.1f * legs(), 60.0f * legs()) / t;
    for (i = 0; i < P->n; i++) P->k[i].sec = clamp(P->k[i].sec * k, 0.1f, 60);
}
static void evenSpeed(void) { /* the same total time, shared out by distance */
    static f32 len[KEYS]; f32 t = total(), all = 0; s32 i, j;
    if (!legs()) { say("ADD AT LEAST TWO KEYFRAMES"); return; }
    if (!mine()) return;
    for (i = 0; i < legs(); i++) {
        View a = P->k[i].v, b; len[i] = 0;
        for (j = 1; j <= 12; j++) { sample(i, j / 12.0f, &b); len[i] += dist(&a.pos, &b.pos); a = b; }
        all += len[i];
    }
    if (all < 0.01f) return;
    for (i = 0; i < legs(); i++) P->k[i].sec = clamp(t * len[i] / all, 0.1f, 60);
    say("SPEED EVENED OUT");
}
static void play(void) {
    if (!mine()) return;
    if (!legs()) { say("ADD AT LEAST TWO KEYFRAMES"); return; }
    playing = 1; playSeg = 0; playT = 0; menuOpen = 0; note = 0; view = P->k[0].v; halt();
}
static void playStep(Pad *p) {
    if (p->pressed.buttons & (A | B | START)) { playing = 0; halt(); return; }
    playT += 1 / 60.0f;
    while (playT >= P->k[playSeg].sec) {
        playT -= P->k[playSeg].sec;
        if (++playSeg >= legs()) { playSeg = 0; if (!loopOn) { playing = 0; view = P->k[P->n - 1].v; sel = P->n - 1; halt(); return; } }
    }
    sample(playSeg, playT / P->k[playSeg].sec, &view);
}
static void pathFor(s32 t) { /* a track was opened: take a path that belongs to it, else an empty one */
    s32 i; playing = sel = 0;
    if (P->n && P->track == t) return;
    for (i = 0; i < PATHS; i++) if (paths[i].n && paths[i].track == t) { pathAt = i; return; }
    for (i = 0; i < PATHS; i++) if (!paths[i].n) { pathAt = i; return; }
}
/* Z alone: add a keyframe (when let go). Z held: a second set of buttons. Returns 1 while Z is held. */
static s32 zKeys(Pad *p) {
    s32 b = p->pressed.buttons;
    if (b & Z) zUsed = 0;
    if (p->held.buttons & Z) {
        if (b & (A | B | X | Y | LEFT | RIGHT | UP | DOWN)) zUsed = 1;
        if (b & A) play();
        else if (b & B) dropKey();
        else if (b & X) moveKey();
        else if (b & Y) { showOn ^= 1; say(showOn ? "PATH SHOWN" : "PATH HIDDEN"); }
        else if (b & LEFT) goKey(-1);
        else if (b & RIGHT) goKey(1);
        else if (b & UP) addTime(0.5f);
        else if (b & DOWN) addTime(-0.5f);
        return 1;
    }
    if (p->released.buttons & Z && !zUsed) addKey();
    return 0;
}

/* ---------- the menu page ---------- */
enum { K_PLAY, K_SLOT, K_SEL, K_ADD, K_MOVE, K_DEL, K_SEC, K_ALL, K_EVEN, K_STYLE, K_SOFT, K_LOOP, K_SHOW, K_CLEAR, K_COUNT };
static const char *const KLABEL[K_COUNT] = {"PLAY PATH", "PATH", "KEYFRAME", "ADD KEYFRAME HERE", "MOVE KEYFRAME HERE", "DELETE KEYFRAME", "SECONDS TO THE NEXT", "SECONDS IN TOTAL", "EVEN OUT THE SPEED", "PATH SHAPE", "SOFT START AND STOP", "REPEAT", "SHOW PATH", "DELETE WHOLE PATH"};
s32 kitem;
static void pathKeys(Pad *p) {
    s32 b = keys(), d = b & RIGHT ? 1 : b & LEFT ? -1 : 0, ok = p->pressed.buttons & A;
    if (b & (UP | DOWN)) { kitem = step(kitem, b & UP ? -1 : 1, K_COUNT); sure = 0; }
    if (p->pressed.buttons & B) { page = sure = 0; return; }
    switch (kitem) {
    case K_PLAY: if (ok) play(); break;
    case K_SLOT: if (d) { pathAt = step(pathAt, d, PATHS); sel = 0; } break;
    case K_SEL: if (d) goKey(d); else if (ok) goKey(0); break;
    case K_ADD: if (ok) addKey(); break;
    case K_MOVE: if (ok) moveKey(); break;
    case K_DEL: if (ok) dropKey(); break;
    case K_SEC: if (d) addTime(d * 0.5f); break;
    case K_ALL: if (d) scaleTime(d); break;
    case K_EVEN: if (ok) evenSpeed(); break;
    case K_STYLE: if (d || ok) straightOn ^= 1; break;
    case K_SOFT: if (d || ok) softOn ^= 1; break;
    case K_LOOP: if (d || ok) loopOn ^= 1; break;
    case K_SHOW: if (d || ok) showOn ^= 1; break;
    case K_CLEAR: if (ok) { if (sure) { P->n = sel = sure = 0; say("PATH DELETED"); } else if (P->n) sure = 1; } break;
    }
}
static void pathText(void) {
    static const char *const FOOT[K_COUNT] = {"A: PLAY   A OR B STOPS IT", "LEFT RIGHT: CHOOSE", "LEFT RIGHT: LOOK THROUGH IT", "A: ADD AFTER THE CHOSEN ONE", "A: PUT THE CHOSEN ONE HERE", "A: DELETE THE CHOSEN ONE", "LEFT RIGHT: CHANGE", "LEFT RIGHT: CHANGE", "A: SAME SPEED ALL THE WAY", "LEFT RIGHT: CHANGE", "LEFT RIGHT: CHANGE", "LEFT RIGHT: CHANGE", "LEFT RIGHT: CHANGE", "A: DELETE"};
    char s[64]; s32 i; f32 y = 90;
    text(70, 60, &GOLD, 1, 0, "CAMERA PATH");
    for (i = 0; i < K_COUNT; i++, y += 21.5f) {
        s[0] = 0;
        switch (i) {
        case K_SLOT: sprintf(s, "%d  %s", pathAt + 1, !P->n ? "EMPTY" : P->track == loaded ? "" : nameOf(P->track)); break;
        case K_SEL: if (P->n) sprintf(s, "%d OF %d", sel + 1, P->n); else sprintf(s, "NONE"); break;
        case K_SEC: if (P->n && (loopOn || sel < P->n - 1)) tenths(s, P->k[sel].sec); else sprintf(s, P->n ? "LAST ONE" : ""); break;
        case K_ALL: if (legs()) tenths(s, total()); break;
        case K_STYLE: sprintf(s, straightOn ? "STRAIGHT" : "SMOOTH"); break;
        case K_SOFT: sprintf(s, softOn ? "ON" : "OFF"); break;
        case K_LOOP: sprintf(s, loopOn ? "ON" : "OFF"); break;
        case K_SHOW: sprintf(s, showOn ? "ON" : "OFF"); break;
        case K_CLEAR: if (sure) sprintf(s, "PRESS A AGAIN"); break;
        }
        text(70, y, i == kitem ? &GOLD : &WHITE, 0.75f, 0, KLABEL[i]); text(340, y, i == kitem ? &GOLD : &CYAN, 0.75f, 0, s);
    }
    sprintf(line, "%s   B: BACK", FOOT[kitem]); text(70, 400, &GREY, 0.65f, 0, line);
}

/* ---------- lines in the world ---------- */
static f32 world[12]; /* the scene's camera matrix: rows right, up, back */
#define FIFO (*(volatile union { f32 f; u32 w; } *)0xCC008000)
static void dot(f32 x, f32 y, f32 z, u32 c) { FIFO.f = x; FIFO.f = y; FIFO.f = z; FIFO.w = c; }
static void dotv(const Vec *v, u32 c) { dot(v->x, v->y, v->z, c); }
static void keepCamera(void) { s32 i; const f32 *m = (const f32 *)(lbl_801A6D00 + 48); for (i = 0; i < 12; i++) world[i] = m[i]; }
static void number(const Vec *at, f32 size, s32 n, u32 c) { /* seven-segment digits that face the camera */
    static const u8 SEG[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    static const s8 E[7][4] = {{0, 2, 1, 2}, {1, 2, 1, 1}, {1, 1, 1, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}, {0, 1, 0, 2}, {0, 1, 1, 1}};
    s32 many = n > 999 ? 3 : n > 99 ? 2 : n > 9, q, i, j, ten = many == 3 ? 1000 : many == 2 ? 100 : many ? 10 : 1;
    for (q = 0; q <= many; q++, ten /= 10) {
        s32 bits = SEG[n / ten % 10]; f32 x0 = q * 1.5f - many * 0.75f - 0.5f;
        for (i = 0; i < 7; i++) if (bits >> i & 1) {
            GXBegin(0xA8, 0, 2);
            for (j = 0; j < 4; j += 2) { f32 x = (x0 + E[i][j]) * size, y = (E[i][j + 1] + 1.6f) * size; dot(at->x + world[0] * x + world[4] * y, at->y + world[1] * x + world[5] * y, at->z + world[2] * x + world[6] * y, c); }
        }
    }
}
static void marker(const View *v, s32 n, s32 on) { /* a small camera that looks where the keyframe looks */
    f32 d = dist(&v->pos, &view.pos), z = clamp(d * 0.035f, 0.5f, 40), sy = fsin(v->yaw), cy = fcos(v->yaw), sp = fsin(v->pitch), cp = fcos(v->pitch), sr = fsin(v->roll), cr = fcos(v->roll), w = z * 0.62f, h = z * 0.45f;
    Vec r = {cy, 0, -sy}, u = {sy * sp, cp, cy * sp}, R1, U1, q[4]; s32 i; u32 c = on ? 0xFFC828FF : 0x5ADCFFFF;
    if (d < 4) return; /* standing in it */
    R1.x = r.x * cr + u.x * sr; R1.y = r.y * cr + u.y * sr; R1.z = r.z * cr + u.z * sr;
    U1.x = u.x * cr - r.x * sr; U1.y = u.y * cr - r.y * sr; U1.z = u.z * cr - r.z * sr;
    for (i = 0; i < 4; i++) {
        f32 a = i == 1 || i == 2 ? w : -w, b = i > 1 ? -h : h;
        q[i].x = v->pos.x - sy * cp * z + R1.x * a + U1.x * b; q[i].y = v->pos.y + sp * z + R1.y * a + U1.y * b; q[i].z = v->pos.z - cy * cp * z + R1.z * a + U1.z * b;
    }
    GXBegin(0xA8, 0, 16);
    for (i = 0; i < 4; i++) { dotv(&v->pos, c); dotv(&q[i], c); dotv(&q[i], c); dotv(&q[(i + 1) & 3], c); }
    number(&v->pos, z * 0.4f, n, c);
}
extern s32 route, routeOk, lineOn;
static void pathDraw(f32 fov) {
    s32 i, j;
    if (!showOn || playing || !P->n || P->track != loaded) return;
    debug_draw_begin(); set_perspective(fov, get_aspect_ratio(), 0.1f, 90000); GXLoadPosMtxImm(world, 0);
    fn_800728A8(1, 4, 5, 0); GXSetLineWidth(14, 0);
    if (!(route && routeOk && lineOn && ((route - 1) & 3) == pathAt)) for (j = 0; j < 2; j++) { /* not when the machine's line already shows it; faint through walls, then bright where it can be seen */
        fn_80074918(1, j ? 3 : 7, 0);
        for (i = 0; i < legs(); i++) {
            s32 k; GXBegin(0xB0, 0, 17);
            for (k = 0; k <= 16; k++) { View v; sample(i, k / 16.0f, &v); dotv(&v.pos, j ? 0xFFFFFFFF : 0xFFFFFF50); }
        }
    }
    fn_80074918(1, 7, 0);
    for (i = 0; i < P->n; i++) marker(&P->k[i].v, i + 1, i == sel);
    GXSetLineWidth(6, 0); debug_draw_end();
}
#undef P
