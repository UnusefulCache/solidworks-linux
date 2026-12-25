/* svcview: how does the windowless rich edit service (CreateTextServices) use the properties of its host:
 * character format, paragraph format, view inset, accelerator, back style, maximum length, selection bar?
 * Everything is drawn into a picture in memory; prints where text and colours are. No visible window, changes nothing.
 * Build: x86_64-w64-mingw32-gcc -O2 -Wall -o svcview.exe svcview.c -lole32 -loleaut32 -luser32 -lgdi32 */
#define INITGUID
#include <windows.h>
#include <richedit.h>
#include <stdio.h>
#include <stdarg.h>

#define W 300
#define H 80
#define BITS_SHOWACCEL 0x8
#define BIT_SELBAR   0x200
#define BIT_INSET    0x2000
#define BIT_BACK     0x4000
#define BIT_MAXLEN   0x8000
#define BIT_CHARFMT  0x20000
#define BIT_PARAFMT  0x40000
#define BIT_CLIENT   0x100000

typedef struct { void **vtbl; } Obj;
static HWND win;
static DWORD props, maxlen = 0x7fffffff;
static CHARFORMAT2W cf;
static PARAFORMAT2 pf;
static RECT inset, client;
static LONG accel = -1, selbar;
static int back = 1;
static char log_[400];
static void note(const char *s) { if (strlen(log_) < 350) { strcat(log_, " "); strcat(log_, s); } }

static HRESULT WINAPI h_qi(Obj *o, REFIID iid, void **out) { *out = IsEqualGUID(iid, &IID_IUnknown) ? o : NULL; return *out ? S_OK : E_NOINTERFACE; }
static ULONG WINAPI h_ref(Obj *o) { (void)o; return 2; }
static HDC WINAPI h_GetDC(Obj *o) { (void)o; return GetDC(win); }
static INT WINAPI h_ReleaseDC(Obj *o, HDC dc) { (void)o; return ReleaseDC(win, dc); }
static BOOL WINAPI h_true(Obj *o) { (void)o; return TRUE; }
static void WINAPI h_void(Obj *o) { (void)o; }
static void WINAPI h_inval(Obj *o) { (void)o; note("Invalidate"); }
static void WINAPI h_view(Obj *o) { (void)o; note("ViewChange"); }
static HRESULT WINAPI h_ok(Obj *o) { (void)o; return S_OK; }
static HRESULT WINAPI h_zero(Obj *o, DWORD *d) { (void)o; *d = 0; return S_OK; }
static HRESULT WINAPI h_client(Obj *o, RECT *r) { (void)o; *r = client; return S_OK; }
static HRESULT WINAPI h_inset(Obj *o, RECT *r) { (void)o; *r = inset; note("GetInset"); return S_OK; }
static HRESULT WINAPI h_cf(Obj *o, const CHARFORMATW **p) { (void)o; *p = (CHARFORMATW *)&cf; note("GetCF"); return S_OK; }
static HRESULT WINAPI h_pf(Obj *o, const PARAFORMAT **p) { (void)o; *p = (PARAFORMAT *)&pf; note("GetPF"); return S_OK; }
static COLORREF WINAPI h_color(Obj *o, int i) { (void)o; return i == COLOR_WINDOW ? RGB(255,255,255) : i == COLOR_WINDOWTEXT ? RGB(0,0,128) :
                                                                 i == COLOR_GRAYTEXT ? RGB(128,128,0) : GetSysColor(i); }
static HRESULT WINAPI h_back(Obj *o, int *s) { (void)o; *s = back; return S_OK; }
static HRESULT WINAPI h_max(Obj *o, DWORD *d) { (void)o; *d = maxlen; note("GetMax"); return S_OK; }
static HRESULT WINAPI h_pass(Obj *o, WCHAR *c) { (void)o; *c = '*'; return S_FALSE; }
static HRESULT WINAPI h_accel(Obj *o, LONG *c) { (void)o; *c = accel; note("GetAccel"); return S_OK; }
static HRESULT WINAPI h_extent(Obj *o, SIZEL *s) { (void)o; s->cx = 7937; s->cy = 2117; return S_OK; }
static HRESULT WINAPI h_props(Obj *o, DWORD mask, DWORD *bits) { (void)o; *bits = props & mask; return S_OK; }
static HRESULT WINAPI h_notify(Obj *o, DWORD code, void *d) { char b[20]; (void)o; (void)d; sprintf(b, "n%lx", code); note(b); return S_OK; }
static HIMC WINAPI h_imm(Obj *o) { (void)o; return NULL; }
static HRESULT WINAPI h_selbar(Obj *o, LONG *w) { (void)o; *w = selbar; return S_OK; }
static void *host_vtbl[] = { h_qi, h_ref, h_ref, h_GetDC, h_ReleaseDC, h_true, h_true, h_true, h_true, h_inval, h_view, h_true, h_true, h_true,
    h_true, h_void, h_void, h_void, h_void, h_void, h_true, h_true, h_zero, h_ok, h_client, h_inset, h_cf, h_pf, h_color, h_back, h_max, h_zero, h_pass,
    h_accel, h_extent, h_ok, h_ok, h_props, h_notify, h_imm, h_void, h_selbar };
