/* The machine's own way: through the points of a path the player placed, on the road or through the air. Either as a shortcut that leaves the track's line and comes back to it, or alone. Included by ride.h. */
static Spot *base; static s32 baseN, baseLoop; static f32 baseLen, routeSum; /* the track's own line */
s32 route, snapOn = 1, routeOk; /* route 0: the track's line, 1 to 4: with path 1 to 4 as a shortcut, 5 to 8: only that path */
#define FINE 16
typedef struct { Vec p, up; f32 roll; s32 road; } Knot;
static s32 baseNear(Vec p) { s32 i, b = 0; f32 l = 1e12f; for (i = 0; i < baseN; i++) { Vec d = less(base[i].p, p); f32 q; d = along(d, base[i].up, base[i].high); q = inner(d, d); if (q < l) { l = q; b = i; } } return b; }
static s32 baseAt(s32 i) { return baseLoop ? (i % baseN + baseN) % baseN : i < 0 ? 0 : i >= baseN ? baseN - 1 : i; }
static void flat(Spot *s) { s->p = along(s->p, s->up, s->high); s->high = 0; }
static Knot baseKnot(s32 i) { Knot k; Spot s = base[baseAt(i)]; flat(&s); k.p = s.p; k.up = s.up; k.roll = 0; k.road = 1; return k; }
static Spot baseMix(f32 x) { /* the track's line between two of its spots, on the surface */
    s32 i = (s32)x; f32 u = x - i; Spot a = base[baseAt(i)], b = base[baseAt(i + 1)]; flat(&a); flat(&b);
    a.p = along(a.p, less(b.p, a.p), u); a.up = unit(along(a.up, less(b.up, a.up), u)); return a;
}
static void routeMake(void) {
    static Knot c[KEYS + 4]; Path *w = &paths[(route - 1) & 3]; s32 only = route > 4, i, j, n = 0, many, out = -1, in = 0, k, from; f32 fly = 0, all, before = 0, after = 0, x, d; Vec *p = work, *u = work + 700, was; s32 had = spots;
    routeOk = 0; if (!spot || !work || !base) return;
    if (had) was = rideSpot(rideAt, 0, 0);
    if (route && w->track == loaded && w->n >= (only ? 2 : 1) && (only || baseN)) routeOk = 1;
    lbl_8006DAEC();
    if (!routeOk) { for (i = 0; i < baseN; i++) spot[i] = base[i]; spots = baseN; ridLen = baseLen; looped = baseLoop; }
    else {
        n = 1; /* c[0] and the last one only give the direction at the ends */
        if (!only) { Knot q; f32 h; Vec e; out = baseNear(w->k[0].v.pos); q = baseKnot(out); e = w->k[0].v.pos; h = dist(&q.p, &e); out -= (s32)(h * 1.5f / baseLen) + 2; if (!baseLoop && out < 0) out = 0; out = baseAt(out); c[0] = baseKnot(out - 1); c[n++] = baseKnot(out); }
        for (i = 0; i < w->n; i++) { Knot *q = &c[n++]; q->p = w->k[i].v.pos; q->roll = w->k[i].v.roll; q->up.x = q->up.z = 0; q->up.y = 1; q->road = 0;
            if (snapOn && baseN) { Spot s = base[baseNear(q->p)]; s.p = q->p; s.fork = 9; if (ground(&s, 2, -20) && s.high < 3 && s.high > -21) { flat(&s); q->p = s.p; q->up = s.up; q->road = 1; } } }
        if (!only) { Knot q; f32 h; in = baseNear(w->k[w->n - 1].v.pos); q = baseKnot(in); h = dist(&q.p, &w->k[w->n - 1].v.pos); in = baseAt(in + (s32)(h * 1.5f / baseLen) + 2); c[n++] = baseKnot(in); c[n] = baseKnot(in + 1); looped = in > out ? baseLoop : 1; }
        else { looped = w->n > 2 && dist(&c[1].p, &c[n - 1].p) < 100; if (looped) { c[n] = c[1]; n++; c[0] = c[n - 2]; c[n] = c[2]; } else { c[0] = c[1]; c[n] = c[n - 1]; } }
        many = 0; /* the curve in small steps: p the place, u the way up */
        for (i = 1; i < n - 1; i++) { Knot *a = &c[i - 1], *b = &c[i], *e = &c[i + 1], *z = &c[i + 2]; f32 h0 = dist(&a->p, &b->p), h = dist(&b->p, &e->p), h1 = dist(&e->p, &z->p);
            if (h < 0.01f) h = 0.01f;
            for (j = 0; j < FINE + (i == n - 2); j++, many++) { f32 t = j / (f32)FINE, t2 = t * t, t3 = t2 * t, r = b->roll + wrap(e->roll - b->roll) * t; s32 q; Vec y, s, f;
                for (q = 0; q < 3; q++) { f32 B0 = (&b->p.x)[q], s1 = (&e->p.x)[q] - B0, m0, m1; if (straightOn) { (&p[many].x)[q] = B0 + s1 * t; continue; }
                    m0 = h0 < 0.01f ? s1 / h : slope(B0 - (&a->p.x)[q], h0, s1, h); m1 = h1 < 0.01f ? s1 / h : slope(s1, h, (&z->p.x)[q] - (&e->p.x)[q], h1);
                    (&p[many].x)[q] = B0 + s1 * (3 * t2 - 2 * t3) + h * (m0 * (t3 - 2 * t2 + t) + m1 * (t3 - t2)); }
                f = unit(less(e->p, b->p)); y = unit(along(b->up, less(e->up, b->up), t));
                if (inner(b->up, e->up) < 0) { Vec y0 = unit(along(b->up, f, -inner(b->up, f))), o = {0, 0, 0}; f32 g; s = side(f, y0); g = atan_(inner(e->up, s), inner(e->up, y0)) * t; if (inner(y0, y0) > 0.5f) y = along(along(o, y0, fcos(g)), s, fsin(g)); } /* the other way up: roll over */
                if (inner(y, y) < 0.5f) { y.x = y.z = 0; y.y = 1; } s = side(f, y);
                { Vec o = {0, 0, 0}; u[many] = along(along(o, y, fcos(r)), s, -fsin(r)); }
                if (b->road && e->road && baseN) { Spot g = base[baseNear(p[many])]; g.p = p[many]; g.up = u[many]; g.fork = 9; if (ground(&g, 15, -25) && fabs_(g.high) < 26) { flat(&g); p[many] = g.p; } }
            } }
        for (i = 1; i < many; i++) fly += dist(&p[i - 1], &p[i]);
        from = !only && in <= out ? in : 0; if (!only) { before = (out - from) * baseLen; after = in > out ? (baseN - (baseLoop ? 0 : 1) - in) * baseLen : 0; }
        all = before + fly + after; k = (s32)(all / 16); k = k < 8 ? 8 : k > SPOTS ? SPOTS : k; ridLen = all / (looped ? k : k - 1);
        for (i = 0, j = 1, d = 0; i < k; i++) { Spot s; x = i * ridLen;
            if (x < before) s = baseMix(from + x / baseLen);
            else if (x < before + fly || !after) { f32 l; x -= before; while (j < many - 1 && d + dist(&p[j - 1], &p[j]) < x) { d += dist(&p[j - 1], &p[j]); j++; }
                l = dist(&p[j - 1], &p[j]); l = l > 0.001f ? clamp((x - d) / l, 0, 1) : 0; if (baseN) s = base[0]; else { s.row = 0; s.fork = 0; s.forks = 1; s.reach = 40; }
                s.p = along(p[j - 1], less(p[j], p[j - 1]), l); s.up = unit(along(u[j - 1], less(u[j], u[j - 1]), l)); s.high = 0; s.hit = 0; s.air = 1; }
            else s = baseMix(in + (x - before - fly) / baseLen);
            spot[i] = s; }
        spots = k;
    }
    lbl_8006DB30();
    if (had && spots) { s32 b = 0; f32 l = 1e12f; for (i = 0; i < spots; i++) { Vec e = less(along(spot[i].p, spot[i].up, spot[i].high), was); f32 q = inner(e, e); if (q < l) { l = q; b = i; } } rideAt = b * ridLen; } else rideAt = 0;
}
static void routeStep(void) { /* once a frame: something moved? */
    f32 s = route * 7.0f + straightOn * 3 + snapOn * 5; s32 i;
    if (route) { Path *w = &paths[(route - 1) & 3]; s += w->n * 11 + (w->track == loaded) * 13; for (i = 0; i < w->n; i++) { View *v = &w->k[i].v; s += (v->pos.x + v->pos.y * 1.7f + v->pos.z * 2.3f + v->roll * 50) * (i + 1); } }
    if (s == routeSum) return;
    routeSum = s; i = spots; routeMake(); if (!i && spots && machine >= 0 && !body) newCar = 3;
}
static void baseKeep(void) { s32 i; if (base) for (i = 0; i < spots; i++) base[i] = spot[i]; baseN = spots; baseLen = ridLen; baseLoop = looped; routeSum = -1; }
