/* menuwnd.exe: which window gets the keys while a menu is open? No input needed; shows small menus for about 15 seconds.
 * T = window of the menu, S = window of the submenu, O = owner, E = edit control in the owner
 * D = WM_KEYDOWN, C = WM_CHAR, U = WM_KEYUP (d, c, u: WM_SYS...), number = key, * = sent with SendMessage, otherwise dispatched
 * x86_64-w64-mingw32-gcc -O2 -o menuwnd.exe menuwnd.c -luser32 */
#include <stdio.h>
#include <string.h>
#include <windows.h>
static HWND owner, edit, wnd[2]; static HMENU menu, sub, bar; static WNDPROC old, oldedit; static HHOOK hook;
static char out[900]; static int step, target, swallow, opensub, ctrl, viasend; static UINT vk; static HWND sentto; static UINT sentmsg;
static void add(const char *f, int a, int b) { size_t n = strlen(out); snprintf(out + n, sizeof out - n, f, a, b); }
static void key(HWND h, UINT m, WPARAM w)
{
    static const char n[] = "DUC?dsc?"; BOOL sent = sentto == h && sentmsg == m; char c = m >= WM_KEYFIRST && m < WM_KEYFIRST + 8 ? n[m - WM_KEYFIRST] : '?';
    sentto = 0; add(" ", 0, 0); add("%c", h == owner ? 'O' : h == edit ? 'E' : h == wnd[1] ? 'S' : 'T', 0); add("%c", c, 0); add("%02x", (int)w, 0); if (sent) add("*", 0, 0);
}
static LRESULT CALLBACK callwnd(int code, WPARAM w, LPARAM l)
{
    CWPSTRUCT *c = (CWPSTRUCT *)l; if (code == HC_ACTION && c->message >= WM_KEYFIRST && c->message <= WM_KEYLAST) { sentto = c->hwnd; sentmsg = c->message; }
    return CallNextHookEx(hook, code, w, l);
}
static LRESULT CALLBACK menuproc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m >= WM_KEYFIRST && m <= WM_KEYLAST) { key(h, m, w); if (swallow == 1 || (swallow == 2 && m == WM_CHAR)) return 0; }
    return CallWindowProcA(old, h, m, w, l);
}
static LRESULT CALLBACK editproc(HWND h, UINT m, WPARAM w, LPARAM l) { if (m >= WM_KEYFIRST && m <= WM_KEYLAST) key(h, m, w); return CallWindowProcA(oldedit, h, m, w, l); }
static BOOL CALLBACK attach(HWND h, LPARAM l)
{
    char c[20]; GetClassNameA(h, c, 20); if (strcmp(c, "#32768") || h == wnd[0] || h == wnd[1]) return TRUE;
    if (!wnd[0]) wnd[0] = h; else wnd[1] = h; old = (WNDPROC)SetWindowLongPtrA(h, GWLP_WNDPROC, (LONG_PTR)menuproc); return TRUE;
}
static void press(UINT k)
{
    HWND t = target == 0 ? owner : target == 1 ? edit : wnd[0]; UINT sc = MapVirtualKeyA(k, 0) << 16; BYTE st[256];
    if (viasend) { SendMessageA(t, WM_KEYDOWN, k, 1 | sc); return; }
    if (ctrl) { GetKeyboardState(st); st[VK_CONTROL] = st[VK_LCONTROL] = 0x80; SetKeyboardState(st); }
    PostMessageA(t, WM_KEYDOWN, k, 1 | sc); PostMessageA(t, WM_KEYUP, k, 0xc0000001 | sc);
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m >= WM_KEYFIRST && m <= WM_KEYLAST) key(h, m, w);
    switch (m)
    {
    case WM_TIMER:
        if (step == 0 && opensub) { target = 0; press(VK_DOWN); press(VK_RIGHT); }
        if (step == 1) EnumThreadWindows(GetCurrentThreadId(), attach, 0);
        if (step == 2) { int c = ctrl; out[0] = 0; sentto = 0; press(vk); ctrl = c; }
        if (step == 4) { BYTE st[256]; GetKeyboardState(st); st[VK_CONTROL] = st[VK_LCONTROL] = 0; SetKeyboardState(st); add(" | still open", 0, 0); EndMenu(); }
        step++; return 0;
    case WM_INITMENUPOPUP: EnumThreadWindows(GetCurrentThreadId(), attach, 0); return 0;
    case WM_MENUCHAR: add(" [menuchar %#x type %#x]", LOWORD(w), HIWORD(w)); return MAKELRESULT(0, MNC_IGNORE);
    case WM_MENUSELECT: if (HIWORD(w) != 0xffff) add(" [select %d %#x]", LOWORD(w), HIWORD(w)); return 0;
    case WM_NEXTMENU: add(" [nextmenu %#x]", (int)w, 0); break;
    case WM_COMMAND: if (!l) add(" [command %d]", LOWORD(w), 0); return 0;
    }
    return DefWindowProcA(h, m, w, l);
}
static const struct { const char *n; UINT v; int c; } keys[] = {{"a", 'A'}, {"z", 'Z'}, {"ctrl+a", 'A', 1}, {"space", VK_SPACE}, {"backspace", VK_BACK}, {"return", VK_RETURN}, {"escape", VK_ESCAPE}, {"left", VK_LEFT}, {"right", VK_RIGHT}, {"home", VK_HOME}, {"delete", VK_DELETE}, {"down", VK_DOWN}};
static void run(const char *title, int tgt, int sw, int os, int menubar, int vs, unsigned mask)
{
    unsigned i; int ret; MSG msg; printf("== %s\n", title);
    for (i = 0; i < sizeof keys / sizeof *keys; i++)
    {
        if (!(mask >> i & 1)) continue;
        menu = CreatePopupMenu(); sub = CreatePopupMenu(); AppendMenuA(sub, MF_STRING, 20, "su&b one"); AppendMenuA(sub, MF_STRING, 21, "sub two");
        if (os) AppendMenuA(menu, MF_POPUP, (UINT_PTR)sub, "more"); else AppendMenuA(menu, MF_STRING, 10, "one");
        AppendMenuA(menu, MF_STRING, 11, "two"); AppendMenuA(menu, MF_STRING, 12, "&z three");
        step = 0; out[0] = 0; wnd[0] = wnd[1] = 0; target = tgt; swallow = sw; opensub = os; vk = keys[i].v; ctrl = keys[i].c; viasend = vs; ret = -1;
        SetTimer(owner, 1, 30, NULL);
        if (menubar)
        {
            bar = CreateMenu(); AppendMenuA(bar, MF_POPUP, (UINT_PTR)menu, "&File"); AppendMenuA(bar, MF_STRING, 30, "&Go"); SetMenu(owner, bar); ShowWindow(owner, SW_SHOW); SetForegroundWindow(owner); SetActiveWindow(owner);
            SendMessageA(owner, WM_SYSCOMMAND, SC_KEYMENU, menubar == 1 ? 'f' : 0);
        }
        else ret = TrackPopupMenu(menu, TPM_RETURNCMD, 400, 300, 0, owner, NULL);
        KillTimer(owner, 1); add(" | end", 0, 0);
        { BYTE st[256]; GetKeyboardState(st); st[VK_CONTROL] = st[VK_LCONTROL] = 0; SetKeyboardState(st); }
        while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        printf("  %-10s returned %2d:%s\n", keys[i].n, ret, out); if (menubar) { SetMenu(owner, NULL); DestroyMenu(bar); } else { DestroyMenu(menu); } if (!os) DestroyMenu(sub);
    }
}
int main(void)
{
    WNDCLASSA c = {0}; setvbuf(stdout, NULL, _IONBF, 0); c.lpfnWndProc = proc; c.lpszClassName = "menuwnd"; c.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); RegisterClassA(&c);
    owner = CreateWindowA("menuwnd", "menuwnd", WS_OVERLAPPEDWINDOW, 300, 200, 400, 200, 0, 0, 0, 0); edit = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE, 10, 10, 100, 20, owner, 0, 0, 0);
    oldedit = (WNDPROC)SetWindowLongPtrA(edit, GWLP_WNDPROC, (LONG_PTR)editproc); hook = SetWindowsHookExA(WH_CALLWNDPROC, callwnd, NULL, GetCurrentThreadId());
    run("1. keys posted to the owner", 0, 0, 0, 0, 0, 0xfff);
    run("2. keys posted to an edit control in the owner", 1, 0, 0, 0, 0, 0x819);
    run("3. the menu window swallows all key messages", 0, 1, 0, 0, 0, 0xfff);
    run("4. the menu window swallows WM_CHAR only", 0, 2, 0, 0, 0, 0x01b);
    run("5. submenu open, first item selected", 0, 0, 1, 0, 0, 0xfff);
    run("6. submenu open, both windows swallow all key messages", 0, 1, 1, 0, 0, 0x8e1);
    run("7. menu of a menu bar open", 0, 0, 0, 1, 0, 0xfff);
    run("8. menu bar active, no menu open", 0, 0, 0, 2, 0, 0xfff);
    run("9. WM_KEYDOWN sent directly to the menu window with SendMessage", 2, 0, 0, 0, 1, 0x8f1);
    return 0;
}
