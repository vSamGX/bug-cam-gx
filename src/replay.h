/* Replays, first half: from buttons to places. A replay file holds buttons, not places. So the game's own race program drives it once, unseen and fast,
   and the place of the machine is written down on every frame. Proven against the game's own replay screen (tools/try_all_replays.py). takes.h plays the result. Included by ride.h. */
u32 fn_1_F453C(u8 *bits, u32 *at, u32 n); void fn_1_F47A0(u32), fn_1_F4794(u16); u8 *fn_1_36AD0(void);
void fn_1_3EF8C(s32), fn_1_3ED8C(void *, u8, u8, u8, u8, u8, u32), fn_1_3EB78(u8, u8 *, u8 *, u32 *), fn_1_3EC88(u8, void *), fn_1_3EFF0(void *, u8), fn_1_3FCB0(s32), fn_1_3FCD4(s32);
s32 fn_1_3EFA8(void); u32 fn_1_D0790(void); void fn_80008BA8(void *to, const void *from, u32 n), fn_80008BEC(void *, s32 value, u32 n);
typedef struct { u8 human, machine, colour, level, voice; } Racer;
typedef struct { u8 a, machine, colour, emblems, b, c, name[5], level; } Entrant;
typedef struct { u8 buttons; s8 steer, gas, brake; u8 pitch, side, count; } Input;
typedef struct { u32 firstKind, lastEtc; Vec begin[4], end[4], camBegin, camEnd; } Event;
typedef struct { Racer racers[30]; u8 pad[2]; u32 seed, tick; u16 index, end; Input in[9300]; u16 events; u8 last[30]; u16 slots[30]; Event event[4]; } Recording;
typedef struct { u32 task, frame, missed, skip, room, a; u8 players, playing, all, wrong; u8 repeat[4], buttons[4], done[4]; s32 active[4]; u8 b[4], c[4]; Recording *rec; } Playback;
extern Playback lbl_1_bss_7EFD8; extern u32 lbl_801A63C0; extern u8 *lbl_801A63D0; extern Racer lbl_1_bss_26B80[30]; extern u8 lbl_1_bss_8B3A0[]; extern void (*lbl_1_bss_26C60)(void);
void fn_1_36330(void), fn_1_36B10(void), fn_1_37E98(void), timer_set_flag_da5(void), fn_1_4F724(void), ord_tbl_reset(void), pad_update_connections(void), debug_print_disable(void), debug_print_enable(void); extern u32 lbl_801A66A0; extern u8 lbl_1_bss_3C30[]; extern void *lbl_1_bss_5100;
extern s16 lbl_1_bss_3C2A; /* the part of a race: 0x28 countdown, 0x29 racing */
extern s32 lbl_1_bss_26C2C; extern u8 lbl_1_bss_3C11, lbl_1_bss_26C58; extern void *lbl_1_bss_25B88; extern Machine *lbl_1_bss_6D838;
extern u8 *lbl_801A6C80, lbl_1_bss_6F31A; /* the sound library, its volume at 0x461; no music */
enum { RECORD = 0x81C0, SUB_REPLAY = 0xA8 };
static u8 *bits; static u32 bitAt;
static u32 get(u32 n) { return fn_1_F453C(bits, &bitAt, n); }
static f32 getF(void) { union { u32 u; f32 f; } v; v.u = get(32); return v.f; }
static Vec getV(void) { Vec v; v.x = getF(); v.y = getF(); v.z = getF(); return v; }
static s32 never(void *race) { (void)race; return 0; }
static u32 goalStep(void *race) { (void)race; fn_1_D0790(); return 0; }
static void rules(u8 *race) { *(void **)(race + 0xCC) = never; *(void **)(race + 0xAC) = goalStep; }
/* the first half: which race it is. Before the race program starts. */
static void replayRace(u8 *data) {
    static Entrant who[4]; u8 cars[4], colours[4]; u32 version, course, count, flag, laps, i, j, n = 0;
    bits = data; bitAt = 0;
    get(8); version = get(7); course = get(6); fn_1_F47A0(get(32)); lbl_801A63C0 = get(32); count = get(5); *(s16 *)(lbl_1_bss_8B3A0 + 8) = get(3); get(2); flag = get(1); laps = get(7);
    for (i = 0; i < count && i < 30; i++) {
        Racer *r = lbl_1_bss_26B80 + i;
        r->human = get(1); r->machine = get(6); if (version >= 3) r->voice = get(5); if (version >= 2) r->level = get(7);
        if (!r->human) { r->colour = r->level = 0; continue; }
        r->colour = get(2); if (version < 2) r->level = get(7);
        cars[n] = r->machine; colours[n] = r->colour;
        if (get(1)) { u8 *m = fn_1_36AD0() + i * RECORD; for (j = 0; j < RECORD; j++) m[j] = get(8); fn_80008BA8(who + n, m + 4, sizeof *who); } /* a machine from the garage comes whole; its Entrant is at 4 */
        else { fn_80008BEC(who + n, 0, sizeof *who); who[n].machine = r->machine; who[n].colour = 1 << r->colour; who[n].level = r->level; fn_80008BEC(who[n].name, 0x41, 5); }
        if (++n == 4) break;
    }
    if (version >= 4) for (i = 0; i < n; i++) lbl_1_bss_7EFD8.c[i] = get(1);
    for (i = 0; i < n; i++) lbl_1_bss_7EFD8.b[i] = get(2) + 1;
    if (version >= 5) lbl_1_bss_7EFD8.missed = get(20);
    fn_1_3EF8C(6); fn_1_3ED8C(0, laps, 1, course, 10, count, 0); fn_1_3EB78(n, cars, colours, 0); fn_1_3EC88(n, who); fn_1_3EFF0(rules, 1);
    if (flag) fn_1_3FCB0(0x20000); else fn_1_3FCD4(0x20000);
    fn_1_3FCB0(0x800000); lbl_1_bss_7EFD8.players = n;
}
/* the second half: the buttons. The race program calls it once it has room for them. */
static void replayInputs(void) {
    Recording *r = lbl_1_bss_7EFD8.rec; u32 i, j, n = lbl_1_bss_7EFD8.players, a, b;
    r->events = get(8);
    for (i = 0; i < r->events && i < 4; i++) {
        Event *e = r->event + i;
        a = get(14) << 17; b = get(14) << 17; a |= (get(4) & 7) << 14; a |= get(5) << 9; a |= get(5) << 4; b |= get(5) << 12; b |= get(5) << 7; b |= get(5) << 2; e->firstKind = a; e->lastEtc = b;
        for (j = 0; j < n; j++) { e->begin[j] = getV(); e->end[j] = getV(); }
        e->camBegin = getV(); e->camEnd = getV();
    }
    n = get(13);
    for (i = 0; i <= n && i < N(r->in); i++) { Input *p = r->in + i; p->buttons = get(8); p->brake = get(8); p->pitch = get(7); p->side = get(7); p->count = get(8); p->steer = get(8); p->gas = get(8); }
    fn_1_F4794(n); r->index = 0;
}

