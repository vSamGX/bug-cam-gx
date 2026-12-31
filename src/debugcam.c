/* Bug Cam GX: a start menu and a track viewer with a free camera, in the game's unused "testmode" program (scene 11). */
#include "game.h"
#define N(a) (sizeof(a) / sizeof *(a))
#define FILE_ "debugcam.c"
enum { SUB_START = 0x34, SUB_VIEW = 0x3A };

u32 beat; /* counts frames */
static void *calcTasks, *drawTasks, *lightBuf;
static const Color WHITE = {255, 255, 255, 0}, GOLD = {255, 214, 40, 0}, GREY = {150, 165, 185, 0}, CYAN = {90, 220, 255, 0};

/* ---------- text ---------- */
static void text(f32 x, f32 y, const Color *c, f32 size, int align, const char *s) {
    fn_1_49410(); fn_1_494DC(5); fn_1_4955C(size, size); fn_1_495C8(align); fn_1_495FC(); fn_1_4954C(0.02f);
    fn_1_49514(c); fn_1_496FC(x, y); fn_1_4A0D8(s);
}

/* ---------- maths ---------- */
#define PI 3.14159265f
static f32 fsin(f32 a) {
    f32 b;
    while (a > PI) a -= 2 * PI;
    while (a < -PI) a += 2 * PI;
    if (a > PI / 2) a = PI - a;
    if (a < -PI / 2) a = -PI - a;
    b = a * a;
    return a * (1 + b * (-1 / 6.0f + b * (1 / 120.0f + b * (-1 / 5040.0f + b / 362880.0f))));
}
static f32 fcos(f32 a) { return fsin(a + PI / 2); }
static f32 fabs_(f32 a) { return a < 0 ? -a : a; }
static f32 clamp(f32 v, f32 lo, f32 hi) { return v < lo ? lo : v > hi ? hi : v; }
static f32 atan_(f32 y, f32 x) { /* angle of (x, y), good to about 0.001 */
    f32 ax = fabs_(x), ay = fabs_(y), m = ax > ay ? ax : ay, q, s, r;
    if (m < 1e-6f) return 0;
    q = (ax < ay ? ax : ay) / m; s = q * q;
    r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * q + q;
    if (ay > ax) r = PI / 2 - r;
    if (x < 0) r = PI - r;
    return y < 0 ? -r : r;
}
static f32 stick(s32 v) { /* small dead zone, gentle near the middle */
    f32 a = clamp(v / 60.0f, -1, 1), b = fabs_(a);
    if (b < 0.12f) return 0;
    b = (b - 0.12f) / 0.88f; b *= b;
    return a < 0 ? -b : b;
}

/* ---------- tracks: only the ones that are on the disc ---------- */
static const struct { u8 n; const char *venue, *name; } TRACK[] = {
    {1, "MUTE CITY", "TWIST ROAD"}, {16, "CASINO PALACE", "SPLIT OVAL"}, {26, "SAND OCEAN", "SURFACE SLIDE"}, {8, "LIGHTNING", "LOOP CROSS"}, {5, "AEROPOLIS", "MULTIPLEX"},
    {14, "BIG BLUE", "DRIFT HIGHWAY"}, {13, "PORT TOWN", "LONG PIPE"}, {11, "GREEN PLANT", "MOBIUS RING"}, {7, "PORT TOWN", "AERO DIVE"}, {3, "MUTE CITY", "SERIAL GAPS"},
    {15, "FIRE FIELD", "CYLINDER KNOT"}, {10, "GREEN PLANT", "INTERSECTION"}, {29, "CASINO PALACE", "DOUBLE BRANCHES"}, {9, "LIGHTNING", "HALF PIPE"}, {27, "BIG BLUE", "ORDEAL"},
    {24, "COSMO TERMINAL", "TRIDENT"}, {25, "SAND OCEAN", "LATERAL SHIFT"}, {17, "FIRE FIELD", "UNDULATION"}, {21, "AEROPOLIS", "DRAGON SLOPE"}, {28, "PHANTOM ROAD", "SLIM-LINE SLITS"},
    {31, "AEROPOLIS", "SCREW DRIVE"}, {32, "OUTER SPACE", "METEOR STREAM"}, {33, "PORT TOWN", "CYLINDER WAVE"}, {34, "LIGHTNING", "THUNDER ROAD"}, {35, "GREEN PLANT", "SPIRAL"},
    {36, "MUTE CITY", "SONIC OVAL"},
    {37, "STORY", "CHAPTER 1"}, {38, "STORY", "CHAPTER 2"}, {39, "STORY", "CHAPTER 3"}, {40, "STORY", "CHAPTER 4"}, {41, "STORY", "CHAPTER 5"},
    {42, "STORY", "CHAPTER 6"}, {43, "STORY", "CHAPTER 7"}, {44, "STORY", "CHAPTER 8"}, {45, "STORY", "CHAPTER 9"}, {49, "INTERVIEW", "STAGE 49"}, {50, "MUTE CITY", "STAGE 50"},
};

/* edits made with GX Track Texture Studio: tools/pack.py fills this in and puts their files in gxs01, gxs02 ... on the disc */
typedef struct { u8 n, back; char name[30]; } Extra;
Extra EXTRA[64] = {{0xFF, 0, ""}};
#define GAME N(TRACK)
static s32 extras(void) { s32 i = 0; while (i < (s32)N(EXTRA) && EXTRA[i].n && EXTRA[i].n != 0xFF) i++; return i; }
static s32 tracks(void) { return GAME + extras(); }
static s32 course(s32 i) { return i < (s32)GAME ? TRACK[i].n : EXTRA[i - GAME].n; }
static const char *nameOf(s32 i) { return i < (s32)GAME ? TRACK[i].name : EXTRA[i - GAME].name; }
static const char *venueOf(s32 i) { return i < (s32)GAME ? TRACK[i].venue : "MY TRACK"; }
static void folder(const char *s) { s32 i; for (i = 0; i < 5; i++) STAGE_DIR[i] = COLI_DIR[i] = s[i]; }

