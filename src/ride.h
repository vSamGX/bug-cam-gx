/* The ride: a line round the whole track, made the way the run camera of GX Track Texture Studio makes its own, and one machine that drives along it.
   The line goes through the checkpoints of the track in memory, so it fits every track, also your own. Included by debugcam.c. */
#define SPOTS 2000
typedef struct { Vec p, up; f32 high; s16 row; u8 fork, hit, forks, reach, air; } Spot; /* middle of the road, the way up, how far the surface is above the line */
Spot *spot; static Vec *work; s32 spots, ridden, looped; f32 ridLen;
s32 machine = 6, driving = 1, driveAt = 10, lineOn = 1, eye, rideErr, freeNow; f32 rideAt;
static const char *const MACHINE[41] = {"RED GAZELLE", "WHITE CAT", "GOLDEN FOX", "IRON TIGER", "FIRE STINGRAY", "WILD GOOSE", "BLUE FALCON", "DEEP CLAW", "GREAT STAR", "LITTLE WYVERN", "MAD WOLF", "SUPER PIRANHA", "DEATH ANCHOR", "ASTRO ROBIN", "BIG FANG", "SONIC PHANTOM", "GREEN PANTHER", "HYPER SPEEDER", "SPACE ANGLER", "KING METEOR", "QUEEN METEOR", "TWIN NORITTA", "NIGHT THUNDER", "WILD BOAR", "BLOOD HAWK", "WONDER WASP", "MIGHTY TYPHOON", "MIGHTY HURRICANE", "CRAZY BEAR", "BLACK BULL", "FAT SHARK", "COSMIC DOLPHIN", "PINK SPIDER", "MAGIC SEAGULL", "SILVER RAT", "SPARK MOON", "BUNNY FLASH", "GROOVY TAXI", "ROLLING TURTLE", "RAINBOW PHOENIX", "DARK SCHNEIDER"};