static Obj host = { host_vtbl };
static HRESULT (WINAPI *create)(IUnknown *, Obj *, IUnknown **);
static const IID *iid;

static HRESULT send_(Obj *s, UINT m, WPARAM w, LPARAM l, LRESULT *r) { LRESULT d; return ((HRESULT (WINAPI *)(Obj *, UINT, WPARAM, LPARAM, LRESULT *))s->vtbl[3])(s, m, w, l, r ? r : &d); }
static HRESULT change(Obj *s, DWORD mask, DWORD bits) { return ((HRESULT (WINAPI *)(Obj *, DWORD, DWORD))s->vtbl[19])(s, mask, bits); }
static void text_(Obj *s, const WCHAR *t) { ((HRESULT (WINAPI *)(Obj *, const WCHAR *))s->vtbl[14])(s, t); }

static void defaults(void)
{
    memset(&cf, 0, sizeof(cf)); cf.cbSize = sizeof(CHARFORMATW);
    cf.dwMask = CFM_FACE | CFM_SIZE | CFM_CHARSET | CFM_COLOR | CFM_BOLD | CFM_ITALIC | CFM_UNDERLINE | CFM_STRIKEOUT | CFM_DISABLED;
    cf.dwEffects = CFE_AUTOCOLOR; cf.yHeight = 200; cf.bCharSet = DEFAULT_CHARSET; lstrcpyW(cf.szFaceName, L"Arial");
    memset(&pf, 0, sizeof(pf)); pf.cbSize = sizeof(PARAFORMAT); pf.dwMask = PFM_ALIGNMENT; pf.wAlignment = PFA_LEFT;
    SetRect(&inset, 0, 0, 0, 0); SetRect(&client, 0, 0, W, H); accel = -1; selbar = 0; back = 1; maxlen = 0x7fffffff; props = 0;
}
static Obj *make(void)
{
    IUnknown *u = NULL; Obj *s = NULL;
    log_[0] = 0;
    if (create(NULL, &host, &u) || u->lpVtbl->QueryInterface(u, iid, (void **)&s)) { printf("create failed\n"); exit(1); }
    u->lpVtbl->Release(u);
    return s;
}
static void drop(Obj *s) { ((ULONG (WINAPI *)(Obj *))s->vtbl[2])(s); }

