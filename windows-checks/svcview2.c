/* svcview2: some more details: how does the windowless rich edit service (CreateTextServices) use the properties of its host:
 * character format, paragraph format, view inset, accelerator, back style, maximum length, selection bar?
 * Everything is drawn into a picture in memory; prints where text and colours are. No visible window, changes nothing.
 * Build: x86_64-w64-mingw32-gcc -O2 -Wall -o svcview2.exe svcview2.c -lole32 -loleaut32 -luser32 -lgdi32 */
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
static COLORREF window_color = RGB(255,255,255);
static int color_asked[64];
static COLORREF WINAPI h_color(Obj *o, int i) { (void)o; if (i >= 0 && i < 64) color_asked[i]++; return i == COLOR_WINDOW ? window_color : i == COLOR_WINDOWTEXT ? RGB(0,0,128) :
                                                                 i == COLOR_GRAYTEXT ? RGB(128,128,0) : GetSysColor(i); }
static HRESULT WINAPI h_back(Obj *o, int *s) { (void)o; *s = back; note(back ? "GetBack=opaque" : "GetBack=transparent"); return S_OK; }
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
    cf.dwEffects = CFE_AUTOCOLOR; cf.yHeight = 200; cf.bCharSet = DEFAULT_CHARSET; lstrcpyW(cf.szFaceName, L"MS Sans Serif");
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

static void picture(Obj *s, const char *name, int w, int hgt)
{
    BITMAPINFO bi = { { sizeof(bi.bmiHeader), W, -H, 1, 32, BI_RGB, 0, 0, 0, 0, 0 } }; DWORD *bits, cols[10]; int n = 0, i, x, y;
    HDC dc = CreateCompatibleDC(NULL); HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0), old = SelectObject(dc, bmp);
    HBRUSH green = CreateSolidBrush(RGB(0,255,0)); RECT all = { 0, 0, W, H };
    memset(color_asked, 0, sizeof(color_asked)); log_[0] = 0; FillRect(dc, &all, green);
    ((HRESULT (WINAPI *)(Obj *, DWORD, LONG, void *, void *, HDC, HDC, const RECT *, const RECT *, RECT *, void *, DWORD, LONG))s->vtbl[4])
         (s, DVASPECT_CONTENT, 0, NULL, NULL, dc, NULL, &client, NULL, NULL, NULL, 0, -1);
    GdiFlush(); printf("%s\n", name);
    for (y = 0; y < hgt; y++) { char line[W + 1]; for (x = 0; x < w; x++) { DWORD c = bits[y * W + x] & 0xffffff; for (i = 0; i < n && cols[i] != c; i++); if (i == n && n < 10) cols[n++] = c; line[x] = ".#o+x*%@&?"[i < 10 ? i : 9]; } line[w] = 0; printf("  %s\n", line); }
    printf("  colours:"); for (i = 0; i < n; i++) printf(" %c=%06lx", ".#o+x*%@&?"[i], cols[i]); printf("\n  system colours asked:"); for (i = 0; i < 64; i++) if (color_asked[i]) printf(" %d", i);
    printf("\n  calls:%s\n", log_); log_[0] = 0;
    SelectObject(dc, old); DeleteObject(bmp); DeleteObject(green); DeleteDC(dc);
}

int main(void)
{
    HMODULE mod = LoadLibraryA("riched20.dll"); Obj *s; LONG v[2] = { 0, 0 };
    create = (void *)GetProcAddress(mod, "CreateTextServices"); iid = (const IID *)GetProcAddress(mod, "IID_ITextServices");
    OleInitialize(NULL); win = CreateWindowA("static", "", WS_POPUP, 0, 0, W, H, NULL, NULL, NULL, NULL);
    printf("3D shadow %06lx, 3D highlight %06lx, 3D face %06lx, grey text %06lx (BGR)\n", GetSysColor(COLOR_3DSHADOW), GetSysColor(COLOR_3DHILIGHT), GetSysColor(COLOR_3DFACE), GetSysColor(COLOR_GRAYTEXT));

    printf("\n== when is the back style read\n"); defaults(); s = make(); printf("creation:%s\n", log_); log_[0] = 0; back = 0; text_(s, L"Hi"); show(s, "made transparent before the first drawing");
    back = 1; show(s, "made opaque after it, not told"); drop(s);
    defaults(); back = 0; s = make(); printf("creation:%s\n", log_); log_[0] = 0; back = 1; text_(s, L"Hi"); show(s, "made opaque before the first drawing"); drop(s);
    defaults(); s = make(); back = 0; change(s, BIT_CHARFMT, BIT_CHARFMT); show(s, "transparent, told about the characters"); drop(s);
    defaults(); s = make(); back = 0; ((HRESULT (WINAPI *)(Obj *, const RECT *))s->vtbl[9])(s, &client); printf("activated:%s\n", log_); log_[0] = 0; show(s, "transparent before the activation"); drop(s);

    printf("\n== pictures\n"); defaults(); s = make(); text_(s, L"Hi"); picture(s, "normal", 24, 18); drop(s);
    defaults(); cf.dwEffects |= CFE_DISABLED; s = make(); text_(s, L"Hi"); picture(s, "disabled, white", 24, 18); drop(s);
    window_color = RGB(200,200,200); s = make(); text_(s, L"Hi"); picture(s, "disabled, light grey", 24, 18); drop(s);
    back = 0; s = make(); text_(s, L"Hi"); picture(s, "disabled, transparent", 24, 18); drop(s);
    cf.dwEffects = CFE_DISABLED; cf.crTextColor = RGB(255,0,0); s = make(); text_(s, L"Hi"); picture(s, "disabled and red, transparent", 24, 18); drop(s);
    cf.dwEffects = CFE_DISABLED | CFE_AUTOCOLOR; accel = 1; props = BITS_SHOWACCEL; s = make(); text_(s, L"Hi"); picture(s, "disabled, accelerator, transparent", 24, 18); drop(s);
    cf.dwEffects = CFE_AUTOCOLOR; s = make(); text_(s, L"Hi"); picture(s, "accelerator, transparent", 24, 18); drop(s);
    cf.dwEffects = CFE_AUTOCOLOR | CFE_UNDERLINE; s = make(); text_(s, L"Hi"); picture(s, "accelerator, underlined, transparent", 24, 18); drop(s); window_color = RGB(255,255,255);

    printf("\n== text longer than its area, inset 300,0,600,0\n"); defaults(); inset.left = 300; inset.right = 600; SetRect(&client, 0, 0, 60, H); s = make(); text_(s, L"WWWWWWWWWWWWWWWWWWWW"); show(s, "left, opaque"); back = 0; change(s, BIT_BACK, 0); show(s, "left, transparent");
    ((HRESULT (WINAPI *)(Obj *, const RECT *))s->vtbl[9])(s, &client); send_(s, WM_SETFOCUS, 0, 0, NULL); send_(s, EM_SETSEL, 20, 20, NULL); send_(s, EM_SCROLLCARET, 0, 0, NULL); log_[0] = 0; send_(s, EM_POSFROMCHAR, (WPARAM)v, 20, NULL); show(s, "cursor at the end, transparent"); printf("position of the end %ld,%ld\n", v[0], v[1]);
    back = 1; change(s, BIT_BACK, BIT_BACK); show(s, "cursor at the end, opaque"); drop(s);
    defaults(); inset.top = 300; inset.bottom = 300; SetRect(&client, 0, 0, W, 30); s = make(); text_(s, L"Hello"); show(s, "area lower than the text, inset 0,300,0,300"); drop(s);
    return 0;
}
