/* svckeys: which keys does the windowless rich edit service (CreateTextServices) handle, and what does it answer?
 * Prints a table for several property bits. Creates no visible window, changes nothing.
 * Build: x86_64-w64-mingw32-gcc -O2 -Wall -o svckeys.exe svckeys.c -lole32 -luser32 -lgdi32 */
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <richedit.h>
#include <stdio.h>

#define TXTBIT_RICHTEXT 0x1
#define TXTBIT_MULTILINE 0x2
#define TXTBIT_READONLY 0x4
#define TXTBIT_WORDWRAP 0x400

static HWND win;
static DWORD props;
static CHARFORMAT2W cf;
static PARAFORMAT2 pf;
static char notes[256];

typedef struct { void **vtbl; } Obj;
static HRESULT WINAPI qi(Obj *o, REFIID iid, void **out) { (void)iid; *out = o; return IsEqualGUID(iid, &IID_IUnknown) ? S_OK : (*out = NULL, E_NOINTERFACE); }
static ULONG WINAPI ref(Obj *o) { (void)o; return 2; }
static HDC WINAPI h_GetDC(Obj *o) { (void)o; return GetDC(win); }
static INT WINAPI h_ReleaseDC(Obj *o, HDC dc) { (void)o; return ReleaseDC(win, dc); }
static BOOL WINAPI h_true(Obj *o) { (void)o; return TRUE; }
static void WINAPI h_void(Obj *o) { (void)o; }
static BOOL WINAPI h_pt(Obj *o, POINT *pt) { (void)o; (void)pt; return TRUE; }
static HRESULT WINAPI h_ok(Obj *o) { (void)o; return S_OK; }
static HRESULT WINAPI h_Activate(Obj *o, LONG *old) { (void)o; *old = 0; return S_OK; }
static HRESULT WINAPI h_ClientRect(Obj *o, RECT *r) { (void)o; SetRect(r, 0, 0, 300, 100); return S_OK; }
static HRESULT WINAPI h_Inset(Obj *o, RECT *r) { (void)o; SetRect(r, 0, 0, 0, 0); return S_OK; }
static HRESULT WINAPI h_cf(Obj *o, const CHARFORMATW **p) { (void)o; *p = (CHARFORMATW *)&cf; return S_OK; }
static HRESULT WINAPI h_pf(Obj *o, const PARAFORMAT **p) { (void)o; *p = (PARAFORMAT *)&pf; return S_OK; }
static COLORREF WINAPI h_color(Obj *o, int i) { (void)o; return GetSysColor(i); }
static HRESULT WINAPI h_back(Obj *o, int *style) { (void)o; *style = 1; return S_OK; }
static HRESULT WINAPI h_maxlen(Obj *o, DWORD *len) { (void)o; *len = 0x7fffffff; return S_OK; }
static HRESULT WINAPI h_dw0(Obj *o, DWORD *d) { (void)o; *d = 0; return S_OK; }
static HRESULT WINAPI h_pass(Obj *o, WCHAR *c) { (void)o; *c = '*'; return S_FALSE; }
static HRESULT WINAPI h_accel(Obj *o, LONG *c) { (void)o; *c = -1; return S_OK; }
static HRESULT WINAPI h_extent(Obj *o, SIZEL *s) { (void)o; s->cx = 7937; s->cy = 2646; return S_OK; }
static HRESULT WINAPI h_props(Obj *o, DWORD mask, DWORD *bits) { (void)o; *bits = props & mask; return S_OK; }
static HRESULT WINAPI h_notify(Obj *o, DWORD code, void *data) { (void)o; (void)data; sprintf(notes + strlen(notes), " n%lx", code); return S_OK; }
static HIMC WINAPI h_imm(Obj *o) { (void)o; return NULL; }

static void *host_vtbl[] = { qi, ref, ref, h_GetDC, h_ReleaseDC, h_true /*ShowScrollBar*/, h_true /*EnableScrollBar*/, h_true /*SetScrollRange*/,
    h_true /*SetScrollPos*/, h_void /*InvalidateRect*/, h_void /*ViewChange*/, h_true /*CreateCaret*/, h_true /*ShowCaret*/, h_true /*SetCaretPos*/,
    h_true /*SetTimer*/, h_void /*KillTimer*/, h_void /*ScrollWindowEx*/, h_void /*SetCapture*/, h_void /*SetFocus*/, h_void /*SetCursor*/,
    h_pt, h_pt, h_Activate, h_ok /*Deactivate*/, h_ClientRect, h_Inset, h_cf, h_pf, h_color, h_back, h_maxlen, h_dw0 /*ScrollBars*/, h_pass,
    h_accel, h_extent, h_ok, h_ok, h_props, h_notify, h_imm, h_void, h_dw0 /*SelectionBarWidth*/ };
static Obj host = { host_vtbl };

