/* Keyboard and mouse for the camera. While our mod runs in Dolphin and the game window is in front, keys and mouse go into the block "hands" of the mod (src/input.h has the same layout).
   Only that block is written, only when its mark and its own address are right. The mouse is caught when the mod asks for it, and free again when the game is not in front, with Alt, or when the controller is used. */
enum { HB_SELF = 16, HB_WANT = 24, HB_DX = 32, HB_DY = 36, HB_WHEEL = 40, HB_HELD = 44, HB_QUEUE = 76, HB_QUEUED = 140, HB_BEAT = 144, HB_SIZE = 148, WM_FEED = WM_APP + 9 };
static struct { HANDLE game; DWORD pid; u8 *ram; u32 at, want, dx, dy, wheel, queued, beat; u8 held[32], queue[64]; HWND front, shade; int caught, free, wheelRest, look; POINT was; DWORD test; } hb;

static int hbRead(u32 at, void *b, SIZE_T n) { SIZE_T r = 0; return ReadProcessMemory(hb.game, hb.ram + (at & 0x1ffffff), b, n, &r) && r == n; }
static void hbRelease(void) { if (!hb.caught) return; hb.caught = 0; ClipCursor(0); ShowWindow(hb.shade, SW_HIDE); SetCursorPos(hb.was.x, hb.was.y); }
static void hbLeave(void) { hbRelease(); if (hb.game) CloseHandle(hb.game); hb.game = 0; hb.pid = 0; hb.ram = 0; hb.at = hb.want = 0; }
static int hbRam(void) { /* the console's memory inside Dolphin */
    MEMORY_BASIC_INFORMATION m; u8 *p = 0; char b[6]; SIZE_T r;
    while (VirtualQueryEx(hb.game, p, &m, sizeof m)) { if (m.State == MEM_COMMIT && m.Type == MEM_MAPPED && m.RegionSize >= 0x1800000 && ReadProcessMemory(hb.game, m.BaseAddress, b, 6, &r) && r == 6 && !memcmp(b, "GFZJ01", 6)) { hb.ram = m.BaseAddress; return 1; } p = (u8 *)m.BaseAddress + m.RegionSize; }
    return 0;
}
static int hbFind(void) { /* the block in it: a copy of our file may lie in memory too, only the living one knows its own address */
    static const char MARK[16] = "BUG CAM HANDS 1"; const u32 all = 0x1800000; u8 *b, h[HB_SIZE]; u32 i; int ok = 0;
    if (!hb.ram && !hbRam()) return 0;
    b = malloc(all); if (!b) return 0;
    if (!hbRead(0, b, all)) hb.ram = 0;
    else for (i = 0; i + HB_SIZE <= all; i += 4) if (b[i] == 'B' && !memcmp(b + i, MARK, 16) && be(b + i + HB_SELF) == (0x80000000u | i)) { ok = 1; break; }
    free(b); if (!ok || !hbRead(i, h, HB_SIZE)) return 0;
    hb.at = i; hb.dx = be(h + HB_DX); hb.dy = be(h + HB_DY); hb.wheel = be(h + HB_WHEEL); hb.queued = be(h + HB_QUEUED); hb.beat = be(h + HB_BEAT); memset(hb.held, 0, 32); memset(hb.queue, 0, 64); return 1;
}
static void hbKey(int k, int on) {
    u8 bit = 1 << (k & 7); if (k < 1 || k > 254) return;
    if (!on) { hb.held[k >> 3] &= ~bit; return; }
    if (hb.held[k >> 3] & bit) return; /* the keyboard repeats a held key */
    hb.held[k >> 3] |= bit; if (k == VK_MENU) { hb.free = 1; return; }
    hb.queue[hb.queued & 63] = k; hb.queued++;
}
static int inside(void) { POINT p; RECT r; if (hb.test) return 1; if (!GetCursorPos(&p) || !ScreenToClient(hb.front, &p) || !GetClientRect(hb.front, &r)) return 0; return PtInRect(&r, p); }
static void hbButton(int k, int on) { if (on && !hb.caught && !inside()) return; if (on && hb.want && hb.free) { hb.free = 0; return; } if (on) hb.free = 0; hbKey(k, on); } /* the click that catches the mouse again does nothing else */
static void hbMove(int x, int y, int wheel) { if (!hb.caught) return; hb.dx += x; hb.dy += y; hb.wheelRest += wheel; hb.wheel += hb.wheelRest / 120; hb.wheelRest %= 120; }
static LRESULT CALLBACK hbProc(HWND w, UINT m, WPARAM a, LPARAM l) {
    if (m == WM_SETCURSOR) { SetCursor(0); return 1; }
    if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (m == WM_FEED && hb.test && hb.at) { if (a >> 8 == 2) hbMove((short)LOWORD(l), (short)HIWORD(l), 0); else if (a >> 8 == 3) hbMove(0, 0, (int)l); else if ((a & 255) < 5) hbButton(a & 255, a >> 8); else hbKey(a & 255, a >> 8); return 0; } /* tests */
    if (m == WM_INPUT && hb.at && hb.front && !hb.test) {
        RAWINPUT r; UINT n = sizeof r;
        if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1) {
            if (r.header.dwType == RIM_TYPEKEYBOARD) hbKey(r.data.keyboard.VKey, !(r.data.keyboard.Flags & RI_KEY_BREAK));
            else if (r.header.dwType == RIM_TYPEMOUSE) {
                USHORT f = r.data.mouse.usButtonFlags;
                hbMove(r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE ? 0 : r.data.mouse.lLastX, r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE ? 0 : r.data.mouse.lLastY, f & RI_MOUSE_WHEEL ? (short)r.data.mouse.usButtonData : 0);
                if (f & RI_MOUSE_LEFT_BUTTON_DOWN) hbButton(1, 1); if (f & RI_MOUSE_LEFT_BUTTON_UP) hbButton(1, 0); if (f & RI_MOUSE_RIGHT_BUTTON_DOWN) hbButton(2, 1); if (f & RI_MOUSE_RIGHT_BUTTON_UP) hbButton(2, 0); if (f & RI_MOUSE_MIDDLE_BUTTON_DOWN) hbButton(4, 1); if (f & RI_MOUSE_MIDDLE_BUTTON_UP) hbButton(4, 0);
            }
        }
    }
    return DefWindowProcW(w, m, a, l);
}
static void hbFront(void) { /* is a running game in front? Dolphin's own windows have no game in their title */
    HWND w = GetForegroundWindow(); DWORD id = 0; W t[300], p[PATH], *q; DWORD n = PATH; HANDLE h;
    if (hb.test) { id = hb.test; w = hb.shade; }
    else { if (!w || !GetWindowTextW(w, t, 300) || !wcsstr(t, L"GFZJ01")) w = 0; if (w) GetWindowThreadProcessId(w, &id); }
    hb.front = 0; if (!w) return;
    if (id != hb.pid) {
        hbLeave(); h = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION, 0, id); if (!h) return;
        if (!QueryFullProcessImageNameW(h, 0, p, &n) || !(q = wcsrchr(p, L'\\')) || _wcsicmp(q + 1, L"Dolphin.exe")) { CloseHandle(h); return; }
        hb.game = h; hb.pid = id; hb.look = 0;
    }
    hb.front = w;
}
static void hbStep(void) { /* about 250 times a second */
    u8 h[32], b[HB_SIZE]; SIZE_T r;
    hbFront(); if (!hb.front) { hbRelease(); memset(hb.held, 0, 32); }
    if (!hb.game) return;
    if (!hb.at) { if (hb.front && --hb.look < 0) { hb.look = 100; hbFind(); } return; }
    if (!hbRead(hb.at, h, 32) || memcmp(h, "BUG CAM HANDS 1", 16) || be(h + HB_SELF) != (0x80000000u | hb.at)) { hbRelease(); hb.at = hb.want = 0; hb.ram = 0; hb.look = 50; return; } /* the camera was left, or Dolphin closed */
    hb.want = be(h + HB_WANT);
    if (hb.want && hb.front && !hb.free) {
        if (!hb.caught) { if (!hb.test) { RECT c; POINT m; GetClientRect(hb.front, &c); m.x = c.right / 2; m.y = c.bottom / 2; ClientToScreen(hb.front, &m); GetCursorPos(&hb.was); SetWindowPos(hb.shade, HWND_TOPMOST, m.x - 24, m.y - 24, 48, 48, SWP_NOACTIVATE | SWP_SHOWWINDOW); SetCursorPos(m.x, m.y); } hb.caught = 1; }
        if (!hb.test) { RECT c; GetWindowRect(hb.shade, &c); InflateRect(&c, -16, -16); ClipCursor(&c); } /* other programs may take it away: ask again */
    } else hbRelease();
    if (!hb.want) hb.free = 0;
    pb(b + HB_DX, hb.dx); pb(b + HB_DY, hb.dy); pb(b + HB_WHEEL, hb.wheel); memcpy(b + HB_HELD, hb.held, 32); memcpy(b + HB_QUEUE, hb.queue, 64); pb(b + HB_QUEUED, hb.queued); pb(b + HB_BEAT, ++hb.beat);
    WriteProcessMemory(hb.game, hb.ram + hb.at + HB_DX, b + HB_DX, HB_SIZE - HB_DX, &r);
}
static DWORD WINAPI handsRun(void *pid) { /* pid: only for tests, input then comes as messages */
    WNDCLASSW c = {0}; RAWINPUTDEVICE d[2] = {{1, 2, RIDEV_INPUTSINK, 0}, {1, 6, RIDEV_INPUTSINK, 0}}; MSG m; HANDLE alive = 0;
    hb.test = (DWORD)(UINT_PTR)pid; c.lpfnWndProc = hbProc; c.hInstance = GetModuleHandleW(0); c.lpszClassName = L"BugCamHands"; RegisterClassW(&c);
    W name[60] = L""; if (hb.test) _snwprintf(name, 59, L"Bug Cam GX test %lu", hb.test);
    hb.shade = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, c.lpszClassName, name, WS_POPUP, 0, 0, 48, 48, 0, 0, c.hInstance, 0); SetLayeredWindowAttributes(hb.shade, 0, 1, LWA_ALPHA); /* as good as invisible; it only hides the mouse pointer over the game */
    if (hb.test) { alive = OpenProcess(SYNCHRONIZE, 0, hb.test); if (!alive) return 1; } else { d[0].hwndTarget = d[1].hwndTarget = hb.shade; if (!RegisterRawInputDevices(d, 2, sizeof *d)) return 1; }
    for (;;) {
        MsgWaitForMultipleObjects(0, 0, 0, hb.game ? 4 : 200, QS_ALLINPUT);
        while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) { hbLeave(); return 0; } DispatchMessageW(&m); }
        hbStep(); if (alive && WaitForSingleObject(alive, 0) == WAIT_OBJECT_0) { hbLeave(); return 0; }
    }
}
