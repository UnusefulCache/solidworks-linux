/* menudup2.exe: which item does a letter choose in an open menu? Second part: precedence, and menu bars.
 * Needs no input, shows small menus for about ten seconds. x86_64-w64-mingw32-gcc -O2 -o menudup2.exe menudup2.c -luser32
 * Items: "-" in front = grayed, ">" = has a submenu, "o" and a space = owner-drawn. Keys: _ = Down, ~ = Up, ! = Enter */
#include <stdio.h>
#include <string.h>
#include <windows.h>
static HWND owner; static char out[1200]; static const char *presses; static int step;
static void add(const char *f, int a, int b) { size_t n = strlen(out); snprintf(out + n, sizeof out - n, f, a, b); }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    MEASUREITEMSTRUCT *mi = (MEASUREITEMSTRUCT *)l;
    switch (m)
    {
    case WM_TIMER:
        if (!presses[step]) { add(" | still open", 0, 0); EndMenu(); return 0; }
        { char c = presses[step]; UINT k = c == '_' ? VK_DOWN : c == '~' ? VK_UP : c == '!' ? VK_RETURN : (UINT)c, sc = MapVirtualKeyA(k, 0) << 16; add(" %c:", c, 0); PostMessageA(owner, WM_KEYDOWN, k, 1 | sc); PostMessageA(owner, WM_KEYUP, k, 0xc0000001 | sc); }
        step++; return 0;
    case WM_MENUCHAR: add(" [menuchar %#x type %#x]", LOWORD(w), HIWORD(w)); return MAKELRESULT(0, MNC_IGNORE);
    case WM_MENUSELECT: if (HIWORD(w) != 0xffff) add(" [select %d %#x]", LOWORD(w), HIWORD(w)); return 0;
    case WM_COMMAND: add(" [command %d]", LOWORD(w), 0); return 0;
    case WM_MEASUREITEM: mi->itemWidth = 80; mi->itemHeight = 18; return TRUE;
    case WM_DRAWITEM: return TRUE;
    }
    return DefWindowProcA(h, m, w, l);
}
static HMENU build(BOOL bar, const char **items)
{
    HMENU menu = bar ? CreateMenu() : CreatePopupMenu(); int i;
    for (i = 0; items[i]; i++)
    {
        const char *t = items[i]; UINT f = MF_STRING; if (*t == '-') { f |= MF_GRAYED; t++; }
        if (*t == '>') { HMENU sub = CreatePopupMenu(); AppendMenuA(sub, MF_STRING, 50 + i, "sub"); AppendMenuA(menu, f | MF_POPUP, (UINT_PTR)sub, t + 1); }
        else if (*t == 'o' && t[1] == ' ') AppendMenuA(menu, f | MF_OWNERDRAW, 10 + i, t + 2); else AppendMenuA(menu, f, 10 + i, t);
    }
    return menu;
}
static void run(const char *keys, int bar, const char *i0, const char *i1, const char *i2, const char *i3)
{
    const char *items[5] = {i0, i1, i2, i3, 0}; int ret = -1; MSG msg; HMENU menu = build(bar != 0, items); char title[100];
    snprintf(title, sizeof title, "%s%s, %s, %s, %s; keys %s", bar == 1 ? "BAR (Alt+T) " : bar == 2 ? "BAR (F10) " : "", i0, i1, i2 ? i2 : "", i3 ? i3 : "", keys); step = 0; out[0] = 0; presses = keys;
    SetTimer(owner, 1, 60, NULL);
    if (bar) { SetMenu(owner, menu); ShowWindow(owner, SW_SHOW); SetForegroundWindow(owner); SetActiveWindow(owner); SendMessageA(owner, WM_SYSCOMMAND, SC_KEYMENU, bar == 1 ? 't' : 0); }
    else ret = TrackPopupMenu(menu, TPM_RETURNCMD, 500, 400, 0, owner, NULL);
    KillTimer(owner, 1); if (presses[step]) add(" | closed after key %d", step, 0);
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    printf("%-58s returned %2d:%s\n", title, ret, out); if (bar) SetMenu(owner, NULL); DestroyMenu(menu);
}
int main(void)
{
    WNDCLASSA c = {0}; setvbuf(stdout, NULL, _IONBF, 0); c.lpfnWndProc = proc; c.lpszClassName = "menudup2"; RegisterClassA(&c); owner = CreateWindowA("menudup2", "menudup2", WS_OVERLAPPEDWINDOW, 100, 100, 300, 150, 0, 0, 0, 0);
    run("T", 0, "a", "t one", "t two", 0); run("TTT", 0, "a", "t one", "t two", 0);
    run("T", 0, "a", "two", "&t one", 0); run("TT", 0, "a", "&t one", "two", "three");
    run("T", 0, "two", "-&t one", 0, 0); run("T", 0, "a", "-&t one", "b", 0); run("T", 0, "a", "-two", "b", 0); run("T", 0, "&x two", "b", 0, 0);
    run("TTT", 0, "&t one", "-&t two", "&t three", 0); run("T", 0, "-&t one", ">&t two", "a", 0); run("T", 0, "-&t one", "-&t two", "a", 0);
    run("T", 0, "&t one", "o &t two", "a", 0); run("T", 0, "o &t one", "two", "a", 0); run("_T", 0, "&t one", "&t two", 0, 0); run("_T", 0, "&t one", "a", "b", 0);
    run("T!", 0, "a", ">&t one", "&t two", 0); run("TT!", 0, "a", ">&t one", "&t two", 0); run("T", 0, "a && t", "b", 0, 0); run("T", 0, " two", "b", 0, 0);
    run("", 1, "&a", ">&t one", ">&t two", 0); run("T", 1, "&a", ">&t one", ">&t two", 0); run("!", 1, "&a", ">&t one", ">&t two", 0); run("", 1, "&a", ">&t one", "b", 0); run("", 1, "&a", ">two", "b", 0);
    run("T", 2, ">&a", ">&t one", ">&t two", 0); run("TT", 2, ">&a", ">&t one", ">&t two", 0); run("T", 2, ">&a", ">&t one", "b", 0); run("T", 2, ">&a", "&t one", "b", 0); run("T", 2, ">&a", "two", "b", 0);
    return 0;
}
