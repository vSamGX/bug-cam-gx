/* Replays for the camera: read from .gci files, .raw memory cards and folders (only read, never changed), brought into the form of the Japanese game and put into the mod's list, sorted by track and length.
   Taken: one human racer alone (Time Attack), on a track of our list. tools/replay.py does the same in Python; tools/try_tapes.py compares the two. */
enum { TAPES = 63, RECORD_ = 0x81C0 };
typedef struct { int order; u32 frames, len; u8 head[32], *data; } Tape;
static Tape TP[1024]; static int nTapes, nOut; static W REPS[16][PATH]; static int nReps;
typedef struct { const u8 *d; u32 at, end; int bad; } Bits;
static u32 bit(Bits *b, int n) { u32 v = 0; while (n--) { if (b->at >= b->end) { b->bad = 1; return 0; } v = v << 1 | (b->d[b->at >> 3] >> (b->at & 7) & 1); b->at++; } return v; }
static void clearTapes(void) { int i; for (i = 0; i < nTapes; i++) free(TP[i].data); nTapes = nOut = 0; }
static void tape(const u8 *g, u32 len) { /* one file of a memory card: 64 bytes of card entry, then its blocks */
    static const char *MON[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
    Bits b = {0}; u32 v, course, racers, machine, colour, own, n, frames, i, j, at, total, size; int o, k, t[5]; Tape *T; u8 *q; char when[24] = "", c[33];
    if (len < 0x20A0 + 32 || memcmp(g, "GFZ", 3) || memcmp(g + 8, "fzr", 3)) return;
    b.d = g + 0x20A0; b.end = (len - 0x20A0) * 8;
    bit(&b, 8); v = bit(&b, 7); course = bit(&b, 6); bit(&b, 32); bit(&b, 32); racers = bit(&b, 5); bit(&b, 13);
    i = bit(&b, 1); machine = bit(&b, 6); if (v >= 3) bit(&b, 5); if (v >= 2) bit(&b, 7); colour = bit(&b, 2); if (v < 2) bit(&b, 7); own = bit(&b, 1); if (own) b.at += RECORD_ * 8;
    if (v >= 4) bit(&b, 1); bit(&b, 2); frames = v >= 5 ? bit(&b, 20) : 0; n = bit(&b, 8); for (j = 0; j < n && !b.bad; j++) { bit(&b, 28); bit(&b, 29); for (k = 0; k < 12; k++) bit(&b, 32); }
    at = b.at; o = g[3] == 'J' ? 13 : 14; n = bit(&b, o) + 1; b.at += n * 54; if (b.at > b.end) b.bad = 1;
    if (b.bad || racers != 1 || !i || course >= 100 || !NAMES[course] || frames < 60 || (o == 14 && n > 8192) || nTapes >= 1024) { nOut++; return; }
    /* the number of button runs has 14 bits in the US and European games, 13 in the Japanese one: leave the first one out */
    total = b.at; size = ((total + 7) / 8 + 31) & ~31u; q = calloc(1, size); if (!q) return;
    for (i = j = 0; i < ((total + 7) / 8) * 8; i++) { u32 from = i + (o == 14 && i >= at); if (from < b.end && b.d[from >> 3] >> (from & 7) & 1) q[i >> 3] |= 1 << (i & 7); }
    for (k = 0; k < nTapes; k++) if (TP[k].len == size && !memcmp(TP[k].data, q, size)) { free(q); return; } /* the same replay in another place */
    memcpy(c, g + 0x64, 32); c[32] = 0; if (sscanf(c, "%2d/%2d/%2d %2d:%2d", t, t + 1, t + 2, t + 3, t + 4) == 5 && t[1] > 0 && t[1] < 13) snprintf(when, 24, "%d %s 20%02d  %02d %02d", t[2], MON[t[1] - 1], t[0], t[3], t[4]);
    T = &TP[nTapes++]; memset(T, 0, sizeof *T); T->data = q; T->len = size; T->frames = frames; T->order = ORDER[course];
    T->head[0] = course; T->head[1] = machine; T->head[2] = colour; T->head[3] = own | (o == 14) << 1; pb(T->head + 4, frames); memcpy(T->head + 8, when, 23);
}
static void card(const u8 *d, u32 len) { /* a whole memory card: the list of files at 0x2000, which block follows which at 0x6000 */
    int i, k; if (len < 0xA000) return;
    for (i = 0; i < 127; i++) {
        const u8 *e = d + 0x2000 + 64 * i; u32 c = e[0x36] << 8 | e[0x37], n = e[0x38] << 8 | e[0x39]; u8 *g; if (memcmp(e, "GFZ", 3) || memcmp(e + 8, "fzr", 3) || n < 1 || n > 64 || !(g = calloc(n, 8192 + 64))) continue;
        memcpy(g, e, 64); for (k = 0; k < (int)n && c >= 5 && (c + 1) * 8192 <= len && 0x600A + 2 * (c - 5) + 2 <= 0x8000; k++) { memcpy(g + 64 + 8192 * k, d + c * 8192, 8192); { const u8 *x = d + 0x600A + 2 * (c - 5); c = x[0] << 8 | x[1]; } }
        tape(g, 64 + 8192 * k); free(g);
    }
}
static int ends(const W *s, const W *e) { size_t a = wcslen(s), b = wcslen(e); return a > b && !_wcsicmp(s + a - b, e); }
static int isReplay(const W *p) { return ends(p, L".gci") || ends(p, L".raw"); }
static void seekTapes(const W *p, int depth) {
    DWORD a = GetFileAttributesW(p); u32 len; u8 *b; if (a == INVALID_FILE_ATTRIBUTES) return;
    if (a & FILE_ATTRIBUTE_DIRECTORY) {
        WIN32_FIND_DATAW x; W q[PATH]; HANDLE h; if (_snwprintf(q, PATH - 1, L"%ls\\*", p) < 0) return; q[PATH - 1] = 0; h = FindFirstFileW(q, &x); if (h == INVALID_HANDLE_VALUE) return;
        do { if (x.cFileName[0] == '.' || x.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT || _snwprintf(q, PATH - 1, L"%ls\\%ls", p, x.cFileName) < 0) continue; if (x.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ? depth < 6 : isReplay(q)) seekTapes(q, depth + 1); } while (FindNextFileW(h, &x));
        FindClose(h); return;
    }
    if (!isReplay(p) || !(b = fromFile(p, &len))) return; if (ends(p, L".raw")) card(b, len); else tape(b, len); free(b);
}
static int byTrack(const void *a, const void *b) { const Tape *x = a, *y = b; int r = x->order != y->order ? x->order - y->order : x->frames != y->frames ? (x->frames < y->frames ? -1 : 1) : memcmp(x->head, y->head, 32); return r ? r : x->len != y->len ? (x->len < y->len ? -1 : 1) : memcmp(x->data, y->data, x->len); }
static int addTapes(u8 *rel) { /* into the mod's list and onto the disc */
    int i, n; char path[48]; clearTapes(); for (i = 0; i < nReps; i++) seekTapes(REPS[i], 0);
    qsort(TP, nTapes, sizeof *TP, byTrack); memset(rel + TAPE_AT, 0, 64 * 32); n = min(nTapes, TAPES);
    for (i = 0; i < n; i++) { u8 *q = malloc(TP[i].len); if (!q) return fail(L"Out of memory."); memcpy(q, TP[i].data, TP[i].len); memcpy(rel + TAPE_AT + 32 * i, TP[i].head, 32); snprintf(path, 48, "gxr/%02d.bin", i + 1); if (!add(path, q, TP[i].len)) return 0; }
    nOut += nTapes - n; i = nOut; clearTapes(); nTapes = n; nOut = i; return 1;
}
