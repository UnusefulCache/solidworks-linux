/* accel.exe: what does TranslateAccelerator do when its window is disabled? Needs no input, shows one small window for a second.
 * x86_64-w64-mingw32-gcc -O2 -o accel.exe accel.c -luser32 */
#include <stdio.h>
#include <string.h>
#include <windows.h>
static char out[300]; static void add(const char *f, int a, int b) { size_t n = strlen(out); snprintf(out + n, sizeof out - n, f, a, b); }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_COMMAND: add(" [command %d code %d]", LOWORD(w), HIWORD(w)); return 0;
    case WM_SYSCOMMAND: add(" [syscommand %#x]", (int)w, 0); return 0;
    case WM_INITMENU: add(" [initmenu]", 0, 0); return 0;
    case WM_INITMENUPOPUP: add(" [initmenupopup %d]", (int)l, 0); return 0;
    case WM_MENUSELECT: add(" [menuselect]", 0, 0); return 0;
    case WM_KEYDOWN: add(" [keydown %#x]", (int)w, 0); return 0;
    }
    return DefWindowProcA(h, m, w, l);
}
int main(void)
{
    static const char *what[] = {"command without a menu item", "menu item", "grayed menu item", "system command (Close)", "key without an accelerator"};
    static const char *mode[] = {"window enabled", "window disabled", "window disabled, key for another window", "window disabled, capture set", "child of a disabled window", "window hidden"};
    ACCEL a[] = {{FVIRTKEY, VK_DOWN, 100}, {FVIRTKEY, VK_F2, 101}, {FVIRTKEY, VK_F3, 102}, {FVIRTKEY, VK_F4, SC_CLOSE}}; UINT vk[] = {VK_DOWN, VK_F2, VK_F3, VK_F4, VK_F6};
    WNDCLASSA c = {0}; HACCEL acc = CreateAcceleratorTableA(a, 4); HMENU bar = CreateMenu(), pop = CreatePopupMenu(); int i, k; HWND h, other, child;
    setvbuf(stdout, NULL, _IONBF, 0); c.lpfnWndProc = proc; c.lpszClassName = "accel"; RegisterClassA(&c);
    AppendMenuA(pop, MF_STRING, 101, "item"); AppendMenuA(pop, MF_STRING | MF_GRAYED, 102, "grayed"); AppendMenuA(bar, MF_POPUP, (UINT_PTR)pop, "File");
    h = CreateWindowA("accel", "accel", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 300, 200, 300, 150, 0, bar, 0, 0); other = CreateWindowA("accel", "other", WS_POPUP, 0, 0, 10, 10, 0, 0, 0, 0);
    child = CreateWindowA("accel", "", WS_CHILD | WS_VISIBLE, 0, 0, 50, 50, h, 0, 0, 0);
    for (i = 0; i < 6; i++)
    {
        printf("== %s\n", mode[i]); EnableWindow(h, i == 0 || i == 5); if (i == 5) ShowWindow(h, SW_HIDE); if (i == 3) SetCapture(other); else ReleaseCapture();
        for (k = 0; k < 5; k++)
        {
            MSG m = {0}; int r; m.hwnd = i == 0 ? h : other; m.message = WM_KEYDOWN; m.wParam = vk[k]; m.lParam = 1 | MapVirtualKeyA(vk[k], 0) << 16; if (i == 1) m.hwnd = h;
            out[0] = 0; SetLastError(0xdead); r = TranslateAcceleratorA(i == 4 ? child : h, acc, &m); printf("  %-28s returned %d error %#x%s\n", what[k], r, (int)GetLastError(), out);
        }
    }
    return 0;
}
