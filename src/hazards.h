/* Hazards: the game's own mines and falling rocks, placed by its race code, and markers above them and above the plates on the road. Included by debugcam.c after gates.h. */
#define HAZARDS 128
enum { H_MINE, H_ROCK, H_BOOST, H_JUMP, H_ICE, H_SLIP, H_DIRT, H_PIT, H_KINDS };
static const char *const HNAME[H_KINDS] = {"MINE", "ROCK", "BOOST", "JUMP", "ICE", "SLIP", "DIRT", "PIT"};
static const u32 HCOLOUR[H_KINDS] = {0xFF3030FF, 0xFF8C28FF, 0xFFE628FF, 0x50FF6EFF, 0x8CDCFFFF, 0x5A96FFFF, 0xC88C50FF, 0xFF78C8FF};
static struct { Vec p, up; s32 kind; } hazard[HAZARDS]; s32 hazards, hazardOn, minesUp;
static s32 has(const char *s, const char *w) { s32 i; for (; *s; s++) { for (i = 0; w[i] && s[i] == w[i]; i++) {} if (!w[i]) return 1; } return 0; }
static void hazardAdd(Vec p, s32 kind) {
    s32 i, b = 0; f32 l, best = 1e12f; Vec y = {0, 1, 0};
    if (hazards >= HAZARDS) return;
    for (i = 0; i < spots; i++) { Vec d = less(spot[i].p, p); l = inner(d, d); if (l < best) { best = l; b = i; } }
    hazard[hazards].p = p; hazard[hazards].up = spots ? spot[b].up : y; hazard[hazards++].kind = kind;
}
static void minesCalc(void) { u8 n = lbl_1_bss_6D84A; lbl_1_bss_6D84A = 0; PhysObjCalc(); lbl_1_bss_6D84A = n; } /* the machine on the line drives through them */
static void minesTasks(void) {
    if (!minesUp) return;
    fn_1_435C(calcTasks); fn_1_3F8C("PhysObjCalc", minesCalc, 0, 8);
    fn_1_435C(drawTasks); fn_1_3F8C("PhysObjDisp", PhysObjDisp, 0, 9); fn_1_3F8C("PhysObjPostDisp", PhysObjPostDisp, 0, 11);
}
static void minesStop(void) { if (minesUp) fn_1_E35F0(); minesUp = 0; }
static void hazardsFind(void) {
    Course *c = lbl_1_bss_3BE0; s32 i, k; hazards = 0; if (!c || !c->count) return;
    fn_1_E3324(); minesUp = 1;
    for (i = 0; i < c->triggers; i++) if (c->trigger[i].flags & 0x80000000) hazardAdd(c->trigger[i].p, H_MINE);
    for (k = 0; k < 6; k++) if (k != 5) { u8 *o = fn_1_E54A8(k, 0); for (i = 0; o && i < fn_1_E5430(k); i++) hazardAdd(*(Vec *)(o + 0x1A8 * i + 0x54), k == 1 ? H_MINE : H_ROCK); }
    for (i = 0; i < c->things; i++) {
        Thing *t = &c->thing[i]; const char *s; f32 *m = t->place; Model *q; Vec p, o; s32 kind;
        if (!t->look || !t->look->n || !t->look->level || !(s = t->look->level[0].name)) continue;
        kind = has(s, "SIGN") || has(s, "CIRCLE") || has(s, "SIDE") ? -1 : has(s, "MINE") ? H_MINE : has(s, "DASH") ? H_BOOST : has(s, "_JUMP") ? H_JUMP : has(s, "_ICE") ? H_ICE : has(s, "SLIP") ? H_SLIP : has(s, "_DIRT") ? H_DIRT : has(s, "RECOVER") ? H_PIT : -1;
        q = t->look->level[0].model; if (kind < 0) continue;
        o.x = o.y = o.z = 0; if (q) o = q->middle; p = o; if (m) { p.x = m[0] * o.x + m[1] * o.y + m[2] * o.z + m[3]; p.y = m[4] * o.x + m[5] * o.y + m[6] * o.z + m[7]; p.z = m[8] * o.x + m[9] * o.y + m[10] * o.z + m[11]; } else p = along(o, t->p, 1);
        if (!q || q->radius < 700) { hazardAdd(p, kind); if (m && kind <= H_JUMP && hazards) { Vec u; u.x = m[1]; u.y = m[5]; u.z = m[9]; if (inner(u, u) > 0.01f) hazard[hazards - 1].up = unit(u); } }
    }
    OSReport("BUG CAM GX: %d hazards\n", hazards);
}
static void hazardsDraw(f32 fov) {
    s32 i, j;
    if (!hazardOn || playing) return;
    debug_draw_begin(); set_perspective(fov, get_aspect_ratio(), 0.5f, 90000); GXLoadPosMtxImm(world, 0); fn_800728A8(1, 4, 5, 0); GXSetLineWidth(14, 0); fn_80074918(1, 3, 0);
    for (i = 0; i < hazards; i++) { /* a pin with a diamond on top that faces the camera */
        Vec p = hazard[i].p, t, q[4], r, u; f32 l = dist(&p, &view.pos), z = clamp(l * 0.02f, 1.2f, 12); u32 k = HCOLOUR[hazard[i].kind];
        if (l > 4000) continue;
        r.x = world[0]; r.y = world[1]; r.z = world[2]; u.x = world[4]; u.y = world[5]; u.z = world[6];
        t = along(p, hazard[i].up, 8 + z); q[0] = along(t, u, z); q[1] = along(t, r, z); q[2] = along(t, u, -z); q[3] = along(t, r, -z);
        GXBegin(0xA8, 0, 2); dotv(&p, k); dotv(&q[2], k); GXBegin(0x80, 0, 4); for (j = 0; j < 4; j++) dotv(&q[j], (k & ~0xFF) | 0xB0);
    }
    GXSetLineWidth(6, 0); fn_80074918(1, 7, 0); debug_draw_end();
}
static void hazardsText(void) { /* the name above each near one */
    s32 i; f32 t = fsin(view.fov * PI / 360) / fcos(view.fov * PI / 360), a = get_aspect_ratio();
    if (!hazardOn || playing) return;
    for (i = 0; i < hazards; i++) {
        Vec p = hazard[i].p; f32 l = dist(&p, &view.pos), z = clamp(l * 0.02f, 1.2f, 12), x, y, d; Color k; u32 c = HCOLOUR[hazard[i].kind];
        if (l > 700) continue;
        p = along(p, hazard[i].up, 8 + z); d = -(world[8] * p.x + world[9] * p.y + world[10] * p.z + world[11]); if (d < 2) continue;
        x = (world[0] * p.x + world[1] * p.y + world[2] * p.z + world[3]) / (d * t * a); y = (world[4] * p.x + world[5] * p.y + world[6] * p.z + world[7] + z * 1.2f) / (d * t);
        if (x < -1 || x > 1 || y < -1 || y > 0.95f) continue;
        k.r = c >> 24; k.g = c >> 16; k.b = c >> 8; k.a = 255; text(320 + 320 * x, 232 - 240 * y, &k, l < 250 ? 0.7f : 0.5f, 9, HNAME[hazard[i].kind]);
    }
}
