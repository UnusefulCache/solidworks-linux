/* menudup.exe: letter keys in an open menu when several items have the same letter, and the answers to WM_MENUCHAR.
 * Needs no input, shows small menus for a few seconds. x86_64-w64-mingw32-gcc -O2 -o menudup.exe menudup.c -luser32 */
#include <stdio.h>
#include <string.h>
#include <windows.h>
static HWND owner; static HMENU menu, sub; static char out[900]; static const char *presses; static int step; static LRESULT answer;
static void add(const char *f, int a, int b) { size_t n = strlen(out); snprintf(out + n, sizeof out - n, f, a, b); }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    MEASUREITEMSTRUCT *mi = (MEASUREITEMSTRUCT *)l;
    switch (m)
    {
    case WM_TIMER:
        if (!presses[step]) { add(" | still open", 0, 0); EndMenu(); return 0; }
        { UINT k = presses[step] == '_' ? VK_DOWN : presses[step], sc = MapVirtualKeyA(k, 0) << 16; add(presses[step] == '_' ? " Down:" : " %c:", presses[step], 0); PostMessageA(owner, WM_KEYDOWN, k, 1 | sc); PostMessageA(owner, WM_KEYUP, k, 0xc0000001 | sc); }
        step++; return 0;
    case WM_MENUCHAR: add(" [menuchar %#x type %#x]", LOWORD(w), HIWORD(w)); return answer;
    case WM_MENUSELECT: if (HIWORD(w) != 0xffff) add(" [select %d %#x]", LOWORD(w), HIWORD(w)); return 0;
    case WM_INITMENUPOPUP: if ((HMENU)w == sub) add(" [submenu]", 0, 0); return 0;
    case WM_MEASUREITEM: mi->itemWidth = 80; mi->itemHeight = 18; return TRUE;
    case WM_DRAWITEM: return TRUE;
    }
    return DefWindowProcA(h, m, w, l);
}
static void run(const char *title, const char *keys, int kind, LRESULT ans)
{
    int ret; MSG msg; menu = CreatePopupMenu(); sub = CreatePopupMenu(); AppendMenuA(sub, MF_STRING, 20, "sub");
    if (kind == 0) { AppendMenuA(menu, MF_STRING, 10, "&a"); AppendMenuA(menu, MF_STRING, 11, "&t one"); AppendMenuA(menu, MF_STRING, 12, "&t two"); AppendMenuA(menu, MF_STRING, 13, "&t three"); AppendMenuA(menu, MF_STRING, 14, "b"); }
    if (kind == 1) { AppendMenuA(menu, MF_STRING, 10, "&a"); AppendMenuA(menu, MF_POPUP, (UINT_PTR)sub, "&t one"); AppendMenuA(menu, MF_STRING, 12, "&t two"); }
    if (kind == 2) { AppendMenuA(menu, MF_STRING, 10, "&a"); AppendMenuA(menu, MF_STRING | MF_GRAYED, 11, "&t one"); AppendMenuA(menu, MF_STRING, 12, "&t two"); }
    if (kind == 3) { AppendMenuA(menu, MF_OWNERDRAW, 10, "&a"); AppendMenuA(menu, MF_OWNERDRAW, 11, "&t one"); AppendMenuA(menu, MF_OWNERDRAW, 12, "&t two"); }
    if (kind == 4) { AppendMenuA(menu, MF_STRING, 10, "a"); AppendMenuA(menu, MF_STRING, 11, "t one"); AppendMenuA(menu, MF_STRING | MF_GRAYED, 12, "t two"); }
    if (kind == 5) { AppendMenuA(menu, MF_STRING | MF_GRAYED, 11, "&t one"); AppendMenuA(menu, MF_STRING, 12, "two"); }
    step = 0; out[0] = 0; presses = keys; answer = ans; SetTimer(owner, 1, 60, NULL); ret = TrackPopupMenu(menu, TPM_RETURNCMD, 400, 300, 0, owner, NULL); KillTimer(owner, 1);
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    printf("%-52s returned %2d:%s\n", title, ret, out); DestroyMenu(menu); if (kind != 1) DestroyMenu(sub);
}
int main(void)
{
    WNDCLASSA c = {0}; setvbuf(stdout, NULL, _IONBF, 0); c.lpfnWndProc = proc; c.lpszClassName = "menudup"; RegisterClassA(&c); owner = CreateWindowA("menudup", "", WS_POPUP, 0, 0, 10, 10, 0, 0, 0, 0);
    run("three items with t, press t", "T", 0, 0); run("t four times", "TTTT", 0, 0); run("Down twice, t", "__T", 0, 0); run("t, then Enter", "T\r", 0, 0); run("a (only one item)", "A", 0, 0);
    run("first of two is a submenu, t", "T", 1, 0); run("the same, t twice", "TT", 1, 0); run("the same, t, Enter", "T\r", 1, 0);
    run("first of two is grayed, t", "T", 2, 0); run("the same, t twice", "TT", 2, 0); run("the only one is grayed, t", "T", 5, 0);
    run("owner-drawn items, t", "T", 3, 0);
    run("no letters, answer MNC_IGNORE", "T", 4, MAKELRESULT(1, MNC_IGNORE)); run("no letters, answer MNC_CLOSE", "T", 4, MAKELRESULT(1, MNC_CLOSE)); run("no letters, answer MNC_EXECUTE item 1", "T", 4, MAKELRESULT(1, MNC_EXECUTE));
    run("no letters, answer MNC_SELECT item 1", "T", 4, MAKELRESULT(1, MNC_SELECT)); run("no letters, answer MNC_SELECT item 2 (grayed)", "T", 4, MAKELRESULT(2, MNC_SELECT)); run("no letters, answer MNC_EXECUTE item 2 (grayed)", "T", 4, MAKELRESULT(2, MNC_EXECUTE));
    run("no letters, answer MNC_EXECUTE item 9 (none)", "T", 4, MAKELRESULT(9, MNC_EXECUTE));
    return 0;
}
