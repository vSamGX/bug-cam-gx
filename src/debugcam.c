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
    if (p->pressed.buttons & A) { helpOn ^= 1; }
}

static s32 step(s32 v, s32 d, s32 n) { v += d; return v < 0 ? n - 1 : v >= n ? 0 : v; }
static s32 keys(void) { /* d-pad, or the stick with a repeat of its own */
    static s32 was, hold; Axes *a = &lbl_1_bss_A48[0].held; s32 k = a->stickX > 40 ? RIGHT : a->stickX < -40 ? LEFT : a->stickY > 40 ? UP : a->stickY < -40 ? DOWN : 0, go = 0;
    if (k != was) { was = k; hold = 0; go = k; } else if (k && ++hold > 20 && hold % 5 == 0) go = k;
    return lbl_1_bss_9F8[0].repeat.buttons | go;
}
#include "path.h"
#include "ride.h"
#include "gates.h"
#include "hazards.h"

/* ---------- viewer ---------- */
enum { M_TRACK, M_RIDE, M_GATES, M_PATH, M_SPEED, M_TURN, M_SMOOTH, M_INVERT, M_MOVING, M_WIDE, M_INFO, M_HELP, M_SAVE, M_LOAD, M_HOME, M_LEAVE, M_COUNT };
static const char *const LABEL[M_COUNT] = {"TRACK", "MACHINE", "MARKERS", "CAMERA PATH", "FLYING SPEED", "TURNING SPEED", "SMOOTH MOVEMENT", "INVERT LOOK", "MOVING SCENERY", "WIDESCREEN", "POSITION NUMBERS", "HELP LINE", "SAVE VIEW", "GO TO VIEW", "BACK TO START LINE", "LEAVE TRACK VIEWER"};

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
    carStop(); minesStop(); rideFree(); gatesFree(); if (loaded >= 0) { fn_1_79100(); loaded = -1; }
    if (track >= (s32)GAME) {
        char dir[8]; static char bg[24];
        sprintf(dir, "gxs%02d", track - GAME + 1); folder(dir);
        if (EXTRA[track - GAME].back) { sprintf(bg, "../%s/bg", dir); *back = bg; }
    }
    fn_1_7ACDC(n); *back = own; folder("stage"); loaded = track; findStart(); home(); apply();
    for (i = 0; i < 4; i++) savedOn[i] = 0;
    pathFor(loaded); rideLine(); routeStep(); gatesFind(); hazardsFind(); carSet(); pick = machine;
    OSReport("BUG CAM GX: track %d\n", n);
}
static void menuKeys(Pad *p) {
    s32 b = keys(), d = b & RIGHT ? 1 : b & LEFT ? -1 : 0, ok = p->pressed.buttons & A;
    if (b & UP) item = step(item, -1, M_COUNT);
    if (b & DOWN) item = step(item, 1, M_COUNT);
    if (p->pressed.buttons & B) menuOpen = 0;
    switch (item) {
    case M_TRACK: if (d) track = step(track, d, tracks()); if (ok && track != loaded) wanted = 3; else if (ok) menuOpen = 0; break;
    case M_RIDE: if (ok || d > 0) { page = 2; ritem = 0; pick = machine; } break;
    case M_GATES: if (ok || d > 0) { page = 3; gitem = 0; } break;
    case M_PATH: if (ok || d > 0) { page = 1; kitem = 0; } break;
    case M_SPEED: speedAt = (s32)clamp(speedAt + d, 0, N(SPEED) - 1); break;
    case M_TURN: turnAt = (s32)clamp(turnAt + d, 0, 4); break;
    case M_SMOOTH: if (d || ok) smoothOn ^= 1; break;
    case M_INVERT: if (d || ok) invertOn ^= 1; break;
    case M_MOVING: if (d || ok) movingOn ^= 1; break;
    case M_WIDE: if (d || ok) fn_1_A6840(!fn_1_A5DC4()); break;
    case M_INFO: if (d || ok) infoOn ^= 1; break;
    case M_HELP: if (d || ok) helpOn ^= 1; break;
    case M_SAVE: if (d) slot = step(slot, d, 4); if (ok) { saved[slot] = view; savedOn[slot] = 1; say("VIEW SAVED"); } break;
    case M_LOAD: if (d) slot = step(slot, d, 4); if (ok) { if (savedOn[slot]) { view = saved[slot]; halt(); menuOpen = 0; } else say("NOTHING SAVED THERE YET"); } break;
    case M_HOME: if (ok) { home(); menuOpen = 0; } break;
    case M_LEAVE: if (ok) lbl_1_bss_96A = SUB_START; break;
    }
}
static void menuText(void) {
    char s[64]; s32 i; f32 y = 92;
    text(70, 60, &GOLD, 1, 0, "BUG CAM GX");
    for (i = 0; i < M_COUNT; i++, y += 19) {
        const Color *c = i == item ? &GOLD : &WHITE;
        s[0] = 0;
        switch (i) {
        case M_TRACK: sprintf(s, "%s", nameOf(track)); break;
        case M_RIDE: sprintf(s, "%s", machine < 0 ? "NONE" : MACHINE[machine]); break;
        case M_GATES: sprintf(s, "%s", gateShow || hazardOn ? "ON" : "OFF"); break;
        case M_PATH: if (paths[pathAt].n && paths[pathAt].track == loaded) sprintf(s, "%d KEYFRAMES", paths[pathAt].n); else sprintf(s, "EMPTY"); break;
        case M_SPEED: sprintf(s, "%d", speedAt + 1); break;
        case M_TURN: sprintf(s, "%d", turnAt + 1); break;
        case M_SMOOTH: sprintf(s, "%s", smoothOn ? "ON" : "OFF"); break;
        case M_INVERT: sprintf(s, "%s", invertOn ? "ON" : "OFF"); break;
        case M_MOVING: sprintf(s, "%s", movingOn ? "ON" : "OFF"); break;
        case M_WIDE: sprintf(s, "%s", fn_1_A5DC4() ? "ON" : "OFF"); break;
        case M_INFO: sprintf(s, "%s", infoOn ? "ON" : "OFF"); break;
        case M_HELP: sprintf(s, "%s", helpOn ? "ON" : "OFF"); break;
        case M_SAVE: case M_LOAD: sprintf(s, "%d%s", slot + 1, savedOn[slot] ? "" : " EMPTY"); break;
        }
        text(70, y, c, 0.8f, 0, LABEL[i]);
        text(330, y, i == item ? &GOLD : &CYAN, 0.8f, 0, s);
    }
    text(70, 398, &GREY, 0.7f, 0, item == M_TRACK && track != loaded ? "A: OPEN THIS TRACK   B: CLOSE" : "D-PAD: CHOOSE   A: OK   B: CLOSE");
}
static void viewMain(void) {
    Pad *p = &lbl_1_bss_9F8[0]; Axes *a = &lbl_1_bss_A48[0].held; char s[96];
    if (wanted) {
        text(320, 240, &GOLD, 1, 9, "LOADING");
        if (--wanted == 0) { openTrack(); menuOpen = 0; }
        return;
    }
    if (newCar) { text(320, 240, &GOLD, 1, 9, "LOADING"); if (--newCar == 0) { carSet(); menuOpen = page = 0; } return; }
    if (playing) { playStep(p); if (playing) note = 0; }
    else if (p->pressed.buttons & START) { menuOpen ^= 1; page = sure = 0; track = loaded; }
    else if (menuOpen && page) { if (page == 2) rideKeys(p); else if (page == 3) gateKeys(p); else pathKeys(p); }
    else if (menuOpen) menuKeys(p);
    else { s32 z = zKeys(p); if (eye == E_RIDE && spots && !playing) { View w = view; view = rel; fly(p, a, z); rel = view; view = w; if (!eye) { view.roll = 0; view.fov = 55; } } else fly(p, a, z); }
    carStep(); if (!playing) follow();
    apply();
    if (playing) return; /* a clean picture */
    if (menuOpen && page) { if (page == 2) rideText(); else if (page == 3) gateText(); else pathText(); }
    else if (menuOpen) menuText();
    else {
        hazardsText();
        if (helpOn) {
            sprintf(s, "%s  %s", venueOf(loaded), nameOf(loaded)); text(40, 32, &GOLD, 0.8f, 0, s);
            if (p->held.buttons & Z) {
                text(40, 374, &GOLD, 0.62f, 0, "LET GO OF Z: ADD A KEYFRAME");
                text(40, 392, &WHITE, 0.62f, 0, "Z+A: PLAY   Z+LEFT RIGHT: CHOOSE A KEYFRAME");
                text(40, 410, &WHITE, 0.62f, 0, "Z+UP DOWN: ITS TIME   Z+X: MOVE IT HERE");
                text(40, 428, &WHITE, 0.62f, 0, "Z+B: DELETE IT   Z+Y: SHOW OR HIDE THE PATH");
            } else if (eye) {
                text(40, 410, &WHITE, 0.62f, 0, eye == E_RIDE ? "RIDE ALONG   STICKS: MOVE AND LOOK AROUND" : EYE[eye]); text(40, 428, &WHITE, 0.62f, 0, "B: FREE CAMERA   A: HIDE THIS TEXT   START: MENU");
            } else {
                text(40, 374, &WHITE, 0.62f, 0, "STICK: FLY   C-STICK: LOOK   L R: DOWN UP");
                text(40, 392, &WHITE, 0.62f, 0, "D-PAD: ZOOM AND TILT   X Y: SLOWER FASTER");
                text(40, 410, &WHITE, 0.62f, 0, "Z: ADD KEYFRAME   Z+A: PLAY PATH   HOLD Z: MORE");
                text(40, 428, &WHITE, 0.62f, 0, "B: LEVEL   A: HIDE THIS TEXT   START: MENU");
            }
        }
        if (infoOn) { sprintf(s, "X %d  Y %d  Z %d  ZOOM %d", (s32)view.pos.x, (s32)view.pos.y, (s32)view.pos.z, (s32)view.fov); text(40, 52, &CYAN, 0.7f, 0, s); }
    }
    if (note) {
        note--;
        if (noteText) text(320, 350, &GOLD, 0.8f, 9, noteText);
        else { sprintf(s, "SPEED %d", speedAt + 1); text(320, 350, &GOLD, 0.8f, 9, s); }
    }
}
static u32 shape; /* the player's own setting, put back on the way out */
static void viewInit(void) {
    shape = lbl_1_bss_6F5F0;
    lightBuf = fn_1_45D0(__OSCurrHeap, light_calc_buf_size(32, 32, 64), FILE_, __LINE__); light_init_buf(lightBuf); scenery();
    fn_80074CF4(0.25f, 0.25f, 0.25f);
    camera_c_set_view_pers(&start.pos, &start.pos, 0, 55); start.fov = 55; view = start; apply();
    game_b_init_effect_archive(); game_b_load_extra_by_index(2); /* the race's own models: mines and rocks */
    wanted = 3; menuOpen = page = playing = 0; item = 0; newCar = 0;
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
    Pad *p = &lbl_1_bss_9F8[0]; s32 i;
    if (keys() & (UP | DOWN)) choice ^= 1;
    text(320, 104, &WHITE, 1.4f, 9, "F-ZERO GX");
    for (i = 0; i < 2; i++) text(320, 222 + i * 60, i == choice ? &GOLD : &GREY, 1.1f, 9, T[i]);
    text(320, 366, &WHITE, 0.7f, 9, D[choice]); text(320, 420, &GREY, 0.7f, 9, "A: CHOOSE   B: TITLE SCREEN");
    if (++wait < 10) return;
    if (p->pressed.buttons & B) lbl_1_bss_968 = 10;
    else if (p->pressed.buttons & (A | START)) {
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
        if (lbl_1_bss_962 == SUB_VIEW && !wanted) { rideDraw(s->fov); gatesDraw(s->fov); hazardsDraw(s->fov); pathDraw(s->fov); }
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
    if (menuOpen && lbl_1_bss_962 == SUB_VIEW && !wanted) {
        Color c = {0, 6, 20, 205}, l = {255, 190, 30, 255};
        debug_draw_begin(); fn_800728A8(1, 4, 5, 0); debug_draw_rect_fill(50, 40, 540, 385, c); debug_draw_rect_fill(50, 78, 540, 2, l); debug_draw_end();
    }
}
static void sceneSub(void) {
    if (lbl_1_bss_962 == SUB_VIEW) { lbl_1_bss_71688 = viewMain; lbl_1_bss_7168C = viewExit; viewInit(); }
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
void _epilog(void) { fn_8006CE1C(0); timer_clear_flag_da4(); fn_1_435C(calcTasks); fn_1_41A8(); fn_1_435C(drawTasks); fn_1_41A8(); }
void _unresolved(void) {}
