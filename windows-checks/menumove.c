/* menumove.exe: the pointer moves over a menu whose submenus take a while to open. Is the entry under the pointer selected in the end,
 * and when do submenus open and close? Moves the real pointer, needs about 15 seconds; please don't touch the mouse.
 * x86_64-w64-mingw32-gcc -O2 -o menumove.exe menumove.c -luser32 */
#include <stdio.h>
#include <windows.h>
static HWND owner; static HMENU menu, sub[4]; static DWORD t0; static int slow, last = -1; static const int *path; static int count, delay_ms; static volatile LONG done;
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    int i;
    if (m == WM_MENUSELECT && HIWORD(w) != 0xffff) { if ((HMENU)l == menu) last = HIWORD(w) & MF_POPUP ? LOWORD(w) : LOWORD(w) - 10; printf(" [%lu select %s%d]", GetTickCount() - t0, (HMENU)l == menu ? "" : "sub", (HMENU)l == menu ? last : LOWORD(w)); return 0; }
    if (m == WM_INITMENUPOPUP) for (i = 0; i < 4; i++) if ((HMENU)w == sub[i]) { printf(" [%lu open %d]", GetTickCount() - t0, i); Sleep(slow); return 0; }
    if (m == WM_UNINITMENUPOPUP) for (i = 0; i < 4; i++) if ((HMENU)w == sub[i]) { printf(" [%lu close %d]", GetTickCount() - t0, i); return 0; }
    if (m == WM_APP) { EndMenu(); return 0; }
    return DefWindowProcA(h, m, w, l);
}
static void to(int item) { RECT r; if (item >= 0) { GetMenuItemRect(NULL, menu, item, &r); SetCursorPos(r.left + 30, (r.top + r.bottom) / 2); mouse_event(MOUSEEVENTF_MOVE, 1, 0, 0, 0); } }
static DWORD CALLBACK mover(void *arg)
{
    int i; Sleep(400); for (i = 0; i < count; i++) { printf(" [%lu -> %d]", GetTickCount() - t0, path[i]); to(path[i]); Sleep(delay_ms); }
    Sleep(1200); PostMessageA(owner, WM_APP, 0, 0); return 0;
}
static void run(const char *name, const int *p, int n, int delay, int init)
{
    int i; MSG msg; HANDLE t; menu = CreatePopupMenu();
    for (i = 0; i < 4; i++) { char s[20]; sprintf(s, "entry number %d", i); sub[i] = NULL; if (i == 1 || i == 2) { sub[i] = CreatePopupMenu(); AppendMenuA(sub[i], MF_STRING, 100 + i, "a submenu entry"); AppendMenuA(menu, MF_POPUP, (UINT_PTR)sub[i], s); } else AppendMenuA(menu, MF_STRING, 10 + i, s); }
    path = p; count = n; delay_ms = delay; slow = init; last = -1; SetCursorPos(700, 500); t0 = GetTickCount(); printf("%s:", name);
    t = CreateThread(NULL, 0, mover, NULL, 0, NULL); TrackPopupMenu(menu, TPM_RETURNCMD, 300, 200, 0, owner, NULL); WaitForSingleObject(t, 5000);
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&msg);
    printf("\n   %s: pointer on %d, selected %d\n", last == p[n - 1] ? "ok" : "WRONG", p[n - 1], last); DestroyMenu(menu);
}
int main(void)
{
    static const int a[] = {0, 1, 3}, b[] = {0, 1, 2, 3}, c[] = {3, 2, 0}, d[] = {0, 1}; DWORD ms = 0; WNDCLASSA wc = {0};
    setvbuf(stdout, NULL, _IONBF, 0); SystemParametersInfoA(SPI_GETMENUSHOWDELAY, 0, &ms, 0); printf("menu show delay %lu ms\n", ms);
    wc.lpfnWndProc = proc; wc.lpszClassName = "menumove"; RegisterClassA(&wc); owner = CreateWindowA("menumove", "menumove", WS_POPUP, 0, 0, 10, 10, 0, 0, 0, 0); ShowWindow(owner, SW_SHOW); SetForegroundWindow(owner);
    run("fast, slow submenus", a, 3, 60, 250); run("fast, slow submenus, all entries", b, 4, 60, 250); run("fast upwards", c, 3, 60, 250); run("fast, quick submenus", b, 4, 60, 0); run("slowly", b, 4, 700, 0); run("stop on 1", d, 2, 60, 250);
    return 0;
}
