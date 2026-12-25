/* Test the windowless rich edit service that VBA forms use for their text boxes.
 *
 * 1. A form tells the service when its text box gets and loses the focus. If the service answers with an error,
 *    the form keeps the focus in the text box and Tab ends up in the text.
 * 2. A form draws into a picture whose origin is moved. Selected text has to be highlighted there as well.
 *
 * Creates no visible window. Exit code 0 when everything is as on Windows. */
#define INITGUID
#include <windows.h>
#include <richedit.h>
#include <stdio.h>

#define WIDTH  200
#define HEIGHT 40

typedef struct { void **vtbl; } object;

static HWND window;
static int failures;

static void check(BOOL ok, const char *what)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) failures++;
}

/* The host: everything a single line text box in Tahoma needs. */
static HRESULT WINAPI host_query(object *o, REFIID iid, void **out)
{
    *out = IsEqualGUID(iid, &IID_IUnknown) ? o : NULL;
    return *out ? S_OK : E_NOINTERFACE;
}
static ULONG WINAPI host_ref(object *o) { (void)o; return 2; }
static HDC WINAPI host_get_dc(object *o) { (void)o; return GetDC(window); }
static INT WINAPI host_release_dc(object *o, HDC dc) { (void)o; return ReleaseDC(window, dc); }
static BOOL WINAPI host_true(object *o) { (void)o; return TRUE; }
static void WINAPI host_nothing(object *o) { (void)o; }
static HRESULT WINAPI host_ok(object *o) { (void)o; return S_OK; }
static HRESULT WINAPI host_zero(object *o, DWORD *value) { (void)o; *value = 0; return S_OK; }
static HRESULT WINAPI host_client_rect(object *o, RECT *rect) { (void)o; SetRect(rect, 0, 0, WIDTH, HEIGHT); return S_OK; }
static HRESULT WINAPI host_inset(object *o, RECT *rect) { (void)o; SetRectEmpty(rect); return S_OK; }
static COLORREF WINAPI host_color(object *o, int index) { (void)o; return GetSysColor(index); }
static HRESULT WINAPI host_back_style(object *o, int *style) { (void)o; *style = 1; /* opaque */ return S_OK; }
static HRESULT WINAPI host_max_length(object *o, DWORD *length) { (void)o; *length = 0x7fffffff; return S_OK; }
static HRESULT WINAPI host_password(object *o, WCHAR *ch) { (void)o; *ch = '*'; return S_FALSE; }
static HRESULT WINAPI host_accelerator(object *o, LONG *pos) { (void)o; *pos = -1; return S_OK; }
static HRESULT WINAPI host_extent(object *o, SIZEL *size) { (void)o; size->cx = 5292; size->cy = 1058; return S_OK; }
static HRESULT WINAPI host_properties(object *o, DWORD mask, DWORD *bits) { (void)o; (void)mask; *bits = 0; return S_OK; }
static HRESULT WINAPI host_notify(object *o, DWORD code, void *data) { (void)o; (void)code; (void)data; return S_OK; }
static HIMC WINAPI host_imm(object *o) { (void)o; return NULL; }

static HRESULT WINAPI host_char_format(object *o, const CHARFORMATW **format)
{
    static CHARFORMAT2W cf;
    (void)o;
    cf.cbSize = sizeof(cf);
    cf.dwMask = CFM_FACE | CFM_SIZE | CFM_CHARSET | CFM_COLOR | CFM_BOLD | CFM_ITALIC;
    cf.dwEffects = CFE_AUTOCOLOR;
    cf.yHeight = 200;
    cf.bCharSet = DEFAULT_CHARSET;
    lstrcpyW(cf.szFaceName, L"Tahoma");
    *format = (const CHARFORMATW *)&cf;
    return S_OK;
}

static HRESULT WINAPI host_para_format(object *o, const PARAFORMAT **format)
{
    static PARAFORMAT2 pf;
    (void)o;
    pf.cbSize = sizeof(pf);
    pf.dwMask = PFM_ALL;
    pf.wAlignment = PFA_LEFT;
    pf.cTabCount = 1;
    pf.rgxTabs[0] = 720;
    *format = (const PARAFORMAT *)&pf;
    return S_OK;
}

static void *host_vtbl[] =
{
    host_query, host_ref, host_ref, host_get_dc, host_release_dc, host_true /* TxShowScrollBar */, host_true /* TxEnableScrollBar */,
    host_true /* TxSetScrollRange */, host_true /* TxSetScrollPos */, host_nothing /* TxInvalidateRect */, host_nothing /* TxViewChange */,
    host_true /* TxCreateCaret */, host_true /* TxShowCaret */, host_true /* TxSetCaretPos */, host_true /* TxSetTimer */,
    host_nothing /* TxKillTimer */, host_nothing /* TxScrollWindowEx */, host_nothing /* TxSetCapture */, host_nothing /* TxSetFocus */,
    host_nothing /* TxSetCursor */, host_true /* TxScreenToClient */, host_true /* TxClientToScreen */, host_zero /* TxActivate */,
    host_ok /* TxDeactivate */, host_client_rect, host_inset, host_char_format, host_para_format, host_color, host_back_style,
    host_max_length, host_zero /* TxGetScrollBars */, host_password, host_accelerator, host_extent, host_ok /* OnTxCharFormatChange */,
    host_ok /* OnTxParaFormatChange */, host_properties, host_notify, host_imm, host_nothing /* TxImmReleaseContext */,
    host_zero /* TxGetSelectionBarWidth */
};
static object host = { host_vtbl };