static Vec along(Vec a, Vec d, f32 k) { a.x += d.x * k; a.y += d.y * k; a.z += d.z * k; return a; }
static Vec less(Vec a, Vec b) { return along(a, b, -1); }
static f32 inner(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec side(Vec a, Vec b) { Vec r; r.x = a.y * b.z - a.z * b.y; r.y = a.z * b.x - a.x * b.z; r.z = a.x * b.y - a.y * b.x; return r; }
static Vec unit(Vec a) { f32 l = root(inner(a, a)); Vec z = {0, 0, 0}; return l > 1e-6f ? along(z, a, 1 / l) : z; }
static s32 at(s32 i) { return looped ? (i % spots + spots) % spots : i < 0 ? 0 : i >= spots ? spots - 1 : i; }

/* average along the line, three times: a bell shape. field: 0 the place, 1 the way up, 2 the height */
static f32 *part(Spot *s, s32 field) { return field == 0 ? &s->p.x : field == 1 ? &s->up.x : &s->high; }
static void soften(s32 field, f32 reach) {
    s32 r, i, j, c, n = field == 2 ? 1 : 3, w = (s32)(reach / ridLen + 0.5f); if (w < 1) w = 1;
    for (r = 0; r < 3; r++) {
        for (i = 0; i < spots; i++) {
            f32 *mid = part(&spot[i], field), *o = &work[i].x, sum[3] = {0, 0, 0}; s32 wide = w;
            if (!looped) { if (wide > i) wide = i; if (wide > spots - 1 - i) wide = spots - 1 - i; } /* the two ends stay where they are */
            for (j = -wide; j <= wide; j++) { f32 *q = part(&spot[at(i + j)], field); for (c = 0; c < n; c++) sum[c] += q[c] - mid[c]; }
            for (c = 0; c < n; c++) o[c] = mid[c] + sum[c] / (2 * wide + 1);
        }
        for (i = 0; i < spots; i++) { f32 *q = part(&spot[i], field), *o = &work[i].x; for (c = 0; c < n; c++) q[c] = o[c]; }
    }
}
static Gate *branch(GateRow *r, const Vec *end, s32 *which) { /* at a fork the first piece is only the middle of the gap: take the branch that starts nearest to where the last one ended */
    s32 k, b = r->count > 1; if (end) for (k = b + 1; k < r->count; k++) if (dist(&r->gate[k].pos0, end) < dist(&r->gate[b].pos0, end) - 1) b = k;
    *which = b; return &r->gate[b];
}
static s32 ground(Spot *s, f32 from, f32 to) { /* the road's surface above or below the line */
    s32 rows[4], k, q; Vec a, b, n; f32 t;
    for (q = 0; q < 2; q++) {
        u32 mask = 0x880001 | (!q && s->fork < 4 ? 0x80000000u >> s->fork : 0);
        a = along(s->p, s->up, from); b = along(s->p, s->up, to); for (k = 0; k < 4; k++) rows[k] = s->row;
        if (fn_1_15578(&b, &a, &t, &n, mask, rows, s->forks, 0, 0, 0)) { f32 h = inner(less(b, s->p), s->up), half = s->reach - 15.0f; s->high = h; if (fabs_(h) < 45 || (fabs_(h) > half * 0.7f && fabs_(h) < half * 1.3f)) return 1; } /* the road, or the wall of a pipe; not something far below */
    }
    return 0;
}
static void baseFree(void), baseKeep(void), baseMake(void);
static void rideFree(void) { baseFree(); if (spot) { fn_1_46B4(__OSCurrHeap, work, FILE_, __LINE__); fn_1_46B4(__OSCurrHeap, spot, FILE_, __LINE__); } spot = 0; work = 0; spots = 0; }
static void rideLine(void) {
    Course *c = lbl_1_bss_3BE0; s32 i, k, which, n; f32 all = 0, next, gone = 0; Vec end, first; Gate *g; Frame *f = fn_1_14F04();
    rideFree(); rideAt = 0;
    spot = fn_1_45D0(__OSCurrHeap, SPOTS * sizeof(Spot), FILE_, __LINE__); work = fn_1_45D0(__OSCurrHeap, SPOTS * sizeof(Vec), FILE_, __LINE__);
    if (!spot || !work) { spot = 0; return; }
    baseMake(); looped = 0; ridLen = 16; if (!c || c->count < 2 || !c->rows) { baseKeep(); return; }
    for (i = 0; i < c->count; i++) { if (!c->rows[i].count) continue; g = branch(&c->rows[i], all > 0 ? &end : 0, &which); if (all > 0) all += dist(&end, &g->pos0); else first = g->pos0; all += dist(&g->pos0, &g->pos1); end = g->pos1; }
    looped = dist(&end, &first) < 1300; if (looped) all += dist(&end, &first);
    n = (s32)(all / 16); n = n < 100 ? 100 : n > SPOTS ? SPOTS : n; ridLen = all / (looped ? n : n - 1); next = 0; k = 0; end = first;
    lbl_8006DAEC();
    for (i = 0; i <= c->count && k < n; i++) { /* evenly spread; i == count closes the lap */
        s32 row = i % c->count, leg; if (!c->rows[row].count || (i == c->count && !looped)) continue;
        g = branch(&c->rows[row], i ? &end : 0, &which);
        for (leg = 0; leg < (i == c->count ? 1 : 2); leg++) { /* the gap to this piece, then the piece */
            Vec a = leg ? g->pos0 : end, b = leg ? g->pos1 : g->pos0; f32 l = dist(&a, &b);
            while (k < n && l > 0 && next <= gone + l) {
                f32 t = (next - gone) / l; Spot *s = &spot[k++]; const f32 *m; Vec x, z;
                s->p = along(a, less(b, a), t); s->row = row; fn_1_17920(row, leg ? t : 0, 0);
                which = fn_1_17A9C(&s->p); s->fork = which; m = f->at[which];
                x.x = m[0]; x.y = m[4]; x.z = m[8]; z.x = m[2]; z.y = m[6]; z.z = m[10]; s->up = unit(side(z, x)); /* bumpy pieces squash their own height, so not from the middle column */
                s->hit = 0; s->high = 0; s->air = !leg && l > 60; s->forks = c->rows[row].count > 1 ? c->rows[row].count - 1 : 1; if (s->forks > 4) s->forks = 4; { f32 w = g->width * 0.5f + 15; s->reach = (u8)(s32)(w < 40 ? 40 : w > 250 ? 250 : w); } next += ridLen;
            }
            gone += l;
        }
        end = g->pos1;
    }
    spots = k;
    soften(0, 71); soften(1, 40);
    for (i = n = 0; i < spots; i++) { f32 r = spot[i].reach; spot[i].up = unit(spot[i].up); spot[i].hit = !spot[i].air && (ground(&spot[i], 30, -r) || ground(&spot[i], r, 0)); if (!spot[i].hit) spot[i].high = 0; n += spot[i].hit; }
    if (n) for (i = 0; i < spots; i++) if (!spot[i].hit) { /* over a gap: between its two edges */
        s32 a = 1, b = 1; Spot *p, *q; while (a < spots && spot[at(i - a)].hit != 1) a++; while (b < spots && spot[at(i + b)].hit != 1) b++;
        p = &spot[at(i - a)]; q = &spot[at(i + b)]; spot[i].high = p->hit != 1 ? q->high : q->hit != 1 ? p->high : p->high + (q->high - p->high) * a / (a + b);
    }
    soften(2, 20);
    lbl_8006DB30(); rideErr = spots - n;
    OSReport("BUG CAM GX: ride of %d points, %d long, %s, %d without road\n", spots, (s32)all, looped ? "closed" : "open", spots - n);
    baseKeep();
}
/* the line at a distance from the start, raised above the road */
static Vec rideSpot(f32 d, f32 raise, Vec *up) {
    f32 x = d / ridLen; s32 i = (s32)x; Spot *a, *b; f32 u; Vec p, w;
    if (x < i) i--;
    u = x - i; a = &spot[at(i)]; b = &spot[at(i + 1)]; if (a == b) u = 0;
    p = along(a->p, less(b->p, a->p), u); w = unit(along(a->up, less(b->up, a->up), u)); if (up) *up = w;
    return along(p, w, raise + a->high + (b->high - a->high) * u);
}
static f32 rideAll(void) { return ridLen * (looped ? spots : spots - 1); }
extern s32 newCar;
static Machine *body; static void *carTasks; /* the first of one or two */
#include "route.h"
#include "replay.h"
#include "takes.h"
static void baseMake(void) { base = fn_1_45D0(__OSCurrHeap, SPOTS * sizeof(Spot), FILE_, __LINE__); }
static void baseFree(void) { if (base) fn_1_46B4(__OSCurrHeap, base, FILE_, __LINE__); base = 0; baseN = 0; }

/* ---------- the machine ---------- */
/* The game only cleans a machine up when it finds a texture file of its own. One from the garage has none: the race throws its whole memory away
   instead, here every one would stay behind (115 KB). An empty file, marked as not to be freed, makes the clean-up run. */
static void garageOwn(void) {
    static u32 none[8]; s32 i; none[3] = 1;
    for (i = 0; i < lbl_1_bss_6D84A; i++) { u8 *k = (u8 *)fn_1_868C0(i); if (k && ((MachineLook *)k)->flags & 0x04000000 && !*(void **)(k + 0x37C)) *(void **)(k + 0x37C) = none; }
}
static void carStop(void) { if (!body) return; garageOwn(); fn_1_85878(); fn_1_982C4(); fn_1_58854(); fn_1_435C(carTasks); fn_1_41A8(); body = 0; }
/* the game leaves a model out when a ball around it is outside the picture: the ball has to grow with the model */
static f32 *ball[2], ballWas[2];
static void sizeOn(void) {
    s32 i; f32 s = SIZE[sizeAt] / 100.0f; fn_1_55FC4(s > 1 ? s : 1);
    for (i = 0; i < 2; i++) {
        u8 *k = body && i < lbl_1_bss_6D84A ? (u8 *)fn_1_868C0(i) : 0; s32 l; Model *m = 0; ball[i] = 0; if (!k) continue; l = ((MachineLook *)k)->lod; if (l < 0 || l > 4) continue;
        if (((MachineLook *)k)->flags & 0x04000000) { u8 *q = *(u8 **)(k + 0x3A0); if (q && (q = *(u8 **)(q + 0x344 + 4 * l)) && (q = *(u8 **)(q + 8))) m = *(Model **)q; }
        else { Model **q = *(Model ***)(k + 0x334 + 12 * l); if (q) m = *q; }
        if (m) { ball[i] = &m->radius; ballWas[i] = m->radius; m->radius *= s > 1 ? s : 1; }
    }
}
static f32 flameSize; /* what the flames were made bigger by */
static void flames(void) { /* +0x24 is a flame's own size, set once when the machine is loaded. They are drawn later in the frame, with everything see-through. A very big machine gets smaller ones, or they hide it */
    u8 *q; f32 s = SIZE[sizeAt] / 100.0f, k = (s > 2.5f ? 2.5f + (s - 2.5f) / 3 : s) / flameSize; if (!lbl_1_bss_6EA04) return;
    if (k != 1) { for (q = *(u8 **)(lbl_1_bss_6EA04 + 4); q; q = *(u8 **)(q + 4)) *(f32 *)(q + 0x24) *= k; flameSize *= k; }
    BurnerDisp();
}
static void sizeOff(void) { s32 i; fn_1_55FC4(1); for (i = 1; i >= 0; i--) if (ball[i]) *ball[i] = ballWas[i]; }
static void carStart(void) { /* the track is open and drawTasks holds only the scenery */
    static MachineEntry e[2]; s32 i, n = takes() ? takes() : 1;
    if (!takes() && (machine < 0 || !spots)) return;
    if (!carTasks) { carTasks = fn_1_45D0(__OSCurrHeap, 0x173C, FILE_, __LINE__); fn_1_3CF0(carTasks, 0x80); }
    for (i = n - 1; i >= 0; i--) if (takes() && take[i].garage) { fn_80008BA8(fn_1_36AD0() + i * RECORD, take[i].garage, RECORD); if (i) fn_80008BA8(fn_1_36AD0(), take[i].garage, RECORD); } /* where the game looks for the parts of machine 50 + i */
    for (i = 0; i < n; i++) {
        s32 k = takes() ? TAPE[take[i].tape].machine : machine; if (k > 40) k = 50 + i;
        fn_1_80058(k, &e[i]); e[i].index = i; e[i].colour = 0x10 << (takes() ? TAPE[take[i].tape].colour & 3 : 0); e[i].kind = k; if (k > 40) fn_1_14F38C(&e[i], fn_1_36AD0() + i * RECORD);
    }
    fn_1_584D4(); fn_1_981C4(); fn_1_81834(0, -1, 0);
    body = fn_1_83070(carTasks, drawTasks, e, n); fn_1_82724(carTasks, drawTasks, e, n, 1);
    fn_1_435C(drawTasks); fn_1_3F8C("SizeOn", sizeOn, 0, 16); fn_1_3F8C("SizeOff", sizeOff, 0, 18);
    flameSize = 1; fn_1_435C(drawTasks); fn_1_3F8C("BurnerDisp", flames, 0, 21); fn_1_3F8C("CarCalcLight", CarCalcLight, lbl_1_data_2A92C[lbl_1_data_2B0D4[course(loaded)]], 16);
    freeNow = OSCheckHeap(__OSCurrHeap); OSReport("BUG CAM GX: machine %d, %d bytes free\n", machine, freeNow);
}
static void turn(void) { /* which way the nose points: along the line, but level in a jump that drops straight down */
    Vec up, d, f; f32 l; rideSpot(rideAt, 0, &up); d = unit(less(rideSpot(rideAt + 6, 0, 0), rideSpot(rideAt - 6, 0, 0)));
    f = along(d, up, -inner(d, up)); l = root(inner(f, f)); if (l > 0.6f) { facing = unit(f); return; }
    f = along(facing, up, -inner(facing, up)); if (inner(f, f) > 0.01f) facing = unit(f);
}
static void carStep(void) { /* once a frame: along the line, flat on the road */
    Vec up, p, f, r; f32 *m = (f32 *)lbl_801A6D00, v = driveAt * 100 / 216.0f; s32 i;
    if (takes()) {
        takeStep(); if (!body) return;
        for (i = 0; i < takes(); i++) { MachineLook *k = fn_1_868C0(i); s8 l; for (l = 0; l < 4 && !(k->levels >> l & 1); l++) {} k->lod = l; }
        fn_1_98230(); return;
    }
    routeStep(); if (!spots) return;
    if (driving && !(menuOpen && page != 2)) { rideAt += v; if (rideAt >= rideAll()) rideAt -= rideAll(); }
    turn(); carPos = rideSpot(rideAt, 0, &carUp);
    if (!body) return;
    p = rideSpot(rideAt, 0.6f, &up); f = facing; r = unit(side(f, up)); up = side(r, f);
    lbl_8006DAEC();
    m[0] = r.x; m[4] = r.y; m[8] = r.z; m[1] = up.x; m[5] = up.y; m[9] = up.z; m[2] = -f.x; m[6] = -f.y; m[10] = -f.z; m[3] = p.x; m[7] = p.y; m[11] = p.z;
    fn_1_22F90(body, 1); sizeModel(body, p);
    lbl_8006DB30();
    if (driving) { Vec z = {0, 0, 0}; body->speed = along(z, f, v); body->kmh = driveAt * 100; body->gas = 1; body->lean = 1; body->flame = driveAt * 0.5f; if (body->flame < 1.5f) body->flame = 1.5f; }
    { MachineLook *k = fn_1_868C0(0); s8 l; for (l = 0; l < 4 && !(k->levels >> l & 1); l++) {} k->lod = l; } /* only one: always in full detail */
    fn_1_98230();
}

static s32 carThere(void) { return takes() || spots; }

/* ---------- cameras that follow ---------- */
enum { E_FREE, E_RUN, E_BEHIND, E_FRONT, E_LEFT, E_RIGHT, E_ABOVE, E_LOW, E_WATCH, E_RIDE, E_COUNT };
static const char *const EYE[E_COUNT] = {"FREE CAMERA", "STUDIO RUN CAMERA", "BEHIND", "FRONT", "LEFT SIDE", "RIGHT SIDE", "ABOVE", "LOW AND CLOSE", "FREE, LOOK AT MACHINE", "FREE, RIDE ALONG"};
static View rel; /* ride along: the camera seen from the machine, flown and turned by hand */
static void relHome(void) { rel.pos.x = 0; rel.pos.y = 6; rel.pos.z = 18; rel.yaw = rel.roll = 0; rel.pitch = -0.12f; rel.fov = 60; halt(); }
static void look(Vec from, Vec dir, Vec up) { /* a view from a place, a direction and the way up */
    f32 sy, cy, sp, cp; Vec r, u;
    dir = unit(dir); view.pos = from; view.yaw = atan_(-dir.x, -dir.z); view.pitch = atan_(dir.y, root(dir.x * dir.x + dir.z * dir.z));
    sy = fsin(view.yaw); cy = fcos(view.yaw); sp = fsin(view.pitch); cp = fcos(view.pitch); r.x = cy; r.y = 0; r.z = -sy; u.x = sy * sp; u.y = cp; u.z = cy * sp;
    view.roll = atan_(-inner(up, r), inner(up, u));
}
static s32 follow(void) { /* 1: this camera has a place of its own */
    /*                         back, side, up; looked at: ahead, up */
    static const f32 AT[E_COUNT][5] = {{0}, {0}, {16, 0, 5, 14, 1}, {-20, 0, 4, 0, 1}, {2, -16, 3, 0, 1}, {2, 16, 3, 0, 1}, {4, 0, 45, 0, 0}, {9, 4, 1.2f, 10, 0.5f}, {0}, {0}};
    Vec up, p, f, r, c, t, w, a; const f32 *k = AT[eye]; f32 big = clamp(SIZE[sizeAt] / 100.0f, 0.5f, 10);
    if (!eye || !carThere()) return 0;
    p = carPos; up = carUp;
    if (eye == E_WATCH) { Vec y = {0, 1, 0}; look(view.pos, less(along(p, up, 1.5f), view.pos), y); return 0; }
    if (eye == E_RUN && takes()) { look(along(along(p, facing, -26 * big), up, 11 * big), along(facing, up, -0.16f), up); view.fov = 60; return 1; } /* the same place behind the machine, but along the way it went itself */
    if (eye == E_RUN) { /* 26 behind and 11 above the road, looking along the line and a little down, as in the Studio */
        c = rideSpot(rideAt - 26, 11, &w); a = rideSpot(rideAt + 45, 11, 0); f = unit(less(a, c)); w = along(w, facing, -inner(f, w)); w = unit(along(w, f, -inner(w, f))); look(c, along(f, w, -0.16f), w); view.fov = 60; return 1;
    }
    f = facing; r = unit(side(f, up)); up = side(r, f);
    if (eye == E_RIDE) {
        f32 sy = fsin(rel.yaw), cy = fcos(rel.yaw), sp = fsin(rel.pitch), cp = fcos(rel.pitch), sr = fsin(rel.roll), cr = fcos(rel.roll); Vec z = {0, 0, 0}, d, h, v;
        d = along(along(along(z, r, -sy * cp), up, sp), f, cy * cp); h = along(along(z, r, cy), f, sy); v = along(along(along(z, r, sy * sp), up, cp), f, -cy * sp);
        look(along(along(along(p, r, rel.pos.x), up, rel.pos.y), f, -rel.pos.z), d, along(along(z, v, cr), h, -sr)); view.fov = rel.fov; return 1;
    }
    c = along(along(along(p, f, -k[0] * big), r, k[1] * big), up, k[2] * big); t = along(along(p, f, k[3] * big), up, k[4] * big);
    look(c, less(t, c), eye == E_ABOVE ? f : up); return 1;
}

/* ---------- the line on the track ---------- */
static void rideDraw(f32 fov) {
    s32 i, j, n; Vec up, p, f, r;
    if (takes()) { trailDraw(fov); return; } /* a replay has its own line */
    if (!lineOn || !spots || playing) return;
    n = looped ? spots : spots - 1;
    debug_draw_begin(); set_perspective(fov, get_aspect_ratio(), 0.5f, 90000); GXLoadPosMtxImm(world, 0); fn_800728A8(1, 4, 5, 0); GXSetLineWidth(18, 0); fn_80074918(1, 3, 0);
    for (i = 0; i < n; i += 200) { s32 m = n - i > 200 ? 200 : n - i; GXBegin(0xB0, 0, m + 1); for (j = 0; j <= m; j++) { p = rideSpot((i + j) * ridLen, 0.7f, 0); dotv(&p, 0xFFC828FF); } }
    n = (s32)(rideAll() / 60);
    for (i = 0; i < n; i++) { /* arrow heads that point the way round */
        f32 d = i * 60.0f; Vec q; p = rideSpot(d, 0.7f, &up); if (dist(&p, &view.pos) > 2500) continue;
        f = unit(less(rideSpot(d + 8, 0.7f, 0), p)); r = side(f, up); GXBegin(0xA8, 0, 4);
        q = along(along(p, f, -5), r, 3.5f); dotv(&q, 0x5ADCFFFF); dotv(&p, 0x5ADCFFFF); dotv(&p, 0x5ADCFFFF); q = along(along(p, f, -5), r, -3.5f); dotv(&q, 0x5ADCFFFF);
    }
    GXSetLineWidth(6, 0); fn_80074918(1, 7, 0); debug_draw_end();
}

/* ---------- the menu page ---------- */
enum { R_CAR, R_WAY, R_SNAP, R_DRIVE, R_SPEED, R_EYE, R_SIZE, R_LINE, R_BACK, R_COUNT };
static const char *const RLABEL[R_COUNT] = {"MACHINE", "DRIVES ALONG", "LOW POINTS", "DRIVING", "SPEED", "CAMERA", "SIZE", "DRIVING LINE", "MACHINE TO START LINE"};
s32 ritem, pick = 6, newCar;
static void nextEye(s32 d) { s32 was = eye; eye = step(eye, d, E_COUNT); if (was && (eye == E_FREE || eye == E_WATCH)) { view.roll = 0; view.fov = 55; halt(); } if (eye) view.fov = 55; if (eye == E_RIDE) relHome(); }
static void rideKeys(Pad *p) {
    s32 b = keys(), d = b & RIGHT ? 1 : b & LEFT ? -1 : 0, ok = p->pressed.buttons & A;
    if (b & (UP | DOWN)) ritem = step(ritem, b & UP ? -1 : 1, R_COUNT);
    if (p->pressed.buttons & B) { page = 0; return; }
    switch (ritem) {
    case R_CAR: { s32 j = leap(p), q; for (q = 0; j && q < 5; q++) pick = step(pick + 1, j, 42) - 1; } if (d) pick = step(pick + 1, d, 42) - 1; if (ok) { if (pick != machine) { machine = pick; newCar = 3; } else menuOpen = 0; } break;
    case R_WAY: if (d || ok) { route = step(route, d ? d : 1, 9); if (route) { pathAt = (route - 1) & 3; sel = paths[pathAt].n ? paths[pathAt].n - 1 : 0; } } break;
    case R_SNAP: if (d || ok) snapOn ^= 1; break;
    case R_DRIVE: if (d || ok) driving ^= 1; break;
    case R_SPEED: driveAt = (s32)clamp(driveAt + d, 1, 30); break;
    case R_EYE: if (d || ok) nextEye(d ? d : 1); break;
    case R_SIZE: if (d) sizeAt = (s32)clamp(sizeAt + d, 0, N(SIZE) - 1); break;
    case R_LINE: if (d || ok) lineOn ^= 1; break;
    case R_BACK: if (ok) rideAt = 0; break;
    }
}
static void rideText(void) {
    static const u8 KIND[R_COUNT] = {V_LIST, V_LIST, V_SWITCH, V_SWITCH, V_LIST, V_LIST, V_LIST, V_SWITCH, V_DO};
    char s[64]; s32 i; f32 y = 78;
    panel("MACHINE", 1, takes() || !spots ? 312 : 292);
    for (i = 0; i < R_COUNT; i++, y += 24) {
        s[0] = 0;
        switch (i) {
        case R_CAR: sprintf(s, "%s", pick < 0 ? "NONE" : MACHINE[pick]); break;
        case R_WAY: if (!route) sprintf(s, "THE TRACK"); else sprintf(s, route > 4 ? "PATH %d%s" : "SHORTCUT %d%s", ((route - 1) & 3) + 1, routeOk ? "" : "  EMPTY"); break;
        case R_SNAP: sprintf(s, snapOn ? "ON THE ROAD" : "IN THE AIR"); break;
        case R_DRIVE: sprintf(s, driving ? "GO" : "STOPPED"); break;
        case R_SPEED: sprintf(s, "%d KM/H", driveAt * 100); break;
        case R_EYE: sprintf(s, "%s", EYE[eye]); break;
        case R_SIZE: sprintf(s, "%d PERCENT", SIZE[sizeAt]); break;
        }
        row(y, i == ritem, KIND[i], RLABEL[i], s, i == R_SNAP ? snapOn : i == R_DRIVE ? driving : lineOn);
    }
    if (peek) return;
    if (ritem == R_CAR && pick != machine) { f32 x = hint(70, 310, I_A, 0, "PUT IT ON THE TRACK"); x = hint(x, 310, I_Y, I_X, "5 AT ONCE"); hint(x, 310, I_B, 0, "BACK"); }
    else if (ritem == R_WAY && route) { f32 x = hint(70, 310, I_SIDE, 0, "CHANGE"); hint(x, 310, I_Z, 0, "FLY AND TAP TO PLACE POINTS"); }
    else foot(310, KIND[ritem], ritem == R_CAR ? 5 : 0);
    if (takes()) text(70, 330, &GOLD, 0.65f, 0, "A REPLAY IS OPEN: THIS MACHINE WAITS"); else if (!spots) text(70, 330, &GOLD, 0.65f, 0, "THIS TRACK HAS NO DRIVING LINE. PLACE A PATH");
}