/* the run */
typedef struct { Vec pos; s16 turn[4]; u16 kmh; u8 flame, gas; s8 off[3], a; } Moment; /* the place exactly as the game had it; how it was turned; off: how far the drawn model was from the place, in 1/400 m */
Moment *moments; u32 momentRoom, momentCount, momentWrong, momentGo; s32 fast = 30; /* extra frames for every one shown */
static u32 runTask; static u8 volumeWas, musicWas;
static void toQuat(const f32 *t, s16 *q) { /* t: 3 rows of 3 */
    f32 v[4], s, w = t[0] + t[4] + t[8]; s32 i, j, k;
    if (w > 0) { s = root(w + 1) * 2; v[3] = s / 4; v[0] = (t[7] - t[5]) / s; v[1] = (t[2] - t[6]) / s; v[2] = (t[3] - t[1]) / s; }
    else { i = t[4] > t[0]; if (t[8] > t[4 * i]) i = 2; j = (i + 1) % 3; k = (j + 1) % 3; s = root(t[4 * i] - t[4 * j] - t[4 * k] + 1) * 2; v[i] = s / 4; v[j] = (t[3 * j + i] + t[3 * i + j]) / s; v[k] = (t[3 * k + i] + t[3 * i + k]) / s; v[3] = (t[3 * k + j] - t[3 * j + k]) / s; }
    for (i = 0; i < 4; i++) q[i] = (s16)(s32)(clamp(v[i], -1, 1) * 32767);
}
static void fromQuat(const f32 *q, f32 *t) {
    f32 l = 2 / (q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3] + 1e-12f), x = q[0], y = q[1], z = q[2], w = q[3];
    t[0] = 1 - l * (y * y + z * z); t[1] = l * (x * y - z * w); t[2] = l * (x * z + y * w); t[3] = l * (x * y + z * w); t[4] = 1 - l * (x * x + z * z); t[5] = l * (y * z - x * w); t[6] = l * (x * z - y * w); t[7] = l * (y * z + x * w); t[8] = 1 - l * (x * x + y * y);
}
static void writeDown(void) { /* after the machine has moved (31 is the last place in a frame), on every calculated frame */
    Playback *p = &lbl_1_bss_7EFD8; Machine *m = lbl_1_bss_6D838; const f32 *t = (const f32 *)((u8 *)m + 0x14C); u32 f = p->frame; f32 r[9]; s32 i; Moment *o;
    if (p->wrong) momentWrong = 1;
    if (!f || f > momentRoom) return;
    o = moments + f - 1; o->pos = m->pos; for (i = 0; i < 9; i++) r[i] = t[i / 3 * 4 + i % 3]; toQuat(r, o->turn);
    for (i = 0; i < 3; i++) o->off[i] = (s8)(s32)clamp((t[4 * i + 3] - (&m->pos.x)[i]) * 400, -127, 127);
    o->kmh = (u16)(s32)clamp(m->kmh, 0, 65000); o->flame = (u8)(s32)clamp(m->flame * 8, 0, 255); o->gas = (u8)((s32)(clamp(m->lean, 0, 1) * 15 + 0.5f) << 4 | (m->flags >> 5 & 1) | (m->flags >> 19 & 1) << 1 | (m->flags >> 20 & 1) << 2); /* accelerator, boosting, on a boost plate, start of a boost */
    if (!momentGo && lbl_1_bss_3C2A >= 0x29) momentGo = f;
    if (f > momentCount) momentCount = f;
}
static void replayStart(u8 *data) {
    lbl_1_bss_960 = 12; runTask = momentCount = momentWrong = momentGo = 0; /* scene 12 is the replay screen: the race program asks for it. Both screens end the same way */
    volumeWas = lbl_801A6C80[0x461]; musicWas = lbl_1_bss_6F31A;
    lbl_1_bss_7EFD8.task = lbl_1_bss_7EFD8.frame = lbl_1_bss_7EFD8.wrong = 0; /* still there from the last one */
    replayRace(data); momentRoom = lbl_1_bss_7EFD8.missed; moments = fn_1_45D0(__OSCurrHeap, (momentRoom + 1) * sizeof *moments, FILE_, __LINE__); lbl_1_bss_26C60 = replayInputs;
}
static void raceTasks(void) { fn_1_435C(lbl_1_bss_5100); fn_1_407C(); if (fn_1_3EFA8()) return; fn_1_435C(lbl_1_bss_25B88); fn_1_407C(); if (lbl_1_bss_3C2A >= 0x29) (*(u32 *)(lbl_1_bss_3C30 + 0x1474))++; }
/* One frame of the race as the game's own main loop makes it. (The game's fast forward, `skip`, leaves out tasks: after it a replay goes wrong.) */
static void unseen(void) { fn_1_36B10(); raceTasks(); lbl_801A66A0++; fn_1_4F724(); ord_tbl_reset(); pad_update_connections(); }
static s32 raceFrame(void) { /* the race program's own frame (fn_1_3F038) without its picture. 1: the race is gone */
    if (lbl_1_bss_26C58) return 1;
    if (lbl_1_bss_3C11) { fn_1_36330(); lbl_1_bss_3C11 = 0; }
    fn_1_36B10(); timer_set_flag_da5(); if (!(lbl_1_bss_3C30[3] & 4)) raceTasks(); timer_set_flag_da6();
    if (lbl_1_bss_26C58) { fn_1_37E98(); return 1; }
    return 0;
}
static s32 replayStep(s32 stop) { /* 1: finished, everything of the race is gone again */
    Playback *p = &lbl_1_bss_7EFD8; s32 i;
    lbl_801A6C80[0x461] = 0; lbl_1_bss_6F31A = 1; /* silent */
    if (p->task && !runTask) { fn_1_435C(lbl_1_bss_25B88); runTask = fn_1_3F8C("WriteDown", writeDown, 0, 31); }
    if (runTask) {
        debug_print_disable();
        for (i = 0; i < fast && lbl_1_bss_3C2A >= 0x28 && lbl_1_bss_3C2A <= 0x29 && p->frame + 1 < momentRoom && !p->wrong && !stop; i++) unseen();
        debug_print_enable();
        if (p->frame >= momentRoom || p->wrong || (stop && lbl_1_bss_3C2A >= 0x28)) lbl_1_bss_26C2C = 1;
    }
    if (!raceFrame()) return 0;
    lbl_801A6C80[0x461] = volumeWas; lbl_1_bss_6F31A = musicWas;
    lbl_1_bss_960 = 11; fn_1_4A00(1, 30, drawTasks); return 1; /* the race leaves the screen faded to black: ask for the picture back */
}