/* ---------- camera ---------- */
typedef struct { Vec pos; f32 yaw, pitch, roll, fov; } View;
View view, saved[4], start;
static u8 savedOn[4]; extern s32 eye;
static Vec speedNow; static f32 yawNow, pitchNow, rollNow, zoomNow;
static const f32 SPEED[] = {0.15f, 0.5f, 1.5f, 4, 10, 25, 60, 150};
s32 menuOpen, helpOn; static s32 track, loaded, wanted, speedAt, turnAt, slot, item, smoothOn, invertOn, movingOn, infoOn, note; s32 page; static const char *noteText;

static void say(const char *s) { noteText = s; note = 120; }
static void apply(void) {
    f32 c = fcos(view.pitch); CamState *s = &camera_state;
    s->pos = view.pos;
    s->at.x = view.pos.x - fsin(view.yaw) * c * 100; s->at.y = view.pos.y + fsin(view.pitch) * 100; s->at.z = view.pos.z - fcos(view.yaw) * c * 100;
    s->fov = view.fov; s->roll = (s16)(s32)(view.roll * (32768 / PI));
}
static void halt(void) { speedNow.x = speedNow.y = speedNow.z = 0; yawNow = pitchNow = rollNow = zoomNow = 0; }
static void home(void) { view = start; halt(); }
static void findStart(void) {
    Course *c = lbl_1_bss_3BE0;
    start.pos.x = start.pos.z = 0; start.pos.y = 50; start.yaw = start.pitch = start.roll = 0; start.fov = 55;
    if (c && c->count && c->rows && c->rows[0].count) {
        Gate *g = c->rows[0].gate; /* the first plane's direction points back along the track or forward: use the way to its end */
        Vec d; f32 l;
        d.x = g->pos1.x - g->pos0.x; d.z = g->pos1.z - g->pos0.z; l = fabs_(d.x) + fabs_(d.z);
        start.yaw = l > 0.01f ? atan_(-d.x, -d.z) : 0;
        start.pos = g->pos0; if (course(loaded) == 33) start.pos.y = 0; /* Cylinder Wave: the road is the outside of a pipe and its line runs through the middle */
        start.pos.y += 14;
        start.pos.x += fsin(start.yaw) * 45; start.pos.z += fcos(start.yaw) * 45; start.pitch = -0.1f;
    }
}
#include "input.h"
static f32 ease(f32 now, f32 to) { return smoothOn ? now + (to - now) * 0.12f : to; }
static void fly(Pad *p, Axes *a, s32 z) { /* z: Z is held and has the buttons */
    f32 v = SPEED[speedAt], turn = 0.012f * (turnAt + 1) * clamp(view.fov / 55, 0.05f, 1.5f), sy = fsin(view.yaw), cy = fcos(view.yaw), sp = fsin(view.pitch), cp = fcos(view.pitch), f, s, u;
    f = stick(a->stickY) * v; s = stick(a->stickX) * v; u = (clamp((a->triggerR - 20) / 120.0f, 0, 1) - clamp((a->triggerL - 20) / 120.0f, 0, 1)) * v;
    speedNow.x = ease(speedNow.x, -sy * cp * f + cy * s); speedNow.y = ease(speedNow.y, sp * f + u); speedNow.z = ease(speedNow.z, -cy * cp * f - sy * s);
    yawNow = ease(yawNow, -stick(a->substickX) * turn); pitchNow = ease(pitchNow, stick(a->substickY) * turn * (invertOn ? -1 : 1));
    rollNow = ease(rollNow, z ? 0 : p->held.buttons & LEFT ? 0.02f : p->held.buttons & RIGHT ? -0.02f : 0);
    zoomNow = ease(zoomNow, z ? 0 : p->held.buttons & UP ? -0.012f : p->held.buttons & DOWN ? 0.012f : 0);
    view.pos.x += speedNow.x; view.pos.y += speedNow.y; view.pos.z += speedNow.z;
    view.yaw += yawNow; if (view.yaw > PI) view.yaw -= 2 * PI; if (view.yaw < -PI) view.yaw += 2 * PI;
    view.pitch = clamp(view.pitch + pitchNow, -1.55f, 1.55f);
    view.roll += rollNow; if (view.roll > PI) view.roll -= 2 * PI; if (view.roll < -PI) view.roll += 2 * PI;
    view.fov = clamp(view.fov * (1 + zoomNow), 3, 130);
    if (z) return;
    if (p->pressed.buttons & Y && speedAt < (s32)N(SPEED) - 1) { speedAt++; say(0); }
    if (p->pressed.buttons & X && speedAt > 0) { speedAt--; say(0); }
    if (p->pressed.buttons & B) { view.roll = 0; view.fov = 55; rollNow = zoomNow = 0; say(eye ? "FREE CAMERA" : "LEVEL AND NORMAL ZOOM"); if (eye) { eye = 0; halt(); } }
}

static s32 step(s32 v, s32 d, s32 n) { v += d; return v < 0 ? n - 1 : v >= n ? 0 : v; }
static s32 keys(void) { /* d-pad, or the stick with a repeat of its own */
    static s32 was, hold; Axes *a = axes(); s32 k = a->stickX > 40 ? RIGHT : a->stickX < -40 ? LEFT : a->stickY > 40 ? UP : a->stickY < -40 ? DOWN : 0, go = 0;
    if (k != was) { was = k; hold = 0; go = k; } else if (k && ++hold > 20 && hold % 5 == 0) go = k;
    return pad()->repeat.buttons | go;
}
#include "ui.h"
#include "path.h"
#include "ride.h"
#include "gates.h"
#include "undo.h"
#include "progress.h"
#include "hazards.h"