/* draw on green; print the box and colours of what is neither green nor white, and the box of what isn't green */
static void show(Obj *s, const char *fmt, ...)
{
    BITMAPINFO bi = { { sizeof(bi.bmiHeader), W, -H, 1, 32, BI_RGB, 0, 0, 0, 0, 0 } }; DWORD *bits, cols[8]; int cnt[8], n = 0, i, j, x, y;
    HDC dc = CreateCompatibleDC(NULL); HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0), old = SelectObject(dc, bmp);
    HBRUSH green = CreateSolidBrush(RGB(0,255,0)); RECT all = { 0, 0, W, H }, t = { W, H, 0, 0 }, b = { W, H, 0, 0 }; int pix = 0; HRESULT hr;
    HFONT f = CreateFontA(-13, 0, 0, 0, 400, 0, 0, 0, 0, 0, 0, NONANTIALIASED_QUALITY, 0, "Arial"), of = SelectObject(dc, f);
    va_list ap; char name[200], own[400];
    va_start(ap, fmt); vsprintf(name, fmt, ap); va_end(ap); strcpy(own, log_); log_[0] = 0;
    FillRect(dc, &all, green);
    hr = ((HRESULT (WINAPI *)(Obj *, DWORD, LONG, void *, void *, HDC, HDC, const RECT *, const RECT *, RECT *, void *, DWORD, LONG))s->vtbl[4])
         (s, DVASPECT_CONTENT, 0, NULL, NULL, dc, NULL, &client, NULL, NULL, NULL, 0, -1);
    GdiFlush();
    for (y = 0; y < H; y++) for (x = 0; x < W; x++)
    {
        DWORD c = bits[y * W + x] & 0xffffff;
        if (c == 0x00ff00) continue;
        if (x < b.left) b.left = x;
        if (x >= b.right) b.right = x + 1;
        if (y < b.top) b.top = y;
        if (y >= b.bottom) b.bottom = y + 1;
        if (c == 0xffffff) continue;
        if (x < t.left) t.left = x;
        if (x >= t.right) t.right = x + 1;
        if (y < t.top) t.top = y;
        if (y >= t.bottom) t.bottom = y + 1;
        pix++;
        for (i = 0; i < n && cols[i] != c; i++);
        if (i < n) cnt[i]++; else if (n < 8) { cols[n] = c; cnt[n++] = 1; }
    }
    printf("%-44s hr %lx text (%ld,%ld)-(%ld,%ld) %4d px, painted (%ld,%ld)-(%ld,%ld), colours", name, hr, t.left, t.top, t.right, t.bottom, pix, b.left, b.top, b.right, b.bottom);
    for (j = 0; j < 3; j++) { int m = -1; for (i = 0; i < n; i++) if (cnt[i] > 0 && (m < 0 || cnt[i] > cnt[m])) m = i; if (m >= 0) { printf(" %06lx*%d", cols[m], cnt[m]); cnt[m] = 0; } }
    printf("%s%s%s%s\n", own[0] ? "\n      before:" : "", own, log_[0] ? "\n      in draw:" : "", log_); log_[0] = 0;
    SelectObject(dc, of); DeleteObject(f); SelectObject(dc, old); DeleteObject(bmp); DeleteObject(green); DeleteDC(dc);
}
static void natural(Obj *s, const char *name, DWORD mode, LONG w, LONG h)
{
    HDC dc = CreateCompatibleDC(NULL); SIZEL ext = { 7937, 2117 }; LONG w0 = w, h0 = h; HRESULT hr;
    hr = ((HRESULT (WINAPI *)(Obj *, DWORD, HDC, HDC, void *, DWORD, const SIZEL *, LONG *, LONG *))s->vtbl[17])(s, DVASPECT_CONTENT, dc, NULL, NULL, mode, &ext, &w, &h);
    printf("%-44s hr %lx mode %ld, %ldx%ld -> %ldx%ld\n", name, hr, mode, w0, h0, w, h); DeleteDC(dc); log_[0] = 0;
}
static void format(Obj *s, const char *name, LONG from, LONG to)
{
    CHARFORMAT2W c; CHARRANGE cr = { from, to }; LRESULT r; c.cbSize = sizeof(c);
    send_(s, EM_EXSETSEL, 0, (LPARAM)&cr, &r); c.cbSize = sizeof(c); send_(s, EM_GETCHARFORMAT, SCF_SELECTION, (LPARAM)&c, &r);
    printf("%-44s %ld-%ld: bold %d italic %d auto %d height %ld colour %06lx\n", name, from, to, !!(c.dwEffects & CFE_BOLD), !!(c.dwEffects & CFE_ITALIC), !!(c.dwEffects & CFE_AUTOCOLOR), c.yHeight, c.crTextColor); log_[0] = 0;
}
static void type(Obj *s, const WCHAR *t) { for (; *t; t++) { send_(s, WM_CHAR, *t, 1, NULL); } }
static void content(Obj *s, const char *name)
{
    BSTR b = NULL; int i; LRESULT lim = 0; ((HRESULT (WINAPI *)(Obj *, BSTR *))s->vtbl[13])(s, &b); send_(s, EM_GETLIMITTEXT, 0, 0, &lim);
    printf("%-44s \"", name); for (i = 0; b && b[i]; i++) printf(b[i] < 32 ? "<%d>" : "%c", b[i]);
    printf("\" limit %ld%s\n", (long)lim, log_); log_[0] = 0;
}