/* The service: only the functions the test calls. */
static HRESULT send_message(object *service, UINT msg, WPARAM wparam, LPARAM lparam)
{
    LRESULT result;
    return ((HRESULT (WINAPI *)(object *, UINT, WPARAM, LPARAM, LRESULT *))service->vtbl[3])(service, msg, wparam, lparam, &result);
}
static HRESULT draw_text_box(object *service, HDC dc, const RECT *bounds)
{
    return ((HRESULT (WINAPI *)(object *, DWORD, LONG, void *, void *, HDC, HDC, const RECT *, const RECT *, RECT *, void *, DWORD, LONG))
            service->vtbl[4])(service, DVASPECT_CONTENT, 0, NULL, NULL, dc, NULL, bounds, NULL, NULL, NULL, 0, 0);
}
static HRESULT in_place_activate(object *service, const RECT *rect)
{
    return ((HRESULT (WINAPI *)(object *, const RECT *))service->vtbl[9])(service, rect);
}
static HRESULT call(object *service, int index) { return ((HRESULT (WINAPI *)(object *))service->vtbl[index])(service); }
static HRESULT ui_activate(object *service) { return call(service, 11); }
static HRESULT ui_deactivate(object *service) { return call(service, 12); }
static HRESULT set_text(object *service, const WCHAR *text)
{
    return ((HRESULT (WINAPI *)(object *, const WCHAR *))service->vtbl[14])(service, text);
}

/* Draw the text box into a picture that shows the part of the form from (x,y) on; return the number of highlighted pixels. */
static int highlighted(object *service, int x, int y, DWORD *pixels)
{
    BITMAPINFO info = { .bmiHeader = { sizeof(info.bmiHeader), WIDTH, -HEIGHT, 1, 32, BI_RGB, 0, 0, 0, 0, 0 } };
    COLORREF color = GetSysColor(COLOR_HIGHLIGHT);
    DWORD wanted = GetRValue(color) << 16 | GetGValue(color) << 8 | GetBValue(color), *bits;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void **)&bits, NULL, 0), old = SelectObject(dc, bitmap);
    RECT rect = { 0, 0, WIDTH, HEIGHT };
    int i, count = 0;

    FillRect(dc, &rect, GetStockObject(WHITE_BRUSH));
    SetViewportOrgEx(dc, -x, -y, NULL);
    OffsetRect(&rect, x, y);
    draw_text_box(service, dc, &rect);
    GdiFlush();
    for (i = 0; i < WIDTH * HEIGHT; i++) if ((bits[i] & 0xffffff) == wanted) count++;
    memcpy(pixels, bits, WIDTH * HEIGHT * 4);
    SelectObject(dc, old);
    DeleteObject(bitmap);
    DeleteDC(dc);
    return count;
}

int main(void)
{
    static DWORD pictures[3][WIDTH * HEIGHT];
    HMODULE module = LoadLibraryA("riched20.dll");
    HRESULT (WINAPI *create)(IUnknown *, object *, IUnknown **) = (void *)GetProcAddress(module, "CreateTextServices");
    const IID *iid = (const IID *)GetProcAddress(module, "IID_ITextServices");
    RECT rect = { 0, 0, WIDTH, HEIGHT };
    IUnknown *unknown = NULL;
    object *service = NULL;
    HRESULT hr;
    int none, all, moved;

    OleInitialize(NULL);
    window = CreateWindowA("static", "", WS_POPUP, 0, 0, WIDTH, HEIGHT, NULL, NULL, NULL, NULL);
    if (!create || !iid || create(NULL, &host, &unknown) || !unknown ||
        unknown->lpVtbl->QueryInterface(unknown, iid, (void **)&service))
    {
        printf("FAIL cannot create the text service\n");
        return 1;
    }

    hr = in_place_activate(service, &rect);
    check(hr == S_OK, "the text box can be activated in place");
    hr = ui_activate(service);
    printf("     answer %08lx\n", hr);
    check(hr == S_OK, "the text box can take the focus");
    hr = ui_deactivate(service);
    printf("     answer %08lx\n", hr);
    check(hr == S_OK, "the text box can give the focus away");
    ui_activate(service);

    set_text(service, L"Text");
    send_message(service, WM_SETFOCUS, 0, 0);
    send_message(service, EM_SETSEL, 0, 0);
    none = highlighted(service, 0, 0, pictures[0]);
    send_message(service, EM_SETSEL, 0, 4);
    all = highlighted(service, 0, 0, pictures[1]);
    moved = highlighted(service, 60, 20, pictures[2]);
    printf("     highlighted pixels: %d without a selection, %d with one, %d with a moved origin\n", none, all, moved);
    check(!none, "nothing is highlighted without a selection");
    check(all > 100, "selected text is highlighted");
    check(moved == all, "selected text is highlighted when the origin is moved");
    check(!memcmp(pictures[1], pictures[2], sizeof(pictures[1])), "the pictures are the same");

    return failures ? 1 : 0;
}