/* ---------- viewer ---------- */
enum { M_TRACK, M_RIDE, M_TAKES, M_GATES, M_PATH, M_SET, M_SAVE, M_LOAD, M_HOME, M_LEAVE, M_COUNT };
static const char *const LABEL[M_COUNT] = {"TRACK", "MACHINE", "REPLAYS", "MARKERS", "CAMERA PATH", "SETTINGS", "SAVE VIEW", "GO TO VIEW", "CAMERA TO START LINE", "LEAVE TRACK VIEWER"};
static const u8 KIND[M_COUNT] = {V_LIST, V_SUB, V_SUB, V_SUB, V_SUB, V_SUB, V_LIST, V_LIST, V_DO, V_DO};
enum { T_SPEED, T_TURN, T_SMOOTH, T_INVERT, T_MOVING, T_WIDE, T_INFO, T_HELP, T_HANDS, T_COUNT };
static const char *const TLABEL[T_COUNT] = {"FLYING SPEED", "TURNING SPEED", "SMOOTH MOVEMENT", "INVERT LOOK", "MOVING SCENERY", "WIDESCREEN", "POSITION NUMBERS", "BUTTON HELP", "CONTROLS"};
s32 titem;

/* the same light as in a race on this course */
static void lights(void) {
    s32 n = course(loaded); void *l = n == 5 || n == 0x15 ? lbl_1_data_1EA28 : lbl_1_data_2A8D8[lbl_1_data_2B0D4[n]];
    if (l) GameCalcLight(l); else fn_80074CF4(0.6f, 0.6f, 0.6f);
}
static void scenery(void) { /* the order is the one of a race; the machine goes between these */
    fn_1_435C(calcTasks); fn_1_41A8(); fn_1_3F8C("StageCalc", StageCalc, 0, 21); fn_1_3F8C("BackGroundCalc", BackGroundCalc, 0, 23);
    fn_1_435C(drawTasks); fn_1_41A8();
    fn_1_3F8C("LightMain", LightMain, lightBuf, 3); fn_1_3F8C("FogMain", FogMain, 0, 4); fn_1_3F8C("DebugCamLight", lights, 0, 5); fn_1_3F8C("StageDisp", StageDisp, 0, 7);
    fn_1_3F8C("BackGroundDisp", BackGroundDisp, 0, 10); fn_1_3F8C("DebugCamLight2", lights, 0, 24); fn_1_3F8C("DrawOrdSys", DrawOrdSys, 0, 25); fn_1_3F8C("FogOff", FogOff, 0, 29);
}
static void carSet(void) { carStop(); scenery(); minesTasks(); carStart(); }
static void openTrack(void) {
    s32 i;
    s32 n = course(track); char **back = &lbl_1_data_2AF74[lbl_1_data_2B0D4[n]], *own = *back;
    if (takes() && TAPE[take[0].tape].course != n) takesFree(); carStop(); minesStop(); rideFree(); gatesFree(); if (loaded >= 0) { fn_1_79100(); loaded = -1; }
    if (track >= (s32)GAME) {
        char dir[8]; static char bg[24];
        sprintf(dir, "gxs%02d", track - GAME + 1); folder(dir);
        if (EXTRA[track - GAME].back) { sprintf(bg, "../%s/bg", dir); *back = bg; }
    }
    fn_1_7ACDC(n); *back = own; folder("stage"); loaded = track; findStart(); home(); apply();
    for (i = 0; i < 4; i++) savedOn[i] = 0;
    pathFor(loaded); rideLine(); routeStep(); gatesFind(); hazardsFind(); aimReset(); carSet(); pick = machine; runBack();
    OSReport("BUG CAM GX: track %d\n", n);
}
static void menuKeys(Pad *p) {
    s32 b = keys(), d = b & RIGHT ? 1 : b & LEFT ? -1 : 0, ok = p->pressed.buttons & A, q, j = leap(p);
    if (b & UP) item = step(item, -1, M_COUNT);
    if (b & DOWN) item = step(item, 1, M_COUNT);
    if (p->pressed.buttons & B) menuOpen = 0;
    switch (item) {
    case M_TRACK: if (d) track = step(track, d, tracks()); for (q = 0; j && q < 5; q++) track = step(track, j, tracks()); if (ok && track != loaded) wanted = 3; else if (ok) menuOpen = 0; break;
    case M_RIDE: if (ok || d > 0) { page = 2; pick = machine; } break;
    case M_TAKES: if (ok || d > 0) { page = 5; if (take[0].m) tapePick[0] = take[0].tape; tapePick[1] = take[1].m ? take[1].tape : -1; if (!take[0].m) for (q = 0; q < tapes(); q++) if (TAPE[q].course == course(loaded)) { tapePick[0] = q; break; } } break;
    case M_GATES: if (ok || d > 0) { page = 3; if (gateSel < 0) gatePickNear(); else gatePick = gateSel; } break;
    case M_PATH: if (ok || d > 0) page = 1; break;
    case M_SET: if (ok || d > 0) page = 4; break;
    case M_SAVE: if (d) slot = step(slot, d, 4); if (ok) { saved[slot] = view; savedOn[slot] = 1; say("VIEW SAVED"); } break;
    case M_LOAD: if (d) slot = step(slot, d, 4); if (ok) { if (savedOn[slot]) { view = saved[slot]; eye = 0; halt(); menuOpen = 0; } else say("NOTHING SAVED THERE YET"); } break;
    case M_HOME: if (ok) { home(); eye = 0; menuOpen = 0; } break;
    case M_LEAVE: if (ok) { takesFree(); lbl_1_bss_96A = SUB_START; } break;
    }
}
static void menuText(void) {
    char s[64]; s32 i; f32 y = 78, x;
    panel("BUG CAM GX", 0, 316);
    for (i = 0; i < M_COUNT; i++, y += 24) {
        s[0] = 0;
        switch (i) {
        case M_TRACK: sprintf(s, "%s", nameOf(track)); break;
        case M_TAKES: if (takes()) sprintf(s, takes() == 2 ? "TWO OPEN" : "ONE OPEN"); else if (tapes()) sprintf(s, "%d TO CHOOSE", tapes()); else sprintf(s, "NONE"); break;
        case M_RIDE: sprintf(s, "%s", machine < 0 ? "NONE" : MACHINE[machine]); break;
        case M_GATES: sprintf(s, "%s", gateShow ? hazardOn ? "BOTH SHOWN" : "CHECKPOINTS" : hazardOn ? "HAZARDS" : "OFF"); break;
        case M_PATH: if (paths[pathAt].n && paths[pathAt].track == loaded) sprintf(s, "%d KEYFRAMES", paths[pathAt].n); else sprintf(s, "EMPTY"); break;
        case M_SAVE: case M_LOAD: sprintf(s, "%d%s", slot + 1, savedOn[slot] ? "  SAVED" : "  EMPTY"); break;
        }
        row(y, i == item, KIND[i], LABEL[i], s, 0);
    }
    if (peek) return;
    if (item == M_TRACK) { x = 70; if (track != loaded) x = hint(x, 332, I_A, 0, "OPEN THIS TRACK"); else x = hint(x, 332, I_SIDE, 0, "CHOOSE"); x = hint(x, 332, I_Y, I_X, "5 AT ONCE"); hint(x, 332, I_B, 0, "CLOSE"); }
    else if (item == M_SAVE || item == M_LOAD) { x = hint(70, 332, I_SIDE, 0, "CHOOSE"); x = hint(x, 332, I_A, 0, item == M_SAVE ? "SAVE" : "GO THERE"); hint(x, 332, I_B, 0, "CLOSE"); }
    else foot(332, KIND[item], 0);
}
static void setKeys(Pad *p) {
    s32 b = keys(), d = b & RIGHT ? 1 : b & LEFT ? -1 : 0, ok = p->pressed.buttons & A, any = d || ok;
    if (b & (UP | DOWN)) titem = step(titem, b & UP ? -1 : 1, T_COUNT);
    if (p->pressed.buttons & B) { page = 0; return; }
    switch (titem) {
    case T_SPEED: speedAt = (s32)clamp(speedAt + d, 0, N(SPEED) - 1); break;
    case T_TURN: turnAt = (s32)clamp(turnAt + d, 0, 4); break;
    case T_SMOOTH: if (any) smoothOn ^= 1; break;
    case T_INVERT: if (any) invertOn ^= 1; break;
    case T_MOVING: if (any) movingOn ^= 1; break;
    case T_WIDE: if (any) fn_1_A6840(!fn_1_A5DC4()); break;
    case T_INFO: if (any) infoOn ^= 1; break;
    case T_HELP: if (any) helpOn ^= 1; break;
    case T_HANDS: if (any) control = step(control, d ? d : 1, 3); break;
    }
}
static void setText(void) {
    s32 i; f32 y = 78; s32 on[T_COUNT];
    on[T_SPEED] = on[T_TURN] = 0; on[T_SMOOTH] = smoothOn; on[T_INVERT] = invertOn; on[T_MOVING] = movingOn; on[T_WIDE] = fn_1_A5DC4(); on[T_INFO] = infoOn; on[T_HELP] = helpOn; on[T_HANDS] = 0;
    panel("SETTINGS", 1, 292);
    for (i = 0; i < T_COUNT; i++, y += 24) {
        row(y, i == titem, i <= T_TURN || i == T_HANDS ? V_LIST : V_SWITCH, TLABEL[i], i == T_HANDS ? control ? control == 1 ? "KEYS AND MOUSE" : "CONTROLLER" : "AUTOMATIC" : "", on[i]);
        if (i <= T_TURN && (!peek || i == titem)) { steps(332, (peek ? 433 : y) + 6.5f, i ? turnAt + 1 : speedAt + 1, i ? 5 : 8, 12); tri(i ? 412 : 457, (peek ? 433 : y) + 6.5f, i == titem ? 6 : 0, 0xFFD628FF); }
    }
    foot(310, titem <= T_TURN || titem == T_HANDS ? V_LIST : V_SWITCH, 0);
}
/* A held while flying: the machine's and the markers' buttons. A alone, when let go: the help */
static s32 aUsed = 1;
static void gatesFlip(void) { static s32 were = 2; if (gateShow) { were = gateShow; gateShow = 0; } else gateShow = were; say(gateShow ? "CHECKPOINTS SHOWN" : "CHECKPOINTS HIDDEN"); }
static s32 aKeys(Pad *p) {
    s32 b = p->pressed.buttons;
    if (b & A) aUsed = 0;
    if (p->held.buttons & A) {
        if (takes() && aUsed < 2) { f32 k = stick(axes()->stickX); if (k != 0) { jumpTo(now + k * 12); aUsed = 1; } } /* the stick winds the replay */
        if (b & (B | X | Y | Z | LEFT | RIGHT | UP | DOWN)) aUsed = 1;
        if (b & (LEFT | RIGHT)) { nextEye(b & LEFT ? -1 : 1); say(EYE[eye]); }
        else if (b & (UP | DOWN) && takes()) rateTo(b & UP ? 1 : -1);
        else if (b & B && takes()) runFlip();
        else if (b & Z && takes()) { jumpTo(0); say("AT THE START"); }
        else if (b & (UP | DOWN)) { driveAt = (s32)clamp(driveAt + (b & UP ? 1 : -1), 1, 30); sprintf(line, "%d KM/H", driveAt * 100); say(line); }
        else if (b & B) { driving ^= 1; say(driving ? "MACHINE GOES" : "MACHINE STOPPED"); }
        else if (b & X) gatesFlip();
        else if (b & Y) { hazardOn ^= 1; say(hazardOn ? "HAZARDS SHOWN" : "HAZARDS HIDDEN"); }
        else if (b & Z) { rideAt = 0; say("MACHINE AT THE START LINE"); }
        return 1;
    }
    if (p->released.buttons & A && !aUsed) { aUsed = 1; if (heldFor < 30) helpOn ^= 1; } /* a long hold was only a look at the list */
    return 0;
}
/* flying with keyboard and mouse */
static void handKeys(void) { /* what one press does */
    s32 i;
    for (i = 0; i < 10; i++) if (tap('0' + i)) { s32 to = i ? i - 1 : E_RIDE; if (to != eye) nextEye(to - eye); say(EYE[eye]); }
    if (takes()) { /* the keys of a video player */
        static s32 held_; s32 l = down(H_AL), r = down(H_AR), go; held_ = l || r ? held_ + 1 : 0; go = (tap(H_AR) || (r && held_ > 20 && held_ % 4 == 0)) - (tap(H_AL) || (l && held_ > 20 && held_ % 4 == 0));
        if (go) { if (down(H_SHIFT)) running = 0; jumpTo(down(H_SHIFT) ? (s32)(now + 1000.5f) - 1000 + go : now + go * 60); }
        if (tap(H_SPACE)) runFlip();
        if (tap(H_AU) || tap(H_AD)) rateTo(tap(H_AU) ? 1 : -1);
        if (tap('F') && takes() == 2) { camTake ^= 1; jumped = 1; say(camTake ? "SECOND MACHINE" : "FIRST MACHINE"); }
        if (tap('L')) { trailOn ^= 1; say(trailOn ? "LINES SHOWN" : "LINES HIDDEN"); }
        if (tap(H_HOME)) { jumpTo(0); say("AT THE START"); return; }
    } else if (tap(H_SPACE)) { driving ^= 1; say(driving ? "MACHINE GOES" : "MACHINE STOPPED"); }
    if (!takes() && (tap(H_AU) || tap(H_AD))) { driveAt = (s32)clamp(driveAt + (tap(H_AU) ? 1 : -1), 1, 30); sprintf(line, "%d KM/H", driveAt * 100); say(line); }
    if (tap('X')) gatesFlip();
    if (tap('T')) progNext();
    if (tap('V')) { hazardOn ^= 1; say(hazardOn ? "HAZARDS SHOWN" : "HAZARDS HIDDEN"); }
    if (tap('H')) helpOn ^= 1;
    if (tap(H_HOME)) { home(); eye = 0; }
    if (tap('R')) { view.roll = 0; view.fov = 55; rollNow = zoomNow = 0; say(eye ? "FREE CAMERA" : "LEVEL AND NORMAL ZOOM"); if (eye) { eye = 0; halt(); } }
    if (tap('P')) addKey();
    if (tap('K')) moveKey();
    if (tap(H_DEL)) dropKey();
    if (!takes() && tap(H_AL)) goKey(-1);
    if (!takes() && tap(H_AR)) goKey(1);
    if (tap(H_ENTER)) play();
}
static void flyHands(void) {
    f32 v = SPEED[speedAt] * (down(H_SHIFT) ? 3 : down(H_CTRL) ? 0.25f : 1), turn = 0.0009f * (turnAt + 1) * clamp(view.fov / 55, 0.05f, 1.5f), sy = fsin(view.yaw), cy = fcos(view.yaw), sp = fsin(view.pitch), cp = fcos(view.pitch), f, s, u; s32 mx = grab == 2 ? 0 : moveX, my = grab == 2 ? 0 : moveY; /* sizing a checkpoint: the picture stands still */
    f = (down('W') - down('S')) * v; s = (down('D') - down('A')) * v; u = (down('E') - down('Q')) * v;
    speedNow.x = ease(speedNow.x, -sy * cp * f + cy * s); speedNow.y = ease(speedNow.y, sp * f + u); speedNow.z = ease(speedNow.z, -cy * cp * f - sy * s);
    rollNow = ease(rollNow, (down(H_CTRL) ? 0 : down('Z') - down('C')) * 0.02f);
    view.pos.x += speedNow.x; view.pos.y += speedNow.y; view.pos.z += speedNow.z;
    view.yaw = wrap(view.yaw - mx * turn); view.pitch = clamp(view.pitch - my * turn * (invertOn ? -1 : 1), -1.55f, 1.55f); view.roll = wrap(view.roll + rollNow); /* the mouse itself is never smoothed */
    if (grab) return; /* the wheel belongs to the thing in hand */
    if (turned && down(H_RIGHT)) view.fov = clamp(view.fov * clamp(1 - turned * 0.08f, 0.5f, 1.5f), 3, 130);
    else if (turned) { speedAt = (s32)clamp(speedAt + turned, 0, N(SPEED) - 1); say(0); }
}
static f32 arrow(f32 x, f32 y, const char *s) { /* an arrow key: left without a text, right with one */
    box(x, y - 11, 21, 22, 0x0A1020FF); box(x + 1, y - 10, 19, 20, 0x8C96AAFF); box(x + 1, y - 10, 19, 17, 0xF4F7FFFF); tri(s ? x + 7 : x + 14, y - 1.5f, s ? 6 : -6, 0x0A1020FF); if (s) text(x + 26, y - 5, &WHITE, 0.58f, 0, s); return x + 24;
}
static void handsText(void) {
    f32 x; box(30, 350, 580, 110, 0x000614B4);
    x = cap(42, 366, "WASD", "FLY"); cap(180, 366, "E", 0); cap(204, 366, "Q", "UP AND DOWN"); mouse(366, 366, 0, "LOOK"); cap(494, 366, "SHIFT", "FAST"); (void)x;
    mouse(42, 392, 2, "SPEED"); mouse(180, 392, 3, "ZOOM"); cap(366, 392, "M", 0); mouse(390, 392, 2, "MENU"); cap(494, 392, "ALT", "MOUSE");
    if (takes()) { /* a replay is open: its own keys */
        cap(42, 418, "SPACE", running ? "PAUSE" : "PLAY"); cap(180, 418, "1-9", "CAMERA"); cap(366, 418, "T", "DISTANCE"); cap(494, 418, "H", "HIDE");
        x = arrow(42, 444, 0); arrow(x, 444, "1 SEC"); x = cap(180, 444, "SHIFT", 0); x = arrow(x, 444, 0); arrow(x, 444, "STEP"); cap(366, 444, takes() == 2 ? "F" : "HOME", takes() == 2 ? "OTHER ONE" : "START"); cap(494, 444, "L", "LINES"); return;
    }
    cap(42, 418, "SPACE", "GO"); cap(180, 418, "1-9", "CAMERA"); cap(366, 418, "T", "DISTANCE"); cap(494, 418, "H", "HIDE");
    cap(42, 444, "X", "CHECKS"); cap(180, 444, "V", "HAZARDS"); cap(366, 444, "P", "POINT"); cap(494, 444, "ENTER", "PLAY");
}
static void flyText(Pad *p) {
    s32 z = !byKeys && (p->held.buttons & Z) != 0, a = !byKeys && !z && p->held.buttons & A; char s[64]; f32 x;
    heldFor = z || a ? heldFor + 1 : 0;
    if (heldFor > 12) { /* the second set of buttons */
        box(30, 366, 580, 84, 0x000614B4); box(30, 366, 580, 2, z ? 0x6A50D2FF : 0x1E9E62FF);
        icon(z ? I_Z : I_A, 42, 382); text(68, 375, &GOLD, 0.75f, 0, z ? "CAMERA PATH" : takes() ? "REPLAY AND MARKERS" : "MACHINE AND MARKERS");
        if (z) {
            x = hint(42, 408, I_A, 0, "PLAY"); x = hint(x, 408, I_SIDE, 0, "CHOOSE POINT"); hint(x, 408, I_UPDOWN, 0, "ITS TIME");
            x = hint(42, 434, I_X, 0, "MOVE IT HERE"); x = hint(x, 434, I_B, 0, "DELETE IT"); hint(x, 434, I_Y, 0, "SHOW OR HIDE");
        } else {
            x = hint(42, 408, I_SIDE, 0, "CAMERA ANGLE"); x = hint(x, 408, I_UPDOWN, 0, "SPEED"); hint(x, 408, I_B, 0, takes() ? "PLAY OR PAUSE" : "STOP OR GO");
            if (takes()) { x = hint(42, 434, I_STICK, 0, "WIND THROUGH THE REPLAY"); x = hint(x, 434, I_Z, 0, "START"); hint(x, 434, I_X, I_Y, "MARKERS"); return; }
            x = hint(42, 434, I_X, 0, "CHECKPOINTS"); x = hint(x, 434, I_Y, 0, "HAZARDS"); hint(x, 434, I_Z, 0, "START LINE");
        }
        return;
    }
    if (!helpOn) { if (byKeys) aimText(); return; }
    sprintf(s, "%s  %s", venueOf(loaded), nameOf(loaded)); text(40, 32, &GOLD, 0.8f, 0, s);
    if (eye) { x = wide(0.62f, EYE[eye]); box(596 - x, 28, x + 14, 18, 0x000614A0); text(603 - x, 32, &CYAN, 0.62f, 0, EYE[eye]); }
    if (byKeys) { handsText(); aimText(); return; }
    if (handsThere && control != 2 && !takes()) { x = wide(0.55f, "CLICK FOR KEYBOARD AND MOUSE"); box(588 - x, 352, x + 22, 18, 0x000614A0); text(599 - x, 357, &CYAN, 0.55f, 0, "CLICK FOR KEYBOARD AND MOUSE"); }
    box(30, 374, 580, 78, 0x00061496);
    if (eye == E_RIDE || eye == E_FREE || eye == E_WATCH) { x = hint(42, 388, I_STICK, 0, eye == E_RIDE ? "MOVE" : "FLY"); x = hint(x, 388, I_C, 0, "LOOK"); x = hint(x, 388, I_L, I_R, "DOWN UP"); x = hint(x, 388, I_X, I_Y, "SPEED"); hint(x, 388, I_PAD, 0, "ZOOM TILT"); }
    else { x = hint(42, 388, I_B, 0, "FREE CAMERA"); }
    x = hint(42, 413, I_START, 0, "MENU"); x = hint(x, 413, I_A, 0, "HIDE THIS"); if (eye == E_FREE || eye == E_WATCH || eye == E_RIDE) hint(x, 413, I_B, 0, eye ? "FREE CAMERA" : "LEVEL");
    x = hint(42, 438, I_Z, 0, "ADD POINT"); x = hint(x, 438, I_Z, 0, "HOLD: PATH"); hint(x, 438, I_A, 0, takes() ? "HOLD: REPLAY" : "HOLD: MACHINE");
}
static void viewMain(void) {
    Pad *p; Axes *a; char s[96];
    handsStep(menuOpen && !playing); p = pad(); a = axes();
    shapes = 0; peek = 0;
    if (wanted) {
        text(320, 226, &GOLD, 1, 9, "LOADING"); text(320, 252, &WHITE, 0.8f, 9, nameOf(track));
        if (--wanted == 0) { openTrack(); menuOpen = 0; }
        return;
    }
    if (newTape) { text(320, 226, &GOLD, 1, 9, "LOADING"); if (--newTape == 0) { takeGo(); menuOpen = page = 0; } return; }
    if (newCar) { text(320, 226, &GOLD, 1, 9, "LOADING"); if (machine >= 0) text(320, 252, &WHITE, 0.8f, 9, MACHINE[machine]); if (--newCar == 0) { carSet(); menuOpen = page = 0; } return; }
    if (!byKeys || menuOpen || playing) { grab = 0; aimKey = -1; }
    if (byKeys && !playing && down(H_CTRL) && (tap('Z') || tap('Y'))) undo(tap('Z'));
    if (playing) { playStep(p); if (playing) note = 0; zUsed = aUsed = 1; }
    else if (p->pressed.buttons & START) { menuOpen ^= 1; page = sure = 0; track = loaded; zUsed = aUsed = 1; if (menuOpen && byKeys && gateSel >= 0) { page = 3; gatePick = gateSel; if (gitem < G_PICK || gitem > G_OWNT) gitem = G_OWNW; } } /* a picked checkpoint: straight to its page */
    else if (menuOpen) { if (overRow >= 0) { s32 *it = page == 5 ? &vitem : page == 4 ? &titem : page == 3 ? &gitem : page == 2 ? &ritem : page ? &kitem : &item; if (*it != overRow) { *it = overRow; sure = 0; } } if (page == 5) takeKeys(p); else if (page == 4) setKeys(p); else if (page == 2) rideKeys(p); else if (page == 3) gateKeys(p); else if (page) pathKeys(p); else menuKeys(p); zUsed = aUsed = 1; }
    else if (byKeys) {
        zUsed = aUsed = 1; aimClick(); handKeys();
        if (playing) {} else if (eye == E_RIDE && carThere()) { View w = view; view = rel; flyHands(); rel = view; view = w; } else flyHands();
    }
    else {
        s32 z = p->held.buttons & A && !(p->pressed.buttons & A) && !(p->held.buttons & Z && !zUsed) ? aKeys(p) : p->held.buttons & Z || p->released.buttons & Z ? zKeys(p) : aKeys(p);
        if (z == 0 && takes() && p->held.buttons & A) { static Axes still_; still_.stickY = a->stickY; still_.substickX = a->substickX; still_.substickY = a->substickY; still_.triggerL = a->triggerL; still_.triggerR = a->triggerR; a = &still_; } /* the stick winds the replay */
        if (eye == E_RIDE && carThere() && !playing) { View w = view; view = rel; fly(p, a, z); rel = view; view = w; if (!eye) { view.roll = 0; view.fov = 55; } } else fly(p, a, z);
    }
    carStep(); if (!playing) follow(); if (byKeys && !menuOpen && !playing) aimCarry();
    apply(); progStep();
    if (playing) { shapes = 0; return; } /* a clean picture */
    if (menuOpen) { peek = (p->held.buttons & Z) != 0; if (page == 5) takeMenu(); else if (page == 4) setText(); else if (page == 2) rideText(); else if (page == 3) gateText(); else if (page) pathText(); else menuText(); }
    else {
        hazardsText(); flyText(p); progressText(); if (takes()) takeText();
        if (infoOn) { sprintf(s, "X %d  Y %d  Z %d  ZOOM %d", (s32)view.pos.x, (s32)view.pos.y, (s32)view.pos.z, (s32)view.fov); text(40, progShow ? 136 : 52, &CYAN, 0.7f, 0, s); }
    }
    if (byKeys && menuOpen) shapeAdd(S_HAND, curX, curY, 0, 0, 0);
    if (note) {
        f32 up = menuOpen ? 324 : takes() && helpOn ? byKeys ? 72 : 24 : byKeys && helpOn ? 26 : 0; note--; /* above the menu; the help for keys is higher */
        if (noteText) { f32 w = wide(0.8f, noteText); box(306 - w / 2, 337 - up, w + 28, 26, 0x000614C8); box(306 - w / 2, 361 - up, w + 28, 2, 0xFFBE1EFF); text(320, 350 - up, &GOLD, 0.8f, 9, noteText); }
        else { box(214, 337 - up, 212, 26, 0x000614C8); text(226, 344 - up, &GOLD, 0.7f, 0, "SPEED"); steps(292, 350 - up, speedAt + 1, 8, 12); }
    }
}
static u32 shape; /* the player's own setting, put back on the way out */
static void viewInit(void) {
    shape = lbl_1_bss_6F5F0;
    lightBuf = fn_1_45D0(__OSCurrHeap, light_calc_buf_size(32, 32, 64), FILE_, __LINE__); light_init_buf(lightBuf); scenery();
    fn_80074CF4(0.25f, 0.25f, 0.25f);
    camera_c_set_view_pers(&start.pos, &start.pos, 0, 55); start.fov = 55; view = start; apply();
    game_b_init_effect_archive(); game_b_load_extra_by_index(2); /* the race's own models: mines and rocks */
    wanted = 3; menuOpen = page = playing = 0; item = 0; newCar = newTape = 0; if (afterRun) track = lastTrack;
}
static void viewExit(void) {
    if (lbl_1_bss_6F5F0 != shape) fn_1_A6840(shape);
    carStop(); if (carTasks) { fn_1_46B4(__OSCurrHeap, carTasks, FILE_, __LINE__); carTasks = 0; } minesStop(); rideFree(); gatesFree();
    game_b_free_effect_archive(); fn_1_79100(); game_b_free_extra(2); fn_1_46B4(__OSCurrHeap, lightBuf, FILE_, __LINE__); lightBuf = 0; loaded = -1;
    fn_1_435C(calcTasks); fn_1_41A8(); fn_1_435C(drawTasks); fn_1_41A8();
}