int main(void)
{
    HMODULE mod = LoadLibraryA("riched20.dll"); char path[MAX_PATH]; Obj *s; int i, rich; LRESULT r; HDC dc;
    static const RECT ins[] = { {0,0,0,0}, {254,0,0,0}, {0,254,0,0}, {0,0,254,0}, {0,0,0,254}, {254,64,254,191}, {50,50,50,50}, {1000,500,2000,0} };
    static const WORD al[] = { PFA_LEFT, PFA_CENTER, PFA_RIGHT };

    create = (void *)GetProcAddress(mod, "CreateTextServices"); iid = (const IID *)GetProcAddress(mod, "IID_ITextServices");
    OleInitialize(NULL); win = CreateWindowA("static", "", WS_POPUP, 0, 0, W, H, NULL, NULL, NULL, NULL);
    dc = CreateCompatibleDC(NULL); GetModuleFileNameA(mod, path, sizeof(path)); printf("%s, %d dpi\n", path, GetDeviceCaps(dc, LOGPIXELSX)); DeleteDC(dc);

    for (rich = 0; rich < 2; rich++)
    {
        printf("\n== character format, %s\n", rich ? "rich text" : "plain text"); defaults(); props = rich;
        s = make(); printf("creation:%s\n", log_); log_[0] = 0; text_(s, L"Hello"); show(s, "base");
        if (rich) { CHARFORMAT2W c; CHARRANGE cr = { 0, 2 }; c.cbSize = sizeof(c); c.dwMask = CFM_ITALIC; c.dwEffects = CFE_ITALIC; send_(s, EM_EXSETSEL, 0, (LPARAM)&cr, &r); send_(s, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&c, &r); cr.cpMin = cr.cpMax = 5; send_(s, EM_EXSETSEL, 0, (LPARAM)&cr, &r); show(s, "first two letters italic"); }
        cf.dwEffects |= CFE_BOLD; show(s, "bold, not told"); change(s, BIT_CHARFMT, BIT_CHARFMT); show(s, "bold, told");
        format(s, "bold", 0, 2); format(s, "bold", 3, 5); send_(s, EM_SETSEL, 5, 5, NULL); log_[0] = 0;
        cf.yHeight = 400; change(s, BIT_CHARFMT, 0); show(s, "height 400, told with bit 0"); change(s, BIT_CHARFMT, BIT_CHARFMT); show(s, "height 400, told"); natural(s, "height 400", 1, W, H);
        cf.dwEffects &= ~CFE_AUTOCOLOR; cf.crTextColor = RGB(255,0,0); change(s, BIT_CHARFMT, BIT_CHARFMT); show(s, "red, told"); format(s, "red", 0, 2);
        cf.dwEffects = CFE_AUTOCOLOR; cf.yHeight = 200; change(s, BIT_CHARFMT, BIT_CHARFMT); show(s, "back to normal, told"); format(s, "normal", 0, 2); format(s, "normal", 3, 5); send_(s, EM_SETSEL, 5, 5, NULL); log_[0] = 0;
        cf.dwEffects = CFE_AUTOCOLOR | CFE_UNDERLINE; change(s, BIT_CHARFMT, BIT_CHARFMT); show(s, "underlined, told");
        cf.dwEffects = CFE_AUTOCOLOR | CFE_DISABLED; change(s, BIT_CHARFMT, BIT_CHARFMT); show(s, "disabled, told");
        cf.dwEffects = CFE_DISABLED; change(s, BIT_CHARFMT, BIT_CHARFMT); show(s, "disabled, red, told");
        cf.dwEffects = CFE_AUTOCOLOR; change(s, BIT_CHARFMT, BIT_CHARFMT); drop(s);
    }
    printf("\n== paragraph format\n");
    for (rich = 0; rich < 2; rich++)
    {
        defaults(); props = rich; s = make(); log_[0] = 0; text_(s, L"Hello"); pf.wAlignment = PFA_CENTER; show(s, "%s: centre, not told", rich ? "rich" : "plain"); change(s, BIT_PARAFMT, BIT_PARAFMT); show(s, "centre, told");
        pf.wAlignment = PFA_RIGHT; change(s, BIT_PARAFMT, BIT_PARAFMT); show(s, "right, told"); text_(s, L"New"); show(s, "right, new text"); drop(s);
    }
    printf("\n== view inset (1/100 mm)\n");
    for (i = 0; i < (int)(sizeof(ins)/sizeof(ins[0])); i++)
    {
        char n[80]; int a;
        for (a = 0; a < 3; a++)
        {
            defaults(); pf.wAlignment = al[a]; inset = ins[i]; s = make(); text_(s, L"Hello"); log_[0] = 0;
            sprintf(n, "inset %ld,%ld,%ld,%ld %s", inset.left, inset.top, inset.right, inset.bottom, a == 0 ? "left" : a == 1 ? "centre" : "right"); show(s, n);
            if (!a) natural(s, n, 1, W, H);
            drop(s);
        }
    }
    defaults(); s = make(); text_(s, L"Hello"); log_[0] = 0; inset.left = 1000; show(s, "inset 1000 not told"); change(s, BIT_INSET, BIT_INSET); show(s, "inset 1000 told");
    { POINTL p = { -99, -99 }; ((HRESULT (WINAPI *)(Obj *, const RECT *))s->vtbl[9])(s, &client); send_(s, EM_POSFROMCHAR, (WPARAM)&p, 1, NULL); printf("active: position of character 1: %ld,%ld\n", p.x, p.y);
      p.x = 60; p.y = 5; send_(s, EM_CHARFROMPOS, 0, (LPARAM)&p, &r); printf("character at 60,5: %ld\n", (long)r); send_(s, EM_GETRECT, 0, (LPARAM)&p, &r); } drop(s);
    defaults(); props = 0x402; SetRect(&client, 0, 0, 100, H); inset.left = inset.right = 500; s = make(); text_(s, L"aaaa bbbb cccc dddd eeee"); log_[0] = 0; show(s, "wrapped in 100 pixels, inset 500,0,500,0"); natural(s, "wrapped", 1, 100, H);
    inset.left = inset.right = 0; change(s, BIT_INSET, BIT_INSET); show(s, "wrapped in 100 pixels, no inset"); natural(s, "wrapped", 1, 100, H); drop(s);

    printf("\n== accelerator\n"); defaults(); accel = 1; s = make(); text_(s, L"Hello"); show(s, "position 1, bit not set"); drop(s);
    props = BITS_SHOWACCEL; s = make(); text_(s, L"Hello"); show(s, "position 1, bit set at creation"); accel = 0; show(s, "position 0, not told"); change(s, BITS_SHOWACCEL, BITS_SHOWACCEL); show(s, "position 0, told");
    text_(s, L"World"); show(s, "new text"); cf.dwEffects |= CFE_BOLD; change(s, BIT_CHARFMT, BIT_CHARFMT); show(s, "bold, told"); accel = -1; change(s, BITS_SHOWACCEL, 0); show(s, "bit cleared"); drop(s);
    defaults(); s = make(); text_(s, L"Hello"); accel = 0; change(s, BITS_SHOWACCEL, BITS_SHOWACCEL); show(s, "told after creation"); accel = 9; change(s, BITS_SHOWACCEL, BITS_SHOWACCEL); show(s, "position 9 (behind the text)"); drop(s);

    printf("\n== back style\n"); defaults(); inset.left = inset.top = 500; s = make(); text_(s, L"Hello"); show(s, "opaque, inset 500,500,0,0"); back = 0; show(s, "transparent, not told"); change(s, BIT_BACK, 0); show(s, "transparent, told"); drop(s);

    printf("\n== maximum length\n"); defaults(); maxlen = 4; s = make(); type(s, L"abcdef"); content(s, "4, typed abcdef"); text_(s, L"123456"); content(s, "4, text set to 123456"); send_(s, WM_SETTEXT, 0, (LPARAM)L"123456", NULL); content(s, "4, WM_SETTEXT 123456");
    text_(s, L""); maxlen = 5; type(s, L"abcdef"); content(s, "5 not told, typed abcdef"); text_(s, L""); change(s, BIT_MAXLEN, BIT_MAXLEN); type(s, L"abcdef"); content(s, "5 told, typed abcdef"); drop(s);
    defaults(); maxlen = 0; s = make(); type(s, L"abc"); content(s, "0, typed abc"); drop(s);

    printf("\n== selection bar (1/100 mm)\n"); for (i = 0; i < 4; i++) { static const LONG w[] = { 0, 212, 500, 1000 }; char n[40]; defaults(); selbar = w[i]; s = make(); text_(s, L"Hello"); log_[0] = 0; sprintf(n, "width %ld", w[i]); show(s, n); natural(s, n, 1, W, H); drop(s); }
    return 0;
}
