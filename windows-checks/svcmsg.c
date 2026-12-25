/* svcmsg: what does the windowless rich edit service (CreateTextServices) answer to window messages, and what does it
 * tell its host then? Creates no visible window, changes nothing.
 * Build: x86_64-w64-mingw32-gcc -O2 -Wall -o svcmsg.exe svcmsg.c -lole32 -loleaut32 -luuid -luser32 -lgdi32 */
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
static char notes[2048];
#define NOTE(s) strcat(notes, " " s)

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

static void WINAPI l_inval(Obj *o, const RECT *r, BOOL m) { (void)o; sprintf(notes + strlen(notes), " Invalidate(%s,%d)", r ? "rect" : "all", m); }
static void WINAPI l_view(Obj *o, BOOL u) { (void)o; sprintf(notes + strlen(notes), " ViewChange(%d)", u); }
static BOOL WINAPI l_create(Obj *o, HBITMAP b, INT x, INT y) { (void)o; (void)b; (void)x; (void)y; NOTE("CreateCaret"); return TRUE; }
static BOOL WINAPI l_show(Obj *o, BOOL s) { (void)o; sprintf(notes + strlen(notes), " ShowCaret(%d)", s); return TRUE; }
static BOOL WINAPI l_pos(Obj *o, INT x, INT y) { (void)o; (void)x; (void)y; NOTE("SetCaretPos"); return TRUE; }
static BOOL WINAPI l_timer(Obj *o, UINT i, UINT t) { (void)o; (void)i; (void)t; NOTE("SetTimer"); return TRUE; }
static void WINAPI l_kill(Obj *o, UINT i) { (void)o; (void)i; NOTE("KillTimer"); }
static void WINAPI l_capture(Obj *o, BOOL c) { (void)o; sprintf(notes + strlen(notes), " SetCapture(%d)", c); }
static void WINAPI l_focus(Obj *o) { (void)o; NOTE("SetFocus"); }
static void WINAPI l_cursor(Obj *o, HCURSOR c, BOOL t) { (void)o; (void)c; (void)t; NOTE("SetCursor"); }
static HRESULT WINAPI l_cf(Obj *o, const CHARFORMATW **p) { NOTE("GetCF"); return h_cf(o, p); }
static HRESULT WINAPI l_pf(Obj *o, const PARAFORMAT **p) { NOTE("GetPF"); return h_pf(o, p); }

static void *host_vtbl[] = { qi, ref, ref, h_GetDC, h_ReleaseDC, h_true /*ShowScrollBar*/, h_true /*EnableScrollBar*/, h_true /*SetScrollRange*/,
    h_true /*SetScrollPos*/, l_inval, l_view, l_create, l_show, l_pos,
    l_timer, l_kill, h_void /*ScrollWindowEx*/, l_capture, l_focus, l_cursor,
    h_pt, h_pt, h_Activate, h_ok /*Deactivate*/, h_ClientRect, h_Inset, l_cf, l_pf, h_color, h_back, h_maxlen, h_dw0 /*ScrollBars*/, h_pass,
    h_accel, h_extent, h_ok, h_ok, h_props, h_notify, h_imm, h_void, h_dw0 /*SelectionBarWidth*/ };
static Obj host = { host_vtbl };

typedef HRESULT (WINAPI *send_t)(Obj *, UINT, WPARAM, LPARAM, LRESULT *);
typedef HRESULT (WINAPI *rect_t)(Obj *, const RECT *);
typedef HRESULT (WINAPI *gettext_t)(Obj *, BSTR *);
typedef HRESULT (WINAPI *settext_t)(Obj *, const WCHAR *);
typedef HRESULT (WINAPI *plain_t)(Obj *);
#define SEND(o,m,w,l,r) ((send_t)(o)->vtbl[3])(o, m, w, l, r)

