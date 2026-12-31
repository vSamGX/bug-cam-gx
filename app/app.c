/* Bug Cam GX: the program. Takes the player's own Japanese F-Zero GX ISO (only read, never changed), lays the debug camera
   and any GX Track Texture Studio tracks over it, and starts it in Dolphin or writes a new ISO. Holds no game files.
   For tests:  "Bug Cam GX.exe" --pack <iso> <folder> [edits..]     "Bug Cam GX.exe" --iso <iso> <new iso> [edits..]     "Bug Cam GX.exe" --hands <process id> */
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shlobj.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "made.h" /* made by tools/make_app.py: EXTRA_AT, NAMES */
static const unsigned char MODULE[] = {
#embed "../build/fz.testmode.rel"
};
typedef unsigned char u8; typedef unsigned u32; typedef unsigned long long u64; typedef wchar_t W;
#define PATH 1024
#define DISC 1459978240ull
#define MAXF 500
static const W TITLE[] = L"Bug Cam GX v0.3.3"; /* the only place with the version number */
#define VERSION (TITLE + 11)
static W err[1200], HOME[PATH];
static int fail(const W *f, ...) { va_list a; va_start(a, f); _vsnwprintf(err, 1199, f, a); va_end(a); return 0; }
static u32 be(const u8 *p) { return (u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static void pb(u8 *p, u32 v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }

/* ---------- reading the disc ---------- */
typedef struct { FILE *f; u8 head[0x440], *fst; u32 fstAt, fstLen, fstMax, n; const char *names; } Disc;
static int rd(FILE *f, u64 at, void *b, size_t n) { return !_fseeki64(f, at, SEEK_SET) && fread(b, 1, n, f) == n; }
static void discClose(Disc *d) { if (d->f) fclose(d->f); free(d->fst); memset(d, 0, sizeof *d); }
static int discOpen(Disc *d, const W *path) {
    memset(d, 0, sizeof *d); d->f = _wfopen(path, L"rb");
    if (!d->f) return fail(L"The ISO could not be opened. Is it still there?");
    if (!rd(d->f, 0, d->head, 0x440)) { discClose(d); return fail(L"That file is not a GameCube disc image."); }
    if (be(d->head + 0x1c) != 0xC2339F3D) {
        int packed = !memcmp(d->head, "RVZ\1", 4) || !memcmp(d->head, "WIA\1", 4) || !memcmp(d->head, "CISO", 4) || be(d->head) == 0x01C00BB1; discClose(d);
        return packed ? fail(L"This disc image is compressed. In Dolphin, right-click the game, choose Convert File, and make an ISO from it. Then choose that ISO here.") : fail(L"That file is not a GameCube disc image.");
    }
    if (memcmp(d->head, "GFZJ01", 6)) {
        W id[7] = {0}; int i, gx = !memcmp(d->head, "GFZ", 3); for (i = 0; i < 6; i++) id[i] = d->head[i] >= 32 && d->head[i] < 127 ? d->head[i] : '?'; discClose(d);
        return gx ? fail(L"This is another version of F-Zero GX (%ls). The debug camera needs the Japanese one, GFZJ01.", id) : fail(L"This disc is another game (%ls), not F-Zero GX.", id);
    }
    d->fstAt = be(d->head + 0x424); d->fstLen = be(d->head + 0x428); d->fstMax = be(d->head + 0x42c);
    if (d->fstLen < 12 || d->fstLen > 4 << 20 || !(d->fst = malloc(d->fstLen + 1)) || !rd(d->f, d->fstAt, d->fst, d->fstLen)) { discClose(d); return fail(L"The ISO is damaged or cut short."); }
    d->fst[d->fstLen] = 0; d->n = be(d->fst + 8);
    if (d->n < 2 || (u64)d->n * 12 >= d->fstLen) { discClose(d); return fail(L"The ISO is damaged: its list of files cannot be read."); }
    d->names = (char *)d->fst + d->n * 12; return 1;
}
/* finds "stage/st01.gma.lz": its number in the disc's list, or 0 */
static u32 discFind(Disc *d, const char *path) {
    u32 i = 1, end = d->n; const char *q = path;
    while (i < end) {
        u8 *e = d->fst + i * 12; u32 s = be(e) & 0xffffff; const char *nm = s < d->fstLen - d->n * 12 ? d->names + s : ""; const char *sl = strchr(q, '/'); size_t l = sl ? (size_t)(sl - q) : strlen(q);
        if (strlen(nm) == l && !_strnicmp(nm, q, l) && !!e[0] == !!sl) { if (!sl) return i; end = min(be(e + 8), d->n); i++; q = sl + 1; continue; }
        { u32 z = e[0] ? be(e + 8) : i + 1; i = z > i ? z : i + 1; }
    }
    return 0;
}

/* ---------- the files of the mod ---------- */
typedef struct { char path[48]; u8 *data; u32 len; } File;
static File F[MAXF]; static int nF, nTracks, nSkipped;
static void clearFiles(void) { int i; for (i = 0; i < nF; i++) free(F[i].data); nF = nTracks = nSkipped = 0; }
static int add(const char *path, u8 *data, u32 len) { if (nF >= MAXF) { free(data); return fail(L"Too many tracks."); } strncpy(F[nF].path, path, 47); F[nF].path[47] = 0; F[nF].data = data; F[nF++].len = len; return 1; }
static u8 *fromDisc(Disc *d, const char *path, u32 *len) {
    u32 i = discFind(d, path); u8 *b; if (!i) { fail(L"The ISO has no file %hs.", path); return 0; }
    *len = be(d->fst + i * 12 + 8); if (*len > 64u << 20 || !(b = malloc(*len + 1)) || !rd(d->f, be(d->fst + i * 12 + 4), b, *len)) { fail(L"The ISO is damaged at %hs.", path); return 0; }
    return b;
}
static u8 *fromFile(const W *path, u32 *len) {
    FILE *f = _wfopen(path, L"rb"); u8 *b = 0; long long n; if (!f) return 0;
    _fseeki64(f, 0, SEEK_END); n = _ftelli64(f); if (n >= 0 && n < 64 << 20 && (b = malloc(n + 1)) && !rd(f, 0, b, n)) { free(b); b = 0; }
    fclose(f); *len = (u32)n; return b;
}
/* the five files of one edited track: model, pictures, course, own background's model and pictures */
typedef struct { W f[5][PATH]; } Edit;
static int two(const W *s) { return iswdigit(s[0]) && iswdigit(s[1]) ? (s[0] - '0') * 10 + s[1] - '0' : -1; }
static void look(const W *dir, Edit *E, int depth) {
    WIN32_FIND_DATAW x; W p[PATH]; HANDLE h; if (_snwprintf(p, PATH - 1, L"%ls\\*", dir) < 0) return; p[PATH - 1] = 0;
    h = FindFirstFileW(p, &x); if (h == INVALID_HANDLE_VALUE) return;
    do {
        const W *n = x.cFileName; int c = -1, k = -1;
        if (!wcscmp(n, L".") || !wcscmp(n, L"..") || x.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT || _snwprintf(p, PATH - 1, L"%ls\\%ls", dir, n) < 0) continue;
        if (x.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { if (depth < 8) look(p, E, depth + 1); continue; }
        if (!_wcsnicmp(n, L"st", 2)) { c = two(n + 2); if (c >= 0) k = !_wcsicmp(n + 4, L".gma.lz") ? 0 : !_wcsicmp(n + 4, L".tpl.lz") ? 1 : -1; }
        else if (!_wcsnicmp(n, L"COLI_COURSE", 11)) { c = two(n + 11); if (c >= 0) k = !_wcsicmp(n + 13, L".lz") ? 2 : -1; }
        else if (towlower(n[0]) == 't') { c = two(n + 1); if (c >= 0) k = !_wcsicmp(n + 3, L".gma.lz") ? 3 : !_wcsicmp(n + 3, L".tpl.lz") ? 4 : -1; }
        if (c >= 0 && k >= 0 && !E[c].f[k][0]) wcscpy(E[c].f[k], p);
    } while (FindNextFileW(h, &x));
    FindClose(h);
}
static void wipe(const W *dir) { /* only ever used on the program's own data folder */
    WIN32_FIND_DATAW x; W p[PATH]; HANDLE h; _snwprintf(p, PATH - 1, L"%ls\\*", dir); p[PATH - 1] = 0; h = FindFirstFileW(p, &x); if (h == INVALID_HANDLE_VALUE) return;
    do { if (!wcscmp(x.cFileName, L".") || !wcscmp(x.cFileName, L"..")) continue; _snwprintf(p, PATH - 1, L"%ls\\%ls", dir, x.cFileName);
        if (x.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { if (!(x.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) wipe(p); RemoveDirectoryW(p); } else DeleteFileW(p); } while (FindNextFileW(h, &x));
    FindClose(h);
}
static int run(W *cmd, const W *dir, int wait) {
    STARTUPINFOW s = {sizeof s}; PROCESS_INFORMATION p; DWORD code = 0;
    if (!CreateProcessW(0, cmd, 0, 0, 0, wait ? CREATE_NO_WINDOW : 0, 0, dir, &s, &p)) return -1;
    if (wait) { if (WaitForSingleObject(p.hProcess, 120000) == WAIT_TIMEOUT) { TerminateProcess(p.hProcess, 1); code = 1; } else GetExitCodeProcess(p.hProcess, &code); }
    CloseHandle(p.hProcess); CloseHandle(p.hThread); return (int)code;
}
#include "replays.h"
static int isZip(const W *p) { size_t n = wcslen(p); return n > 4 && !_wcsicmp(p + n - 4, L".zip"); }
static int gather(Disc *d, W (*mods)[PATH], int nMods) {
    static const char *GAME[3] = {"stage/st%02d.gma.lz", "stage/st%02d.tpl.lz", "stage/COLI_COURSE%02d.lz"}, *MINE[5] = {"gxs%02d/st%02d.gma.lz", "gxs%02d/st%02d.tpl.lz", "gxs%02d/COLI_COURSE%02d.lz", "gxs%02d/bg.gma.lz", "gxs%02d/bg.tpl.lz"};
    u32 len, o, at[2] = {0x918, 0xa74}; int i, m, c, k; u8 *t = fromDisc(d, "fz.title.rel", &len), *r; clearFiles(); if (!t) return 0;
    o = len > 0x58 ? be(t + 0x54) & ~1u : ~0u; /* "go to scene 1" becomes "go to scene 11" */
    for (i = 0; i < 2; i++) { if (o > len || o + at[i] + 4 > len || be(t + o + at[i]) != 0x38000001) { free(t); return fail(L"This ISO's title screen is not the original one, so the debug camera cannot be added. Use an unchanged copy of the game."); } t[o + at[i] + 3] = 11; }
    if (!add("fz.title.rel", t, len)) return 0;
    r = malloc(sizeof MODULE); memcpy(r, MODULE, sizeof MODULE); memset(r + EXTRA_AT, 0, 64 * 32); if (!add("fz.testmode.rel", r, sizeof MODULE) || !addTapes(r)) return 0;
    for (m = 0; m < nMods; m++) {
        Edit *E = calloc(100, sizeof(Edit)); W dir[PATH], cmd[PATH * 3], sys[MAX_PATH]; int found = 0; if (!E) return fail(L"Out of memory.");
        wcscpy(dir, mods[m]);
        if (isZip(mods[m])) {
            _snwprintf(dir, PATH - 1, L"%ls\\unzipped", HOME); CreateDirectoryW(dir, 0); _snwprintf(dir, PATH - 1, L"%ls\\unzipped\\%d", HOME, m); wipe(dir); CreateDirectoryW(dir, 0); GetSystemDirectoryW(sys, MAX_PATH);
            _snwprintf(cmd, PATH * 3 - 1, L"\"%ls\\tar.exe\" -xf \"%ls\" -C \"%ls\"", sys, mods[m], dir);
            if (run(cmd, dir, 1)) { free(E); return fail(L"This zip could not be opened:\n%ls\nUnzip it yourself and add the folder instead.", mods[m]); }
        }
        look(dir, E, 0);
        for (c = 0; c < 100; c++) {
            int back = E[c].f[3][0] && E[c].f[4][0], any = E[c].f[0][0] || E[c].f[1][0] || E[c].f[2][0]; u8 *q = r + EXTRA_AT + nTracks * 32; char path[48], nm[40]; if (!any) continue;
            found = 1; if (!NAMES[c]) { nSkipped++; continue; } if (nTracks >= 63) { free(E); return fail(L"At most 63 edited tracks fit in the list."); }
            nTracks++; q[0] = c; q[1] = back; snprintf(nm, 40, "EDIT: %s", NAMES[c]); strncpy((char *)q + 2, nm, 29);
            for (k = 0; k < (back ? 5 : 3); k++) {
                u8 *b; if (E[c].f[k][0]) { b = fromFile(E[c].f[k], &len); if (!b) { fail(L"This file could not be read:\n%ls", E[c].f[k]); free(E); return 0; } } else { snprintf(path, 48, GAME[k], c); b = fromDisc(d, path, &len); if (!b) { free(E); return 0; } }
                snprintf(path, 48, MINE[k], nTracks, c); if (!add(path, b, len)) { free(E); return 0; }
            }
        }
        free(E); if (!found) return fail(L"There are no finished tracks in\n%ls\n\nIn GX Track Texture Studio, press \"Export for game\", then add the Studio's export folder here (or a mod pack zip made there).", mods[m]);
    }
    return 1;
}

/* ---------- laid over the game in Dolphin ---------- */
static void utf(const W *s, char *o, int json) { char b[PATH * 3], *q = b; WideCharToMultiByte(CP_UTF8, 0, s, -1, b, sizeof b, 0, 0); for (; *q; q++) { if (*q == '\\') *o++ = '/'; else if (json && *q == '"') { *o++ = '\\'; *o++ = '"'; } else *o++ = *q; } *o = 0; }
static int makePack(const W *iso, const W *out, W (*mods)[PATH], int nMods, W *json) {
    Disc d; W dir[PATH], p[PATH]; int i, ok; FILE *f, *x; static char a[PATH * 3], b[PATH * 3];
    if (!discOpen(&d, iso)) return 0; ok = gather(&d, mods, nMods); discClose(&d); if (!ok) return 0;
    CreateDirectoryW(out, 0); _snwprintf(dir, PATH - 1, L"%ls\\debugcamgx", out); wipe(dir); CreateDirectoryW(dir, 0);
    _snwprintf(p, PATH - 1, L"%ls\\debugcamgx.xml", out); x = _wfopen(p, L"wb"); if (!x) return fail(L"Nothing can be written in this program's folder:\n%ls\nMove the program to a folder of your own, such as Documents.", out);
    fputs("<wiidisc version=\"1\">\n  <id game=\"GFZJ01\"/>\n  <options>\n    <section name=\"Bug Cam GX\">\n      <option name=\"Bug Cam GX\" id=\"debugcamgx\" default=\"1\">\n        <choice name=\"On\"><patch id=\"debugcamgx\"/></choice>\n      </option>\n    </section>\n  </options>\n  <patch id=\"debugcamgx\" root=\"/debugcamgx\">\n", x);
    for (i = 0; i < nF; i++) {
        W *q; size_t n; _snwprintf(p, PATH - 1, L"%ls\\%hs", dir, F[i].path); q = wcschr(p + wcslen(dir), L'/'); if (q) { *q = 0; CreateDirectoryW(p, 0); *q = L'\\'; }
        f = _wfopen(p, L"wb"); n = f ? fwrite(F[i].data, 1, F[i].len, f) : 0; if (!f || fclose(f) || n != F[i].len) { fclose(x); return fail(L"This file could not be written. Is the drive full?\n%ls", p); }
        fprintf(x, "    <file disc=\"/%s\" external=\"%s\" resize=\"true\" create=\"true\"/>\n", F[i].path, F[i].path);
    }
    fputs("  </patch>\n</wiidisc>\n", x); fclose(x); _snwprintf(json, PATH - 1, L"%ls\\Bug Cam GX.json", out); f = _wfopen(json, L"wb"); if (!f) return fail(L"This file could not be written:\n%ls", json);
    utf(iso, a, 1); utf(out, b, 1);
    fprintf(f, "{\"type\": \"dolphin-game-mod-descriptor\", \"version\": 1, \"display-name\": \"Bug Cam GX\", \"base-file\": \"%s\", \"riivolution\": {\"patches\": [{\"xml\": \"%s/debugcamgx.xml\", \"root\": \"%s\", \"options\": [{\"section-name\": \"Bug Cam GX\", \"option-id\": \"debugcamgx\", \"choice\": 1}]}]}}\n", a, b, b);
    fclose(f); return 1;
}

/* ---------- a new ISO ---------- */
static volatile int percent = -1, halt;
static int sameFile(const W *a, const W *b) {
    BY_HANDLE_FILE_INFORMATION x, y; int ok = 0; HANDLE p = CreateFileW(a, 0, 7, 0, OPEN_EXISTING, 0, 0), q = CreateFileW(b, 0, 7, 0, OPEN_EXISTING, 0, 0);
    if (p != INVALID_HANDLE_VALUE && q != INVALID_HANDLE_VALUE && GetFileInformationByHandle(p, &x) && GetFileInformationByHandle(q, &y)) ok = x.dwVolumeSerialNumber == y.dwVolumeSerialNumber && x.nFileIndexHigh == y.nFileIndexHigh && x.nFileIndexLow == y.nFileIndexLow;
    if (p != INVALID_HANDLE_VALUE) CloseHandle(p); if (q != INVALID_HANDLE_VALUE) CloseHandle(q); return ok;
}
static int makeIso(const W *iso, const W *target, W (*mods)[PATH], int nMods) {
    Disc d; W part[PATH + 8]; u8 *t = 0, *buf = 0; char *nm; FILE *o = 0; static u64 at[MAXF]; u32 n, nl, i, size, add2 = 0, names = 0, start, first = ~0u; int k, ok = 0; u64 pos, end = 0, len; ULARGE_INTEGER room; char dir[8] = "";
    if (sameFile(iso, target)) return fail(L"Choose another name: that is your own ISO, and it stays as it is.");
    if (!discOpen(&d, iso)) return 0; if (!gather(&d, mods, nMods)) { discClose(&d); return 0; }
    _fseeki64(d.f, 0, SEEK_END); len = _ftelli64(d.f); _snwprintf(part, PATH + 7, L"%ls.part", target);
    for (k = 2; k < nF; k++) { char *s = strchr(F[k].path, '/'); if (strncmp(dir, F[k].path, s - F[k].path + 1)) { memcpy(dir, F[k].path, s - F[k].path + 1); dir[s - F[k].path + 1] = 0; add2++; names += s - F[k].path + 1; } add2++; names += strlen(s + 1) + 1; }
    nl = d.fstLen - d.n * 12; n = d.n + add2; size = n * 12 + nl + names; t = calloc(1, size); buf = malloc(4 << 20); if (!t || !buf) { fail(L"Out of memory."); goto out; }
    memcpy(t, d.fst, d.n * 12); pb(t + 8, n); nm = (char *)t + n * 12; memcpy(nm, d.names, nl);
    for (i = 1; i < d.n; i++) if (!t[i * 12]) { u32 a = be(t + i * 12 + 4), l = be(t + i * 12 + 8); if (l && a < first) first = a; if ((u64)a + l > end) end = (u64)a + l; }
    start = (d.fstAt + size + 0x7ff) & ~0x7ffu; if (start > first) { fail(L"The list of files is too long for this ISO."); goto out; }
    if (len < end) { fail(L"The ISO is cut short: %llu MB are missing.", (end - len) >> 20); goto out; }
    /* the free room: between the disc's list and its first file (22 MB on the original disc) */
    { u32 w = d.n, z = nl, open = 0; pos = 0; dir[0] = 0;
      u32 gapFrom = 0, gapTo = 0, a = start; /* the largest hole anywhere on the disc */
      for (;;) { u32 nx = ~0u, stop; for (i = 1; i < d.n; i++) if (!t[i * 12] && be(t + i * 12 + 8)) { u32 q = be(t + i * 12 + 4); if (q >= a && q < nx) nx = q; } stop = nx == ~0u ? (u32)DISC : nx; if (stop > a && stop - a > gapTo - gapFrom) { gapFrom = a; gapTo = stop; } if (nx == ~0u) break; for (i = 1; i < d.n; i++) if (!t[i * 12] && be(t + i * 12 + 4) == nx) { u32 e = nx + be(t + i * 12 + 8); if (e > a) a = e; } if (a <= nx) a = nx + 1; }
      pos = (gapFrom + 0x7ff) & ~0x7ffull;
      for (k = 0; k < nF; k++) {
          u32 e; char *s = strchr(F[k].path, '/');
          if (k < 2) { e = discFind(&d, F[k].path); if (!e) { fail(L"The ISO has no file %hs.", F[k].path); goto out; } if (F[k].len <= be(d.fst + e * 12 + 8)) { at[k] = be(d.fst + e * 12 + 4); pb(t + e * 12 + 8, F[k].len); continue; } }
          else {
              size_t dl = s - F[k].path;
              if (strncmp(dir, F[k].path, dl + 1)) { memcpy(dir, F[k].path, dl + 1); dir[dl + 1] = 0; open = w; pb(t + w * 12, 1u << 24 | z); memcpy(nm + z, F[k].path, dl); z += dl + 1; w++; }
              e = w++; pb(t + e * 12, z); strcpy(nm + z, s + 1); z += strlen(s + 1) + 1; pb(t + open * 12 + 8, w);
          }
          at[k] = pos; pb(t + e * 12 + 4, (u32)pos); pb(t + e * 12 + 8, F[k].len); pos = (pos + F[k].len + 31) & ~31ull;
      }
      if (pos > gapTo) { fail(L"These edits are %llu MB too big for one disc. Add fewer tracks, or use Start instead, which has no such limit.", (pos - gapTo + 0xfffff) >> 20); goto out; } }
    { W root[PATH]; W *q; wcscpy(root, target); q = wcsrchr(root, L'\\'); if (q) q[1] = 0; if (GetDiskFreeSpaceExW(root, &room, 0, 0) && room.QuadPart < len + (50 << 20)) { fail(L"There is not enough room on that drive. An ISO takes 1.4 GB."); goto out; } }
    o = _wfopen(part, L"w+b"); if (!o) { fail(L"Nothing can be written there:\n%ls", target); goto out; }
    for (pos = 0; pos < len;) { size_t m = len - pos < 4 << 20 ? (size_t)(len - pos) : 4 << 20; if (!rd(d.f, pos, buf, m) || fwrite(buf, 1, m, o) != m) { fail(L"Copying the ISO failed. Is the drive full?"); goto out; } if (halt) { fail(L"Stopped."); goto out; } pos += m; percent = (int)(pos * 95 / len); }
    pb(d.head + 0x428, size); pb(d.head + 0x42c, max(size, d.fstMax));
    if (_fseeki64(o, 0, 0) || fwrite(d.head, 1, 0x440, o) != 0x440 || _fseeki64(o, d.fstAt, 0) || fwrite(t, 1, size, o) != size) { fail(L"Writing the ISO failed."); goto out; }
    for (k = 0; k < nF; k++) if (_fseeki64(o, at[k], 0) || fwrite(F[k].data, 1, F[k].len, o) != F[k].len) { fail(L"Writing the ISO failed."); goto out; }
    if (fflush(o)) { fail(L"Writing the ISO failed."); goto out; } fclose(o); o = 0;
    { Disc c; if (!discOpen(&c, part)) goto out; ok = 1; for (k = 0; k < nF && ok; k++) { u32 l; u8 *b = fromDisc(&c, F[k].path, &l); if (!b || l != F[k].len || memcmp(b, F[k].data, l)) ok = 0; free(b); }
      for (i = 1; i < d.n && ok; i += 7) { u8 *e = d.fst + i * 12, *g = c.fst + i * 12; u32 l = min(be(e + 8), 4u << 20); static u8 *b2; if (e[0] || i == discFind(&d, "fz.title.rel") || i == discFind(&d, "fz.testmode.rel")) continue; if (!b2) b2 = malloc(4 << 20); if (memcmp(e + 4, g + 4, 8) || !rd(d.f, be(e + 4), buf, l) || !rd(c.f, be(g + 4), b2, l) || memcmp(buf, b2, l)) ok = 0; }
      discClose(&c); if (!ok) { fail(L"The check of the finished ISO failed, so it was not kept."); goto out; } }
    percent = 100; if (!MoveFileExW(part, target, MOVEFILE_REPLACE_EXISTING)) { ok = 0; fail(L"The new ISO could not get its name. Is the old one still open?"); }
out: if (o) { fclose(o); if (!ok) DeleteFileW(part); } else if (!ok && percent > 0) DeleteFileW(part); free(t); free(buf); discClose(&d); return ok;
}

/* ---------- settings ---------- */
static W ISO[PATH], DOL[PATH], MODS[16][PATH]; static int nMods;
static void setFile(W *p) { _snwprintf(p, PATH - 1, L"%ls\\settings.txt", HOME); }
static void save(void) { W p[PATH]; FILE *f; int i; char b[PATH * 3]; CreateDirectoryW(HOME, 0); setFile(p); f = _wfopen(p, L"wb"); if (!f) return;
#define LINE(k, s) WideCharToMultiByte(CP_UTF8, 0, s, -1, b, sizeof b, 0, 0), fprintf(f, k "=%s\n", b)
    LINE("game", ISO); LINE("dolphin", DOL); for (i = 0; i < nMods; i++) LINE("edits", MODS[i]); for (i = 0; i < nReps; i++) LINE("replays", REPS[i]); fclose(f); }
static int there(const W *p) { return *p && GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }
static void load(void) { W p[PATH]; FILE *f; static char b[PATH * 3]; setFile(p); f = _wfopen(p, L"rb"); if (!f) return;
    while (fgets(b, sizeof b, f)) { char *v = strchr(b, '='); W w[PATH]; b[strcspn(b, "\r\n")] = 0; if (!v) continue; *v++ = 0; if (!MultiByteToWideChar(CP_UTF8, 0, v, -1, w, PATH) || !there(w)) continue;
        if (!strcmp(b, "game")) wcscpy(ISO, w); else if (!strcmp(b, "dolphin")) wcscpy(DOL, w); else if (!strcmp(b, "edits") && nMods < 16) wcscpy(MODS[nMods++], w); else if (!strcmp(b, "replays") && nReps < 16) wcscpy(REPS[nReps++], w); } fclose(f); }
/* Dolphin in the usual places, newest first */
static FILETIME best;
static void tryDol(const W *p) { WIN32_FILE_ATTRIBUTE_DATA a; if (GetFileAttributesExW(p, 0, &a) && !(a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (!DOL[0] || CompareFileTime(&a.ftLastWriteTime, &best) > 0)) { wcscpy(DOL, p); best = a.ftLastWriteTime; } }
static void seekDol(const W *dir, int depth) { WIN32_FIND_DATAW x; W p[PATH]; HANDLE h; int in; if (_snwprintf(p, PATH - 20, L"%ls\\*", dir) < 0) return; h = FindFirstFileW(p, &x); if (h == INVALID_HANDLE_VALUE) return;
    do { if (!(x.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || x.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT || x.cFileName[0] == '.') continue; in = !_wcsnicmp(x.cFileName, L"dolphin", 7);
        if (_snwprintf(p, PATH - 20, L"%ls\\%ls", dir, x.cFileName) < 0) continue; if (in) { W q[PATH]; _snwprintf(q, PATH - 1, L"%ls\\Dolphin.exe", p); tryDol(q); } if (in ? depth < 3 : depth < 1) seekDol(p, depth + 1); } while (FindNextFileW(h, &x)); FindClose(h); }
static void findDol(void) { W p[PATH]; int c; static const int K[] = {CSIDL_DESKTOPDIRECTORY, CSIDL_PERSONAL, CSIDL_PROGRAM_FILES, CSIDL_LOCAL_APPDATA}; for (c = 0; c < 4; c++) if (SHGetFolderPathW(0, K[c], 0, 0, p) == S_OK) seekDol(p, 0);
    if (SHGetFolderPathW(0, CSIDL_PROFILE, 0, 0, p) == S_OK) { wcscat(p, L"\\Downloads"); seekDol(p, 0); } for (c = 'C'; c <= 'Z'; c++) { _snwprintf(p, PATH - 1, L"%lc:", c); wcscat(p, L"\\"); if (GetDriveTypeW(p) == DRIVE_FIXED) { p[2] = 0; seekDol(p, 0); } } }

/* ---------- updates: only when the button is clicked. Reads download/version.txt on the project's GitHub page: version, size and SHA-256 of the zip ---------- */
#ifndef UPDATE_HOST
#define UPDATE_HOST L"raw.githubusercontent.com"
#define UPDATE_PORT 443
#define UPDATE_PATH L"/vSamGX/bug-cam-gx/main/download/"
#define UPDATE_FLAGS WINHTTP_FLAG_SECURE
#endif
static u8 *fetch(const W *name, u32 max, u32 *len) {
    HINTERNET s = WinHttpOpen(L"BugCamGX", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, 0, 0, 0), c = 0, r = 0; W path[300]; u8 *b = 0; DWORD code = 0, z = sizeof code, got; int ok = 0; *len = 0;
    _snwprintf(path, 299, L"%ls%ls", UPDATE_PATH, name); path[299] = 0;
    if (s) { WinHttpSetTimeouts(s, 10000, 10000, 15000, 15000); c = WinHttpConnect(s, UPDATE_HOST, UPDATE_PORT, 0); }
    if (c) r = WinHttpOpenRequest(c, L"GET", path, 0, 0, 0, UPDATE_FLAGS | WINHTTP_FLAG_REFRESH);
    if (r && WinHttpSendRequest(r, 0, 0, 0, 0, 0, 0) && WinHttpReceiveResponse(r, 0) && WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, 0, &code, &z, 0) && code == 200 && (b = malloc(max + 1)))
        for (;;) { if (!WinHttpReadData(r, b + *len, max + 1 - *len, &got)) break; if (!got) { ok = 1; break; } *len += got; if (*len > max) break; }
    if (r) WinHttpCloseHandle(r); if (c) WinHttpCloseHandle(c); if (s) WinHttpCloseHandle(s);
    if (!ok) { free(b); return 0; }
    b[*len] = 0; return b;
}
static struct { int v[3]; u32 size; char hash[65]; } newest;
static int number3(const char *s, int *v) { return sscanf(s, "v%d.%d.%d", v, v + 1, v + 2) == 3; }
static int updateLook(void) { /* 0 trouble, 1 up to date, 2 there is a newer one */
    u32 n; char *t = (char *)fetch(L"version.txt", 400, &n), own[40]; int me[3], i, ok; if (!t) return fail(L"The GitHub page could not be reached. Check your internet connection and try again.");
    ok = number3(t, newest.v) && sscanf(t, "%*s %u %64[0-9a-f]", &newest.size, newest.hash) == 2 && strlen(newest.hash) == 64 && newest.size < 60000000; free(t); if (!ok) return fail(L"The version information on the GitHub page could not be read. Try again later.");
    WideCharToMultiByte(CP_UTF8, 0, VERSION, -1, own, 40, 0, 0); number3(own, me);
    for (i = 0; i < 3; i++) if (newest.v[i] != me[i]) return newest.v[i] > me[i] ? 2 : 1;
    return 1;
}
static int sameHash(const u8 *b, u32 n, const char *want) { BCRYPT_ALG_HANDLE a; u8 h[32]; char t[65]; int i, ok; if (BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, 0, 0)) return 0; ok = !BCryptHash(a, 0, 0, (u8 *)b, n, h, 32); BCryptCloseAlgorithmProvider(a, 0); for (i = 0; i < 32; i++) sprintf(t + 2 * i, "%02x", h[i]); return ok && !strcmp(t, want); }
static void updateDir(W *d) { _snwprintf(d, PATH - 1, L"%ls\\update", HOME); d[PATH - 1] = 0; }
static void updateTidy(void) { W d[PATH]; int i; updateDir(d); if (GetFileAttributesW(d) == INVALID_FILE_ATTRIBUTES) return; for (i = 0; i < 20; i++) { wipe(d); if (RemoveDirectoryW(d)) return; Sleep(100); } } /* the old program may still be closing */
static int updateGet(void) { /* download, check, put in this program's place. The old one stays until the new one runs */
    W d[PATH], zip[PATH], fresh[PATH], old[PATH], self[PATH], cmd[PATH * 3], sys[MAX_PATH]; u32 n; FILE *f; int ok; u8 *b = fetch(L"Bug-Cam-GX.zip", newest.size, &n), mz[2] = {0};
    if (!b) return fail(L"The download did not work. Nothing was changed. Try again later.");
    if (n != newest.size || !sameHash(b, n, newest.hash)) { free(b); return fail(L"The download was not complete, or the page is just being updated. Nothing was changed. Try again in a few minutes."); }
    CreateDirectoryW(HOME, 0); updateDir(d); wipe(d); CreateDirectoryW(d, 0); _snwprintf(zip, PATH - 1, L"%ls\\new.zip", d); _snwprintf(fresh, PATH - 1, L"%ls\\Bug Cam GX\\Bug Cam GX.exe", d); _snwprintf(old, PATH - 1, L"%ls\\old.exe", d);
    f = _wfopen(zip, L"wb"); ok = f && fwrite(b, 1, n, f) == n; if (f && fclose(f)) ok = 0; free(b); if (!ok) return fail(L"The download could not be saved. Is the disk full, or the folder protected? Nothing was changed.");
    GetSystemDirectoryW(sys, MAX_PATH); _snwprintf(cmd, PATH * 3 - 1, L"\"%ls\\tar.exe\" -xf \"%ls\" -C \"%ls\"", sys, zip, d);
    if (run(cmd, d, 1) || !(f = _wfopen(fresh, L"rb"))) return fail(L"The download could not be unzipped. Nothing was changed.");
    ok = fread(mz, 1, 2, f) == 2 && mz[0] == 'M' && mz[1] == 'Z'; fclose(f); if (!ok) return fail(L"The download does not hold the program. Nothing was changed.");
    GetModuleFileNameW(0, self, PATH); if (!MoveFileExW(self, old, 0)) return fail(L"This program could not be replaced. Move it to a folder of your own, such as Documents, and try again.");
    if (!MoveFileExW(fresh, self, MOVEFILE_COPY_ALLOWED)) { MoveFileExW(old, self, 0); return fail(L"The new version could not be put in place. The old one is still here."); }
    return 1;
}
static int updateStart(void) { W self[PATH], cmd[PATH + 4]; int i; GetModuleFileNameW(0, self, PATH); _snwprintf(cmd, PATH + 3, L"\"%ls\"", self); for (i = 0; i < 30; i++) { if (!run(cmd, 0, 0)) return 1; Sleep(500); } return 0; } /* a virus scanner may hold a new file for a moment */

#include "hands.h"
/* ---------- the window ---------- */
enum { B_ISO = 10, B_DOL, B_FOLDER, B_ZIP, B_CLEAR, B_START, B_MAKE, B_UPDATE, B_REPLAY, B_REPDIR, B_REPOFF };
static HWND win; static HFONT big, mid, small_; static int dpi = 96, busy, hot; static W status[1200] = L"", target[PATH]; static int statusBad;
static int S(int v) { return MulDiv(v, dpi, 96); }
static void tell(const W *s, int bad) { wcsncpy(status, s, 1199); statusBad = bad; InvalidateRect(win, 0, 0); }
static void sync(void) { int i; for (i = B_ISO; i <= B_REPOFF; i++) EnableWindow(GetDlgItem(win, i), !busy && !(i == B_CLEAR && !nMods) && !(i == B_REPOFF && !nReps) && !((i == B_REPLAY || i == B_REPDIR) && nReps >= 16) && !((i == B_START || i == B_MAKE) && !ISO[0]) && !((i == B_FOLDER || i == B_ZIP) && nMods >= 16)); InvalidateRect(win, 0, 0); }
static DWORD WINAPI work(void *mode) {
    int ok; static W note[1200];
    if (mode == (void *)2) { ok = updateLook(); PostMessageW(win, WM_APP + 1, ok, 0); return 0; }
    if (mode == (void *)3) { ok = updateGet(); if (ok) ok = 1 + updateStart(); PostMessageW(win, WM_APP + 2, ok, 0); return 0; }
    if (mode) { percent = 0; ok = makeIso(ISO, target, MODS, nMods); if (ok) _snwprintf(note, 1199, L"The new ISO is ready: %ls", target); }
    else {
        W out[PATH], json[PATH], cmd[PATH * 3], dir[PATH], *q; _snwprintf(out, PATH - 1, L"%ls\\mod", HOME); ok = makePack(ISO, out, MODS, nMods, json);
        if (ok) { wcscpy(dir, DOL); q = wcsrchr(dir, L'\\'); if (q) *q = 0; _snwprintf(cmd, PATH * 3 - 1, L"\"%ls\" -C Dolphin.Core.EnableCheats=False -e \"%ls\"", DOL, json); if (run(cmd, dir, 0) < 0) ok = fail(L"Dolphin could not be started. Choose Dolphin.exe again."); else wcscpy(note, L"Starting in Dolphin. On the title screen, press Start and choose DEBUG CAMERA.\nKeyboard and mouse: click in the game, and leave this window open. Alt lets the mouse go.\nGraphics: the button in Dolphin's main window. Cheat codes are off for this run."); }
    }
    if (ok && nTracks) _snwprintf(note + wcslen(note), 1199 - wcslen(note), L"\nYour %d edited track%ls at the end of the track list.", nTracks, nTracks > 1 ? L"s are" : L" is");
    if (ok && nReps) { _snwprintf(note + wcslen(note), 1199 - wcslen(note), nTapes ? L"\n%d replay%ls to choose from in the menu, page REPLAYS." : L"\nNo replay could be used.", nTapes, nTapes == 1 ? L"" : L"s"); if (nOut) _snwprintf(note + wcslen(note), 1199 - wcslen(note), L" %d left out: only Time Attack replays, at most 63.", nOut); }
    clearFiles(); PostMessageW(win, WM_APP, ok, (LPARAM)(ok ? note : err)); return 0;
}
static int dolphinOpen(void) { PROCESSENTRY32W e = {sizeof e}; int n = 0; HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (h == INVALID_HANDLE_VALUE) return 0; if (Process32FirstW(h, &e)) do n += !_wcsicmp(e.szExeFile, L"Dolphin.exe"); while (Process32NextW(h, &e)); CloseHandle(h); return n; }
static void go(int iso) { if (busy) return; busy = 1; percent = -1; tell(iso ? L"Making the ISO..." : L"Getting ready...", 0); sync(); if (iso) SetTimer(win, 1, 200, 0); CloseHandle(CreateThread(0, 0, work, (void *)(INT_PTR)iso, 0, 0)); }
static void later(int mode, const W *s) { busy = 1; percent = -1; tell(s, 0); sync(); CloseHandle(CreateThread(0, 0, work, (void *)(INT_PTR)mode, 0, 0)); }
static int pick(W *p, const W *filter, const W *title, int saveIt) { OPENFILENAMEW o = {sizeof o}; W b[PATH] = L""; if (saveIt) wcscpy(b, L"F-Zero GX Bug Cam.iso"); o.hwndOwner = win; o.lpstrFilter = filter; o.lpstrFile = b; o.nMaxFile = PATH; o.lpstrTitle = title; o.lpstrDefExt = saveIt ? L"iso" : 0; o.Flags = OFN_NOCHANGEDIR | OFN_HIDEREADONLY | (saveIt ? OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST : OFN_FILEMUSTEXIST); if (!(saveIt ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o))) return 0; wcscpy(p, b); return 1; }
static void setIso(const W *p) { Disc d; if (!discOpen(&d, p)) { tell(err, 1); return; } discClose(&d); wcscpy(ISO, p); save(); tell(L"Ready.", 0); sync(); }
static void addMod(const W *p) { int i; for (i = 0; i < nMods; i++) if (!_wcsicmp(MODS[i], p)) return; if (nMods < 16) { wcscpy(MODS[nMods++], p); save(); tell(L"Added.", 0); sync(); } }
static void addRep(const W *p) { int i; for (i = 0; i < nReps; i++) if (!_wcsicmp(REPS[i], p)) return; if (nReps < 16) { wcscpy(REPS[nReps++], p); save(); tell(L"Added.", 0); sync(); } else tell(L"The list is full. Put the replays in one folder and add that.", 1); }
static void drop(const W *p) { DWORD a = GetFileAttributesW(p); const W *e = wcsrchr(p, L'.'), *n = wcsrchr(p, L'\\'); if (a == INVALID_FILE_ATTRIBUTES || wcslen(p) >= PATH) return; if (!(a & FILE_ATTRIBUTE_DIRECTORY) && isReplay(p)) addRep(p); else if (a & FILE_ATTRIBUTE_DIRECTORY) { clearTapes(); seekTapes(p, 0); if (nTapes + nOut) addRep(p); else addMod(p); clearTapes(); } else if (isZip(p)) addMod(p); else if (n && !_wcsicmp(n + 1, L"Dolphin.exe")) { wcscpy(DOL, p); save(); sync(); } else if (e) setIso(p); }
static void words(HDC h, HFONT f, COLORREF c, int x, int y, int w, int t, const W *s, UINT fl) { RECT r = {S(x), S(y), S(x + w), S(y + t)}; SelectObject(h, f); SetTextColor(h, c); SetBkMode(h, TRANSPARENT); DrawTextW(h, s, -1, &r, fl | DT_NOPREFIX); }
static void box(HDC h, int x, int y, int w, int t, COLORREF fill, COLORREF edge) { RECT r = {S(x), S(y), S(x + w), S(y + t)}; HBRUSH b = CreateSolidBrush(fill), e = CreateSolidBrush(edge); FillRect(h, &r, b); FrameRect(h, &r, e); DeleteObject(b); DeleteObject(e); }
static void grad(HDC h, RECT r, COLORREF a, COLORREF b, int across) { TRIVERTEX v[2] = {{r.left, r.top, GetRValue(a) << 8, GetGValue(a) << 8, GetBValue(a) << 8, 0}, {r.right, r.bottom, GetRValue(b) << 8, GetGValue(b) << 8, GetBValue(b) << 8, 0}}; GRADIENT_RECT g = {0, 1}; GradientFill(h, v, 2, &g, 1, across ? GRADIENT_FILL_RECT_H : GRADIENT_FILL_RECT_V); }
#define CYAN RGB(90, 220, 255)
#define GOLD RGB(255, 200, 40)
#define PALE RGB(150, 175, 205)
static void draw(HDC h) {
    RECT r; int i; W l[2400] = L""; GetClientRect(win, &r); grad(h, r, RGB(4, 10, 30), RGB(0, 44, 92), 0);
    r.top = S(18); r.bottom = S(66); { HBRUSH b = CreateSolidBrush(RGB(0, 6, 20)); FillRect(h, &r, b); DeleteObject(b); b = CreateSolidBrush(CYAN); r.bottom = r.top + S(2); FillRect(h, &r, b); r.top = S(64); r.bottom = S(66); FillRect(h, &r, b); DeleteObject(b); }
    words(h, big, RGB(255, 255, 255), 0, 20, 640, 44, L"BUG CAM GX", DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    words(h, mid, CYAN, 24, 82, 500, 22, L"Your F-Zero GX ISO (Japanese version)", 0); box(h, 24, 106, 470, 30, RGB(0, 6, 20), RGB(40, 80, 120)); words(h, small_, ISO[0] ? RGB(235, 240, 250) : PALE, 32, 106, 454, 30, ISO[0] ? ISO : L"Choose it, or drop it on this window", DT_VCENTER | DT_SINGLELINE | DT_PATH_ELLIPSIS);
    words(h, mid, CYAN, 24, 148, 500, 22, L"Dolphin", 0); box(h, 24, 172, 470, 30, RGB(0, 6, 20), RGB(40, 80, 120)); words(h, small_, DOL[0] ? RGB(235, 240, 250) : PALE, 32, 172, 454, 30, DOL[0] ? DOL : L"Not found. Choose Dolphin.exe", DT_VCENTER | DT_SINGLELINE | DT_PATH_ELLIPSIS);
    words(h, mid, CYAN, 24, 214, 590, 22, L"GX Track Texture Studio edits (optional)", 0); box(h, 24, 238, 470, 92, RGB(0, 6, 20), RGB(40, 80, 120));
    if (!nMods) words(h, small_, PALE, 32, 244, 454, 80, L"To look at your own tracks, add the Studio's export folder or a mod pack zip. They appear at the end of the track list.", DT_WORDBREAK);
    for (i = 0; i < nMods && i < 4; i++) { if (i == 3 && nMods > 4) _snwprintf(l, 2399, L"and %d more", nMods - 3); else wcscpy(l, MODS[i]); words(h, small_, RGB(235, 240, 250), 32, 242 + i * 21, 454, 21, l, DT_SINGLELINE | DT_VCENTER | DT_PATH_ELLIPSIS); }
    words(h, mid, CYAN, 24, 342, 590, 22, L"Replays (optional)", 0); box(h, 24, 366, 470, 60, RGB(0, 6, 20), RGB(40, 80, 120));
    if (!nReps) words(h, small_, PALE, 32, 370, 454, 54, L"Watch your own runs from any camera: add .gci files, .raw memory cards, or a folder with them. They are only read.", DT_WORDBREAK);
    for (i = 0; i < nReps && i < 2; i++) { if (i == 1 && nReps > 2) _snwprintf(l, 2399, L"and %d more", nReps - 1); else wcscpy(l, REPS[i]); words(h, small_, RGB(235, 240, 250), 32, 374 + i * 21, 454, 21, l, DT_SINGLELINE | DT_VCENTER | DT_PATH_ELLIPSIS); }
    wcscpy(l, status); if (busy && percent >= 0) _snwprintf(l, 2399, L"Making the ISO: %d %%", percent); words(h, small_, statusBad ? RGB(255, 140, 120) : RGB(235, 240, 250), 24, 512, 592, 78, l, DT_WORDBREAK);
    words(h, small_, PALE, 24, 598, 300, 26, VERSION, DT_VCENTER | DT_SINGLELINE);
}
static void button(DRAWITEMSTRUCT *d) {
    W t[40]; RECT r = d->rcItem; int off = d->itemState & ODS_DISABLED, down = d->itemState & ODS_SELECTED, main = d->CtlID == B_START, on = d->itemState & ODS_FOCUS || hot == (int)d->CtlID; COLORREF e = off ? RGB(50, 66, 90) : main || on ? GOLD : CYAN; HBRUSH b;
    grad(d->hDC, r, RGB(0, 6, 20), off ? RGB(8, 18, 40) : main ? down ? RGB(110, 60, 0) : RGB(160, 90, 0) : down ? RGB(0, 40, 80) : RGB(10, 60, 110), 1); b = CreateSolidBrush(e); FrameRect(d->hDC, &r, b); if (main || on) { InflateRect(&r, -1, -1); FrameRect(d->hDC, &r, b); } DeleteObject(b);
    GetWindowTextW(d->hwndItem, t, 40); SelectObject(d->hDC, main ? mid : small_); SetBkMode(d->hDC, TRANSPARENT); SetTextColor(d->hDC, off ? RGB(90, 105, 130) : main ? GOLD : RGB(235, 240, 250)); DrawTextW(d->hDC, t, -1, &d->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM l) {
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT p; RECT r; HDC h = BeginPaint(w, &p), c = CreateCompatibleDC(h); HBITMAP b; HGDIOBJ o; GetClientRect(w, &r); b = CreateCompatibleBitmap(h, r.right, r.bottom); o = SelectObject(c, b); draw(c); BitBlt(h, 0, 0, r.right, r.bottom, c, 0, 0, SRCCOPY); SelectObject(c, o); DeleteObject(b); DeleteDC(c); EndPaint(w, &p); return 0; }
    case WM_DRAWITEM: button((DRAWITEMSTRUCT *)l); return 1;
    case WM_SETCURSOR: { int i = GetDlgCtrlID((HWND)a); if (i != hot) { int z = hot; hot = i; if (z) InvalidateRect(GetDlgItem(w, z), 0, 0); if (i) InvalidateRect(GetDlgItem(w, i), 0, 0); } break; }
    case WM_TIMER: { RECT r = {0, S(506), S(640), S(600)}; InvalidateRect(w, &r, 0); return 0; }
    case WM_APP: if (halt) { DestroyWindow(w); return 0; } busy = 0; percent = -1; KillTimer(w, 1); tell((W *)l, !a); sync(); return 0;
    case WM_APP + 1: { W q[400]; busy = 0; if (halt) { DestroyWindow(w); return 0; } sync(); if (!a) tell(err, 1); else if (a == 1) { _snwprintf(q, 399, L"You have the newest version, %ls.", VERSION); tell(q, 0); }
        else { _snwprintf(q, 399, L"Version v%d.%d.%d is available. You have %ls.\n\nUpdate now? Bug Cam GX will close and open again. Your settings stay.", newest.v[0], newest.v[1], newest.v[2], VERSION); tell(L"There is a newer version.", 0); if (MessageBoxW(w, q, L"Bug Cam GX", MB_YESNO | MB_ICONQUESTION) == IDYES) later(3, L"Downloading the new version..."); } return 0; }
    case WM_APP + 2: busy = 0; if (a == 2) { DestroyWindow(w); return 0; } sync(); if (!a) tell(err, 1); else tell(L"The new version is in place. Close this window and start Bug Cam GX again.", 0); return 0;
    case WM_DROPFILES: { W p[PATH]; UINT i, n = DragQueryFileW((HDROP)a, ~0u, 0, 0); if (!busy) for (i = 0; i < n; i++) if (DragQueryFileW((HDROP)a, i, p, PATH)) drop(p); DragFinish((HDROP)a); return 0; }
    case WM_COMMAND: { W p[PATH]; if (busy) return 0; switch (LOWORD(a)) {
        case B_ISO: if (pick(p, L"GameCube disc image (*.iso; *.gcm)\0*.iso;*.gcm\0All files\0*.*\0", L"Choose your Japanese F-Zero GX ISO", 0)) setIso(p); break;
        case B_DOL: if (pick(p, L"Dolphin.exe\0*.exe\0", L"Choose Dolphin.exe", 0)) { wcscpy(DOL, p); save(); sync(); } break;
        case B_ZIP: if (pick(p, L"Mod pack (*.zip)\0*.zip\0", L"Choose a mod pack made with GX Track Texture Studio", 0)) addMod(p); break;
        case B_FOLDER: { BROWSEINFOW b = {0}; LPITEMIDLIST q; b.hwndOwner = w; b.lpszTitle = L"Choose the Studio's export folder"; b.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE; q = SHBrowseForFolderW(&b); if (q) { if (SHGetPathFromIDListW(q, p)) addMod(p); CoTaskMemFree(q); } break; }
        case B_REPLAY: { static W b[8192]; OPENFILENAMEW o = {sizeof o}; W *q; b[0] = 0; o.hwndOwner = w; o.lpstrFilter = L"Replays (*.gci; *.raw)\0*.gci;*.raw\0"; o.lpstrFile = b; o.nMaxFile = 8192; o.lpstrTitle = L"Choose replays or memory cards"; o.Flags = OFN_NOCHANGEDIR | OFN_HIDEREADONLY | OFN_FILEMUSTEXIST | OFN_ALLOWMULTISELECT | OFN_EXPLORER;
            if (!GetOpenFileNameW(&o)) break; q = b + wcslen(b) + 1; if (!*q) addRep(b); else for (; *q; q += wcslen(q) + 1) if (_snwprintf(p, PATH - 1, L"%ls\\%ls", b, q) > 0) addRep(p); break; }
        case B_REPDIR: { BROWSEINFOW b = {0}; LPITEMIDLIST q; b.hwndOwner = w; b.lpszTitle = L"Choose a folder with replays (.gci or .raw), such as Dolphin's GC folder"; b.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE; q = SHBrowseForFolderW(&b); if (q) { if (SHGetPathFromIDListW(q, p)) { clearTapes(); seekTapes(p, 0); if (nTapes) addRep(p); else tell(L"There are no Time Attack replays in that folder.", 1); clearTapes(); } CoTaskMemFree(q); } break; }
        case B_REPOFF: nReps = 0; save(); tell(L"The replays were taken off the list. Your files are still there.", 0); sync(); break;
        case B_UPDATE: later(2, L"Looking for a newer version..."); break;
        case B_CLEAR: nMods = 0; save(); tell(L"The edits were taken off the list. Your files are still there.", 0); sync(); break;
        case B_START: if (!there(DOL)) { tell(L"Choose Dolphin.exe first. You can get Dolphin at dolphin-emu.org.", 1); break; }
            if (dolphinOpen() && MessageBoxW(w, L"Dolphin is already open. A GameCube controller adapter only works in one Dolphin at a time, so your controller may do nothing in the new window.\n\nClose the open Dolphin first, then press OK.", L"Bug Cam GX", MB_OKCANCEL | MB_ICONINFORMATION) != IDOK) break;
            go(0); break;
        case B_MAKE: if (pick(target, L"GameCube disc image (*.iso)\0*.iso\0", L"Save the new ISO as", 1)) go(1); break; } return 0; }
    case WM_CLOSE: if (busy && percent >= 0 && MessageBoxW(w, L"The ISO is not finished. Stop and close?", L"Bug Cam GX", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0; if (busy) { halt = 1; return 0; } /* the unfinished file is taken away first */ DestroyWindow(w); return 0;
    case WM_DESTROY: hbRelease(); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, a, l);
}
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, LPWSTR line, int show) {
    int n, i; W **v = CommandLineToArgvW(GetCommandLineW(), &n), *q; MSG m; WNDCLASSW c = {0}; RECT r; HDC h;
    static const struct { int id, x, y, w, t; const W *s; } BT[] = {{B_ISO, 504, 106, 112, 30, L"Choose..."}, {B_DOL, 504, 172, 112, 30, L"Choose..."}, {B_FOLDER, 504, 238, 112, 28, L"Add folder..."}, {B_ZIP, 504, 270, 112, 28, L"Add zip..."}, {B_CLEAR, 504, 302, 112, 28, L"Clear"}, {B_START, 24, 448, 380, 48, L"START IN DOLPHIN"}, {B_MAKE, 416, 448, 200, 48, L"Make a new ISO..."}, {B_UPDATE, 456, 598, 160, 26, L"Check for updates"}, {B_REPLAY, 504, 366, 112, 28, L"Add replays..."}, {B_REPDIR, 504, 398, 54, 28, L"Folder"}, {B_REPOFF, 562, 398, 54, 28, L"Clear"}};
    GetModuleFileNameW(0, HOME, PATH - 40); q = wcsrchr(HOME, L'\\'); if (q) { wcscpy(q + 1, L"Debug Cam GX data"); /* the folder of versions before the new name is used on */ if (GetFileAttributesW(HOME) == INVALID_FILE_ATTRIBUTES) wcscpy(q + 1, L"Bug Cam GX data"); }
    if (n > 3 && (!wcscmp(v[1], L"--pack") || !wcscmp(v[1], L"--iso"))) { W js[PATH]; int ok; CreateDirectoryW(HOME, 0); for (i = 4; i < n; i++) if (!wcscmp(v[i], L"--replays") && i + 1 < n) { if (nReps < 16) wcsncpy(REPS[nReps++], v[i + 1], PATH - 1); i++; } else if (nMods < 16) wcsncpy(MODS[nMods++], v[i], PATH - 1); ok = v[1][2] == 'p' ? makePack(v[2], v[3], MODS, nMods, js) : makeIso(v[2], v[3], MODS, nMods); if (!ok) { HANDLE o = GetStdHandle(STD_ERROR_HANDLE); char b[2400]; DWORD z; int k = WideCharToMultiByte(CP_UTF8, 0, err, -1, b, 2400, 0, 0); if (k > 0) WriteFile(o, b, k - 1, &z, 0); } return !ok; }
    if (n == 3 && !wcscmp(v[1], L"--hands")) return handsRun((void *)(UINT_PTR)_wtoi(v[2]));
    SetProcessDPIAware(); CoInitializeEx(0, COINIT_APARTMENTTHREADED); h = GetDC(0); dpi = GetDeviceCaps(h, LOGPIXELSX); ReleaseDC(0, h);
    big = CreateFontW(-S(26), 0, 0, 0, 700, 0, 0, 0, 0, 0, 0, 5, 0, L"Bahnschrift"); mid = CreateFontW(-S(15), 0, 0, 0, 600, 0, 0, 0, 0, 0, 0, 5, 0, L"Segoe UI"); small_ = CreateFontW(-S(13), 0, 0, 0, 400, 0, 0, 0, 0, 0, 0, 5, 0, L"Segoe UI");
    c.lpfnWndProc = proc; c.hInstance = inst; c.lpszClassName = L"DebugCamGX"; c.hCursor = LoadCursor(0, IDC_ARROW); c.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); RegisterClassW(&c);
    r.left = r.top = 0; r.right = S(640); r.bottom = S(636); AdjustWindowRect(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, 0);
    win = CreateWindowExW(WS_EX_ACCEPTFILES, c.lpszClassName, TITLE, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, inst, 0);
    for (i = 0; i < 11; i++) CreateWindowW(L"BUTTON", BT[i].s, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, S(BT[i].x), S(BT[i].y), S(BT[i].w), S(BT[i].t), win, (HMENU)(INT_PTR)BT[i].id, inst, 0);
    updateTidy(); load(); if (!DOL[0]) findDol(); wcscpy(status, ISO[0] ? L"Ready." : L"Choose your ISO to begin. It is only read, never changed."); for (i = 1; i < n; i++) drop(v[i]); sync(); ShowWindow(win, show); CloseHandle(CreateThread(0, 0, handsRun, 0, 0, 0));
    while (GetMessageW(&m, 0, 0, 0) > 0) if (!IsDialogMessageW(win, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    return 0;
}
