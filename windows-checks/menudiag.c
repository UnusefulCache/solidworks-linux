/* menudiag.exe: when do submenus open and close while the pointer moves over a menu? Moves and clicks the real pointer by itself,
 * needs about 35 seconds; please don't touch mouse or keyboard. x86_64-w64-mingw32-gcc -O2 -o menudiag.exe menudiag.c -luser32
 * The menu: 0 plain, 1 submenu, 2 submenu, 3 plain, 4 submenu. Output, times in ms from the last step ("->"):
 * sel = the program is told about an entry, open/close = submenu, high = highlighted entries of the first menu, win = visible menu windows */
#include <stdio.h>
#include <string.h>
#include <windows.h>
#define AWAY -1
#define CLICK 1000
#define KEY 2000
static HWND owner; static HMENU menu, sub[5], bar; static volatile DWORD t0; static volatile int stop; static const int *path; static CRITICAL_SECTION cs; static BOOL use_bar;
static void say(const char *f, int a) { EnterCriticalSection(&cs); printf(" %lu:", GetTickCount() - t0); printf(f, a); LeaveCriticalSection(&cs); }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    int i;
    if (m == WM_MENUSELECT) { if (HIWORD(w) == 0xffff) return 0; if ((HMENU)l == menu) say("sel%d", HIWORD(w) & MF_POPUP ? LOWORD(w) : LOWORD(w) - 10); else if ((HMENU)l == bar) say("bar%d", LOWORD(w)); else say("sub%d", LOWORD(w)); return 0; }
    if (m == WM_INITMENUPOPUP || m == WM_UNINITMENUPOPUP) { for (i = 0; i < 5; i++) if (sub[i] == (HMENU)w) say(m == WM_INITMENUPOPUP ? "open%d" : "close%d", i); return 0; }
    if (m == WM_COMMAND) { say("command%d", LOWORD(w)); return 0; }
    if (m == WM_APP) { EndMenu(); return 0; }
    return DefWindowProcA(h, m, w, l);
}
static BOOL CALLBACK count(HWND h, LPARAM l) { char c[20]; if (IsWindowVisible(h) && GetClassNameA(h, c, 20) && !strcmp(c, "#32768")) ++*(int *)l; return TRUE; }
static DWORD CALLBACK watch(void *arg)
{
    int oldh = 0, oldw = -1, i;
    while (!stop) { int hi = 0, n = 0; for (i = 0; i < 5; i++) if (GetMenuState(menu, i, MF_BYPOSITION) & MF_HILITE) hi = hi * 10 + i + 1; EnumThreadWindows(GetWindowThreadProcessId(owner, NULL), count, (LPARAM)&n);
        if (hi != oldh) { if (hi) say("high%d", hi - 1); else say("high-none", 0); } if (n != oldw) say("win%d", n); oldh = hi; oldw = n; Sleep(5); }
    return 0;
}
static void go(int step)
{
    RECT r; HMENU m = menu; int i = step;
    if (step >= KEY) { keybd_event(step - KEY, 0, 0, 0); keybd_event(step - KEY, 0, KEYEVENTF_KEYUP, 0); return; }
    if (step >= CLICK) { mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0); Sleep(30); mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0); return; }
    if (step == AWAY) SetCursorPos(900, 600);
    else { if (step >= 300) { GetMenuItemRect(owner, bar, step - 300, &r); } else { if (step >= 100) { m = sub[step / 100 == 2 ? 2 : 1]; i = step % 100; } GetMenuItemRect(NULL, m, i, &r); } SetCursorPos((r.left + r.right) / 2, (r.top + r.bottom) / 2); }
    mouse_event(MOUSEEVENTF_MOVE, 1, 0, 0, 0);
}
static DWORD CALLBACK mover(void *arg)
{
    const int *p; Sleep(300); for (p = path; *p != 9999; p += 2) { EnterCriticalSection(&cs); t0 = GetTickCount(); printf("\n   -> %d", p[0]); LeaveCriticalSection(&cs); go(p[0]); Sleep(p[1]); }
    PostMessageA(owner, WM_APP, 0, 0); return 0;
}
static HMENU build(void)
{
    HMENU m = CreatePopupMenu(); int i, k; char s[40];
    for (i = 0; i < 5; i++) { sprintf(s, "entry number %d", i); sub[i] = NULL; if (i == 0 || i == 3) { AppendMenuA(m, MF_STRING, 10 + i, s); continue; } sub[i] = CreatePopupMenu(); for (k = 0; k < 6; k++) { sprintf(s, "submenu %d, entry %d", i, k); AppendMenuA(sub[i], MF_STRING, i * 100 + k, s); } sprintf(s, "entry number %d", i); AppendMenuA(m, MF_POPUP, (UINT_PTR)sub[i], s); }
    return m;
}
static void run(const char *name, const int *p, BOOL b)
{
    MSG msg; HANDLE t, w; menu = build(); path = p; stop = 0; use_bar = b; SetCursorPos(900, 600); t0 = GetTickCount(); printf("\n%s:", name);
    if (b) { bar = CreateMenu(); AppendMenuA(bar, MF_POPUP, (UINT_PTR)menu, "first"); sub[0] = CreatePopupMenu(); AppendMenuA(sub[0], MF_STRING, 1, "x"); AppendMenuA(bar, MF_POPUP, (UINT_PTR)sub[0], "second"); SetMenu(owner, bar); }
    t = CreateThread(NULL, 0, mover, NULL, 0, NULL); w = CreateThread(NULL, 0, watch, NULL, 0, NULL);
    if (b) SendMessageA(owner, WM_SYSCOMMAND, SC_KEYMENU, 'f'); else { DWORD ret = TrackPopupMenu(menu, TPM_RETURNCMD, 300, 200, 0, owner, NULL); say("returned%d", ret); }
    WaitForSingleObject(t, 9000); stop = 1; WaitForSingleObject(w, 1000); while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&msg); if (b) { SetMenu(owner, NULL); DestroyMenu(bar); bar = 0; } else DestroyMenu(menu);
}
int main(void)
{
    static const int a[] = {1, 900, 2, 60, 3, 60, 103, 900, 9999}, b[] = {1, 900, 2, 1100, 9999}, c[] = {1, 900, 3, 1100, 9999}, d[] = {1, 900, 0, 200, 1, 900, 9999}, e[] = {1, 900, 2, 250, 3, 250, 4, 1000, 9999}, f[] = {1, 900, AWAY, 1100, 9999},
        g[] = {1, 900, 103, 500, 2, 1000, 9999}, h[] = {1, 900, 2, 60, CLICK, 700, 9999}, i[] = {1, 60, CLICK, 700, CLICK, 700, 9999}, j[] = {1, 60, KEY + VK_RIGHT, 900, 9999}, k[] = {1, 900, 2, 60, KEY + VK_DOWN, 1000, 9999}, l[] = {1, 100, 2, 100, 3, 700, 9999}, m[] = {1, 100, AWAY, 900, 9999}, n[] = {1, 900, 2, 1100, 201, 400, CLICK, 300, 9999}, o[] = {1, 900, 301, 700, 9999};
    DWORD ms = 0; WNDCLASSA wc = {0}; InitializeCriticalSection(&cs); setvbuf(stdout, NULL, _IONBF, 0); SystemParametersInfoA(SPI_GETMENUSHOWDELAY, 0, &ms, 0); printf("menu show delay %lu ms\n", ms);
    wc.lpfnWndProc = proc; wc.lpszClassName = "menudiag"; RegisterClassA(&wc); owner = CreateWindowA("menudiag", "menudiag", WS_OVERLAPPEDWINDOW, 100, 100, 500, 300, 0, 0, 0, 0); ShowWindow(owner, SW_SHOW); SetForegroundWindow(owner);
    run("a diagonal into the submenu", a, 0); run("b from 1 to 2, rest", b, 0); run("c from 1 to 3, rest", c, 0); run("d from 1 to 0 and back", d, 0); run("e from 1 over 2 and 3 to 4", e, 0); run("f from 1 out of the menu", f, 0); run("g from submenu 1 to 2", g, 0); run("h click on 2 at once", h, 0); run("i click on 1 at once, click again", i, 0); run("j Right at once", j, 0); run("k Down while waiting", k, 0); run("l over 1 and 2 to 3", l, 0); run("m over 1 out of the menu", m, 0); run("n choose from submenu 2", n, 0); run("o menu bar, submenu open, to the second menu", o, 1);
    printf("\n"); return 0;
}