#define M(m) { #m, m, 0, 0 }
int main(void)
{
    static const struct { const char *name; UINT msg; WPARAM w; LPARAM l; } msgs[] = {
        M(WM_SYSCOLORCHANGE), M(WM_SETTINGCHANGE), M(WM_FONTCHANGE), M(WM_DISPLAYCHANGE), { "WM_THEMECHANGED", 0x31a, 0, 0 }, M(WM_ENABLE),
        { "WM_SIZE", WM_SIZE, 0, MAKELPARAM(300, 100) }, M(WM_MOVE), M(WM_SHOWWINDOW), M(WM_ERASEBKGND), M(WM_NCPAINT), M(WM_CANCELMODE),
        M(WM_CAPTURECHANGED), M(WM_SETFOCUS), M(WM_KILLFOCUS), M(WM_GETDLGCODE), M(WM_MOUSEACTIVATE), M(WM_TIMER), M(WM_INPUTLANGCHANGE),
        { "WM_MOUSEMOVE", WM_MOUSEMOVE, 0, MAKELPARAM(5, 5) }, { "WM_LBUTTONDOWN", WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(5, 5) },
        { "WM_LBUTTONUP", WM_LBUTTONUP, 0, MAKELPARAM(5, 5) }, { "WM_LBUTTONDBLCLK", WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(5, 5) },
        { "WM_RBUTTONDOWN", WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(5, 5) }, { "WM_RBUTTONUP", WM_RBUTTONUP, 0, MAKELPARAM(5, 5) },
        { "WM_MBUTTONDOWN", WM_MBUTTONDOWN, MK_MBUTTON, MAKELPARAM(5, 5) }, { "WM_MOUSEWHEEL", WM_MOUSEWHEEL, MAKEWPARAM(0, 120), 0 }, M(WM_MOUSELEAVE),
        M(WM_CONTEXTMENU), { "WM_SYSKEYDOWN F10", WM_SYSKEYDOWN, VK_F10, 1 }, { "WM_SYSKEYDOWN Alt+A", WM_SYSKEYDOWN, 'A', 0x20000001 },
        { "WM_SYSKEYDOWN Alt+Back", WM_SYSKEYDOWN, VK_BACK, 0x20000001 }, { "WM_SYSCHAR", WM_SYSCHAR, 'a', 0x20000001 }, M(WM_SYSKEYUP),
        { "WM_KEYUP", WM_KEYUP, 'A', 0xc0000001 }, { "WM_CHAR a", WM_CHAR, 'a', 1 }, { "WM_CHAR Ctrl+A", WM_CHAR, 1, 1 }, { "WM_DEADCHAR", WM_DEADCHAR, '^', 1 },
        M(WM_IME_NOTIFY), M(WM_IME_STARTCOMPOSITION), M(WM_IME_ENDCOMPOSITION), M(WM_GETTEXTLENGTH), M(WM_GETFONT), M(WM_SETREDRAW),
        { "WM_SETREDRAW 1", WM_SETREDRAW, 1, 0 }, M(WM_CUT), M(WM_CLEAR), M(WM_UNDO), M(WM_HSCROLL), M(WM_VSCROLL), M(WM_NCHITTEST), M(WM_QUERYDRAGICON),
        M(WM_DROPFILES), M(WM_RENDERALLFORMATS), M(WM_DESTROYCLIPBOARD), M(WM_NOTIFYFORMAT), M(WM_STYLECHANGED), M(WM_WINDOWPOSCHANGED), M(WM_NULL), M(WM_USER),
        { "WM_USER + 50", WM_USER + 50, 0, 0 }, { "0xc123", 0xc123, 0, 0 } };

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


    for (s = 0; s < 2; s++)
    {
        printf("\n== %s\n", s ? "with the focus, text abc, cursor at the end" : "not activated, text abc");
        for (k = 0; k < sizeof(msgs)/sizeof(msgs[0]); k++)
        {
            IUnknown *unk = NULL; Obj *srv = NULL; RECT rc = { 0, 0, 300, 100 }; HRESULT hr; LRESULT r = 0;
            props = TXTBIT_MULTILINE; notes[0] = 0;
            hr = create(NULL, &host, &unk);
            if (hr || !unk || (hr = IUnknown_QueryInterface(unk, iid, (void **)&srv))) { printf("create failed %lx\n", hr); return 1; }
            ((settext_t)srv->vtbl[14])(srv, L"abc");
            if (s) { ((rect_t)srv->vtbl[9])(srv, &rc); ((plain_t)srv->vtbl[11])(srv); SEND(srv, WM_SETFOCUS, 0, 0, &r); SEND(srv, EM_SETSEL, 3, 3, &r); }
            notes[0] = 0; r = 0x7777;
            hr = SEND(srv, msgs[k].msg, msgs[k].w, msgs[k].l, &r);
            printf("  %-24s %08lx %-6lx%s\n", msgs[k].name, hr, (long)r, notes);
            IUnknown_Release(unk);
        }
    }
    return 0;
}