/* ---------- start menu ---------- */
static s32 choice, wait;
static void startInit(void) { wait = 0; }
static void startMain(void) {
    static const char *const T[2] = {"PLAY F-ZERO GX", "DEBUG CAMERA"}, *const D[2] = {"THE NORMAL GAME", "LOOK AT ANY TRACK WITH A FREE CAMERA"};
    Pad *p; s32 i, lost, click;
    handsStep(1); p = pad(); click = p->pressed.buttons & (A | START);
    if (keys() & (UP | DOWN)) choice ^= 1;
    if (byKeys) for (i = 0; i < 2; i++) if (curX > 148 && curX < 492 && curY > 197 + i * 60 && curY < 247 + i * 60) { if (moveX || moveY || tap(H_LEFT)) choice = i; if (tap(H_LEFT)) click = 1; }
    text(320, 104, &WHITE, 1.4f, 9, "F-ZERO GX");
    for (i = 0; i < 2; i++) text(320, 222 + i * 60, i == choice ? &GOLD : &GREY, 1.1f, 9, T[i]);
    for (i = lost = 0; i < PATHS; i++) lost |= paths[i].n; text(320, 366, !choice && lost ? &RED : &WHITE, 0.7f, 9, !choice && lost ? "YOUR CAMERA PATHS WILL BE LOST" : D[choice]); shapes = 0; hint(hint(196, 420, I_CLICK, 0, "CHOOSE"), 420, I_B, 0, "TITLE SCREEN"); if (byKeys) shapeAdd(S_HAND, curX, curY, 0, 0, 0);
    if (++wait < 10) return;
    if (p->pressed.buttons & B) lbl_1_bss_968 = 10;
    else if (click) {
        if (choice) lbl_1_bss_96A = SUB_VIEW;
        else { lbl_1_bss_960 = 10; lbl_1_bss_962 = 0x9A; lbl_1_bss_968 = 1; } /* the main menu looks at where you came from: the title screen */
    }
}