typedef HRESULT (WINAPI *send_t)(Obj *, UINT, WPARAM, LPARAM, LRESULT *);
typedef HRESULT (WINAPI *rect_t)(Obj *, const RECT *);
typedef HRESULT (WINAPI *gettext_t)(Obj *, BSTR *);
typedef HRESULT (WINAPI *settext_t)(Obj *, const WCHAR *);
typedef HRESULT (WINAPI *plain_t)(Obj *);
#define SEND(o,m,w,l,r) ((send_t)(o)->vtbl[3])(o, m, w, l, r)

static void show(Obj *srv)
{
    BSTR text = NULL; CHARRANGE cr = {0}; LRESULT r; int i;
    ((gettext_t)srv->vtbl[13])(srv, &text);
    SEND(srv, EM_EXGETSEL, 0, (LPARAM)&cr, &r);
    printf("  \"");
    for (i = 0; text && text[i]; i++) if (text[i] < 32) printf("<%d>", text[i]); else printf("%c", (char)text[i]);
    printf("\" %ld-%ld%s\n", cr.cpMin, cr.cpMax, notes);
}

int main(void)
{
    static const struct { const char *name; DWORD bits; } sets[] = {
        { "single line, plain", 0 }, { "single line, rich", TXTBIT_RICHTEXT }, { "multi line, plain", TXTBIT_MULTILINE | TXTBIT_WORDWRAP },
        { "multi line, rich", TXTBIT_MULTILINE | TXTBIT_RICHTEXT | TXTBIT_WORDWRAP }, { "read only", TXTBIT_READONLY } };
    static const struct { const char *name; BYTE vk; WCHAR ch; BYTE mod; int start; } keys[] = {
        { "a", 'A', 'a', 0, 3 }, { "Tab", 9, 9, 0, 3 }, { "Shift+Tab", 9, 9, VK_SHIFT, 3 }, { "Ctrl+Tab", 9, 0, VK_CONTROL, 3 }, { "Enter", 13, 13, 0, 3 },
        { "Ctrl+Enter", 13, 10, VK_CONTROL, 3 }, { "Shift+Enter", 13, 13, VK_SHIFT, 3 },
        { "Escape", 27, 27, 0, 3 }, { "Left at start", VK_LEFT, 0, 0, 0 }, { "Left at end", VK_LEFT, 0, 0, 3 }, { "Right at start", VK_RIGHT, 0, 0, 0 },
        { "Right at end", VK_RIGHT, 0, 0, 3 }, { "Up", VK_UP, 0, 0, 3 }, { "Down", VK_DOWN, 0, 0, 0 }, { "Home at start", VK_HOME, 0, 0, 0 },
        { "End", VK_END, 0, 0, 0 }, { "PageUp", VK_PRIOR, 0, 0, 3 }, { "PageDown", VK_NEXT, 0, 0, 0 }, { "Backspace at start", 8, 8, 0, 0 }, { "Backspace", 8, 8, 0, 3 },
        { "Delete at end", VK_DELETE, 0, 0, 3 }, { "Delete", VK_DELETE, 0, 0, 0 }, { "Insert", VK_INSERT, 0, 0, 3 }, { "F5", VK_F5, 0, 0, 3 },
        { "Shift alone", VK_SHIFT, 0, 0, 3 }, { "Ctrl+A", 'A', 1, VK_CONTROL, 3 }, { "Ctrl+G", 'G', 7, VK_CONTROL, 3 }, { "Space", ' ', ' ', 0, 3 } };
    HMODULE mod = LoadLibraryA("riched20.dll");
    HRESULT (WINAPI *create)(IUnknown *, Obj *, IUnknown **) = (void *)GetProcAddress(mod, "CreateTextServices");
    const IID *iid = (const IID *)GetProcAddress(mod, "IID_ITextServices");
    char path[MAX_PATH]; unsigned s, k;

    OleInitialize(NULL);
    GetModuleFileNameA(mod, path, sizeof(path)); printf("%s\n", path);
    if (!create || !iid) { printf("no CreateTextServices\n"); return 1; }
    win = CreateWindowA("static", "", WS_POPUP, 0, 0, 300, 100, NULL, NULL, NULL, NULL);
    cf.cbSize = sizeof(cf); cf.dwMask = CFM_FACE | CFM_SIZE | CFM_CHARSET | CFM_COLOR | CFM_BOLD | CFM_ITALIC; cf.yHeight = 200;
    lstrcpyW(cf.szFaceName, L"Tahoma"); cf.dwEffects = CFE_AUTOCOLOR; cf.bCharSet = DEFAULT_CHARSET;
    pf.cbSize = sizeof(pf); pf.dwMask = PFM_ALL; pf.wAlignment = PFA_LEFT; pf.cTabCount = 1; pf.rgxTabs[0] = 720;

    {   /* activation and the other small functions */
        typedef HRESULT (WINAPI *ptr_t)(Obj *, void *);
        IUnknown *unk = NULL; Obj *srv = NULL; RECT rc = { 0, 0, 300, 100 }; LONG v; void *drop; LRESULT r;
        props = 0; notes[0] = 0;
        if (create(NULL, &host, &unk) || IUnknown_QueryInterface(unk, iid, (void **)&srv)) { printf("create failed\n"); return 1; }
        printf("before activation: UIActivate %08lx, UIDeactivate %08lx, InPlaceDeactivate %08lx%s\n", ((plain_t)srv->vtbl[11])(srv),
               ((plain_t)srv->vtbl[12])(srv), ((plain_t)srv->vtbl[10])(srv), notes); notes[0] = 0;
        ((settext_t)srv->vtbl[14])(srv, L"abc"); notes[0] = 0;
        printf("InPlaceActivate %08lx, again %08lx%s\n", ((rect_t)srv->vtbl[9])(srv, &rc), ((rect_t)srv->vtbl[9])(srv, &rc), notes); notes[0] = 0;
        printf("UIActivate %08lx, again %08lx%s\n", ((plain_t)srv->vtbl[11])(srv), ((plain_t)srv->vtbl[11])(srv), notes); notes[0] = 0;
        SEND(srv, WM_SETFOCUS, 0, 0, &r); notes[0] = 0;
        v = 0x7777; printf("TxGetCurTargetX %08lx", ((ptr_t)srv->vtbl[15])(srv, &v)); printf(" value %ld\n", v);
        v = 0x7777; printf("TxGetBaseLinePos %08lx", ((ptr_t)srv->vtbl[16])(srv, &v)); printf(" value %ld\n", v);
        drop = (void *)0x7777; printf("TxGetDropTarget %08lx", ((ptr_t)srv->vtbl[18])(srv, &drop)); printf(" %s\n", drop == (void *)0x7777 ? "untouched" : drop ? "object" : "NULL");
        printf("UIDeactivate %08lx, again %08lx%s\n", ((plain_t)srv->vtbl[12])(srv), ((plain_t)srv->vtbl[12])(srv), notes); notes[0] = 0;
        printf("InPlaceDeactivate %08lx, again %08lx%s\n", ((plain_t)srv->vtbl[10])(srv), ((plain_t)srv->vtbl[10])(srv), notes);
    }

    for (s = 0; s < sizeof(sets)/sizeof(sets[0]); s++)
    {
        IUnknown *unk = NULL; Obj *srv = NULL; RECT rc = { 0, 0, 300, 100 }; HRESULT hr; LRESULT r;
        props = sets[s].bits; notes[0] = 0;
        hr = create(NULL, &host, &unk);
        if (hr || !unk || (hr = IUnknown_QueryInterface(unk, iid, (void **)&srv))) { printf("create failed %lx\n", hr); return 1; }
        ((rect_t)srv->vtbl[9])(srv, &rc);
        ((plain_t)srv->vtbl[11])(srv);
        SEND(srv, WM_SETFOCUS, 0, 0, &r);
        printf("\n== %s (props %lx)\n%-19s %-17s %-17s %s\n", sets[s].name, props, "key", "keydown hr/res", "char hr/res", "keyup hr   text, selection, notifications");
        for (k = 0; k < sizeof(keys)/sizeof(keys[0]); k++)
        {
            HRESULT h[3]; LRESULT rr[3] = { 0x77, 0x77, 0x77 }; BYTE state[256] = {0};
            UINT scan = MapVirtualKeyA(keys[k].vk, 0); LPARAM lp = 1 | (scan << 16);
            ((settext_t)srv->vtbl[14])(srv, L"abc");
            SEND(srv, EM_SETSEL, keys[k].start, keys[k].start, &r);
            if (keys[k].mod) { state[keys[k].mod] = 0x80; SetKeyboardState(state); SEND(srv, WM_KEYDOWN, keys[k].mod, 1, &r); }
            notes[0] = 0;
            h[0] = SEND(srv, WM_KEYDOWN, keys[k].vk, lp, &rr[0]);
            h[1] = 0x99; if (keys[k].ch) h[1] = SEND(srv, WM_CHAR, keys[k].ch, lp, &rr[1]);
            h[2] = SEND(srv, WM_KEYUP, keys[k].vk, lp | 0xc0000000, &rr[2]);
            if (keys[k].mod) { state[keys[k].mod] = 0; SetKeyboardState(state); SEND(srv, WM_KEYUP, keys[k].mod, 0xc0000001, &r); }
            printf("%-19s %08lx %-8lx ", keys[k].name, h[0], (long)rr[0]);
            if (keys[k].ch) printf("%08lx %-8lx ", h[1], (long)rr[1]); else printf("%-18s", "-");
            printf("%08lx ", h[2]);
            show(srv);
        }
        IUnknown_Release(unk);
    }
    return 0;
}