/* ---------- the program's own entry points ---------- */
static void nothing(void) {}
static void sceneCalc(void) { beat++; set_perspective(55, get_aspect_ratio(), 0.1f, 90000); }
static void sceneDraw(void) {
    if (lbl_1_bss_962 != SUB_VIEW) { timer_set_flag_da6(); fn_1_435C(drawTasks); fn_1_407C(); goto front; } /* the tasks hold the fade in: the title screen left everything black */
    if (movingOn && loaded >= 0) { fn_1_435C(calcTasks); fn_1_407C(); }
    timer_set_flag_da6();
    lbl_8006DD14(lbl_801A6D00 + 48, lbl_801A66CC);
    if (loaded >= 0) {
        s16 ang[4]; CamState *s = camera_get_state_object();
        camera_update_state(s); keepCamera(); lbl_8006DCA4(); fn_8006F4E0(ang);
        frustum_set_camera(&s->pos, ang, s->fov, get_aspect_ratio(), 0, 0); set_perspective(s->fov, get_aspect_ratio(), 0.1f, 90000);
        fn_1_435C(drawTasks); fn_1_407C();
        if (lbl_1_bss_962 == SUB_VIEW && !wanted) { rideDraw(s->fov); gatesDraw(s->fov); hazardsDraw(s->fov); progressDraw(s->fov); pathDraw(s->fov); }
    }
front:
    if (lbl_1_bss_962 == SUB_START) {
        static const Color top = {4, 10, 30, 255}, low = {0, 44, 92, 255}, dark = {0, 6, 20, 255}, on = {150, 84, 0, 255}, line = {90, 220, 255, 255}, gold = {255, 200, 40, 255};
        s32 i;
        debug_draw_begin(); debug_draw_rect_grad(0, 0, 640, 480, top, top, low, low);
        debug_draw_rect_fill(0, 78, 640, 52, dark); debug_draw_rect_fill(0, 76, 640, 2, line); debug_draw_rect_fill(0, 130, 640, 2, line);
        for (i = 0; i < 2; i++) {
            s32 y = 199 + i * 60; Color e = i == choice ? gold : line;
            debug_draw_rect_fill(148, y - 2, 344, 50, e); debug_draw_rect_grad(150, y, 340, 46, dark, i == choice ? on : dark, i == choice ? on : dark, dark);
        }
        debug_draw_end();
    }
    shapesDraw();
}
static void runDraw(void) { beat++; set_perspective(55, get_aspect_ratio(), 0.1f, 90000); shapesDraw(); } /* the race runs, only our own picture is shown */
static void sceneSub(void) {
    lbl_1_bss_7167C = sceneCalc; lbl_1_bss_71680 = sceneDraw;
    if (lbl_1_bss_962 == SUB_REPLAY) { lbl_1_bss_7167C = nothing; lbl_1_bss_71680 = runDraw; lbl_1_bss_71688 = runMain; lbl_1_bss_7168C = nothing; runInit(); }
    else if (lbl_1_bss_962 == SUB_VIEW) { lbl_1_bss_71688 = viewMain; lbl_1_bss_7168C = viewExit; viewInit(); }
    else { lbl_1_bss_71688 = startMain; lbl_1_bss_7168C = nothing; startInit(); }
}
void _prolog(void) {
    calcTasks = fn_1_45D0(__OSCurrHeap, 0x173C, FILE_, __LINE__); drawTasks = fn_1_45D0(__OSCurrHeap, 0x173C, FILE_, __LINE__);
    fn_1_3CF0(calcTasks, 0x80); fn_1_3CF0(drawTasks, 0x80); fn_1_435C(calcTasks); fn_1_435C(drawTasks);
    loaded = -1; speedAt = 3; turnAt = 1; helpOn = smoothOn = movingOn = 1;
    lbl_1_bss_96A = SUB_START; fn_1_4A00(1, 30, drawTasks);
    lbl_1_bss_7167C = sceneCalc; lbl_1_bss_71680 = sceneDraw; lbl_1_bss_71684 = sceneSub;
    OSReport("BUG CAM GX\n");
}
void _epilog(void) { hands.self = hands.want = 0; fn_8006CE1C(0); timer_clear_flag_da4(); fn_1_435C(calcTasks); fn_1_41A8(); fn_1_435C(drawTasks); fn_1_41A8(); }
void _unresolved(void) {}
