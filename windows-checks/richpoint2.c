/*
 * richpoint2.c: how big does a rich edit control want to be (EM_REQUESTRESIZE), does its text fit into that size,
 * and from when does ITextRange::GetPoint say that a position is outside the window?
 * Shows a small window for a moment, sends no input. gcc -O2 -Wall -o richpoint2.exe richpoint2.c -lole32 -loleaut32 -luuid
 */
#define COBJMACROS
#define INITGUID
#include <stdio.h>
#include <windows.h>
#include <richedit.h>
#include <ole2.h>
#include <richole.h>
#include <tom.h>

DEFINE_GUID(my_ITextDocument, 0x8cc497c0, 0xa1df, 0x11ce, 0x80, 0x98, 0x00, 0xaa, 0x00, 0x47, 0xbe, 0x5d);

static HWND parent, edit;
static ITextDocument *doc;
static RECT requested;
static int requests;

static LRESULT CALLBACK parent_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NOTIFY && ((NMHDR *)lp)->code == EN_REQUESTRESIZE)
    {
        requested = ((REQRESIZE *)lp)->rc;
        requests++;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void request(const char *when)
{
    requests = 0;
    SetRectEmpty(&requested);
    SendMessageW(edit, EM_SETEVENTMASK, 0, ENM_REQUESTRESIZE);
    SendMessageW(edit, EM_REQUESTRESIZE, 0, 0);
    SendMessageW(edit, EM_SETEVENTMASK, 0, 0);
    printf("%s: %d requests, last (%ld,%ld)-(%ld,%ld)\n", when, requests, requested.left, requested.top, requested.right, requested.bottom);
}

static HRESULT point(int start, int end, LONG type, POINT *pt)
{
    ITextRange *range;
    HRESULT hr;

    pt->x = pt->y = -7777;
    ITextDocument_Range(doc, start, end, &range);
    hr = ITextRange_GetPoint(range, type, &pt->x, &pt->y);
    ITextRange_Release(range);
    if (pt->x != -7777) ScreenToClient(edit, pt);
    return hr;
}

static void add(const WCHAR *text, DWORD effects)
{
    CHARFORMATW format = { sizeof(format) };

    format.dwMask = CFM_ITALIC | CFM_BOLD;
    format.dwEffects = effects;
    SendMessageW(edit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&format);
    SendMessageW(edit, EM_REPLACESEL, 0, (LPARAM)text);
}

static void test(const char *dll, const WCHAR *class, DWORD style, DWORD ex_style, BOOL effects)
{
    static const LONG types[] = { 0, 2, 8, 24, 256, 512 };
    CHARFORMATW format = { sizeof(format) };
    IRichEditOle *ole = NULL;
    int i, k, length, lines;
    HRESULT hr, last;
    RECT rect;
    POINT pt;

    printf("\n== %s, style %lx %lx%s\n", dll, style, ex_style, effects ? ", bold and italic" : "");
    if (!LoadLibraryA(dll)) { printf("no such library\n"); return; }
    edit = CreateWindowExW(ex_style, class, L"", WS_CHILD | WS_VISIBLE | ES_MULTILINE | style, 0, 0, 1528, 10, parent, 0, 0, NULL);
    format.dwMask = CFM_FACE | CFM_SIZE;
    format.yHeight = 200;
    lstrcpyW(format.szFaceName, L"Arial");
    SendMessageW(edit, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&format);
    add(L"MsgBox(", 0);
    add(L"Prompt", effects ? CFE_BOLD | CFE_ITALIC : 0);
    add(L", [", 0);
    add(L"Buttons", effects ? CFE_ITALIC : 0);
    add(L" As VbMsgBoxStyle = vbOKOnly], [Title], [HelpFile], [Context]) As VbMsgBoxResult", 0);
    SendMessageW(edit, EM_GETOLEINTERFACE, 0, (LPARAM)&ole);
    if (!ole || FAILED(IUnknown_QueryInterface((IUnknown *)ole, &my_ITextDocument, (void **)&doc))) { printf("no document\n"); return; }
    length = GetWindowTextLengthW(edit);

    request("size in a wide window");
    hr = point(0, length, 0, &pt);
    printf("end of the text: %lx %ld,%ld\n", hr, pt.x, pt.y);
    SetRect(&rect, 0, 0, requested.right - requested.left, requested.bottom - requested.top);
    AdjustWindowRectEx(&rect, GetWindowLongW(edit, GWL_STYLE), FALSE, ex_style);
    MoveWindow(edit, 0, 0, rect.right - rect.left, rect.bottom - rect.top, TRUE);
    GetClientRect(edit, &rect);
    printf("client area with that size %ldx%ld, lines %d\n", rect.right, rect.bottom, (int)SendMessageW(edit, EM_GETLINECOUNT, 0, 0));
    SendMessageW(edit, EM_GETRECT, 0, (LPARAM)&rect);
    printf("text area (%ld,%ld)-(%ld,%ld)\n", rect.left, rect.top, rect.right, rect.bottom);
    request("size again");
    hr = point(0, length, 0, &pt); printf("end of the text: %lx %ld,%ld\n", hr, pt.x, pt.y);

    for (i = requested.right + 20, lines = 0; i > 100; i--)
    {
        MoveWindow(edit, 0, 0, i, 60, TRUE);
        k = SendMessageW(edit, EM_GETLINECOUNT, 0, 0);
        if (lines && k != lines) { printf("%d lines in a window %d wide, %d lines from %d\n", lines, i + 1, k, i); break; }
        lines = k;
    }

    printf("GetPoint of the text's end, window as wide as that size and x high:\n");
    for (i = 0; i < sizeof(types) / sizeof(types[0]); i++)
    {
        printf(" type %ld:", types[i]);
        for (k = 0, last = -1; k < 40; k++)
        {
            MoveWindow(edit, 0, 0, 1200, k, TRUE);
            hr = point(0, length, types[i], &pt);
            if (hr != last) printf(" from height %d: %lx (y %ld)", k, hr, pt.y);
            last = hr;
        }
        printf("\n");
    }
    /* without line breaks, so that the end can be to the right of the window */
    SendMessageW(edit, EM_SETTARGETDEVICE, 0, 1);
    MoveWindow(edit, 0, 0, 1200, 60, TRUE);
    hr = point(0, length, 0, &pt);
    printf("without line breaks: lines %d, end of the text: %lx %ld,%ld\n", (int)SendMessageW(edit, EM_GETLINECOUNT, 0, 0), hr, pt.x, pt.y);
    lines = pt.x;
    for (i = 0; i < 2; i++)
    {
        printf(" type %d:", i * 2);
        for (k = lines + 30, last = -1; k > lines - 30; k--)
        {
            MoveWindow(edit, 0, 0, k, 60, TRUE);
            hr = point(0, length, i * 2, &pt);
            if (hr != last) printf(" width %d: %lx (x %ld)", k, hr, pt.x);
            last = hr;
        }
        printf("\n");
    }
    DestroyWindow(edit);
}

int main(void)
{
    WNDCLASSW wc = {0};

    setvbuf(stdout, NULL, _IONBF, 0);
    OleInitialize(NULL);
    wc.lpfnWndProc = parent_proc;
    wc.lpszClassName = L"richpoint2";
    RegisterClassW(&wc);
    parent = CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE, wc.lpszClassName, L"", WS_POPUP | WS_VISIBLE, 100, 150, 1540, 80, 0, 0, 0, NULL);
    test("riched20.dll", L"RichEdit20W", 0, 0, FALSE);
    test("riched20.dll", L"RichEdit20W", 0, 0, TRUE);
    test("riched20.dll", L"RichEdit20W", WS_BORDER, 0, TRUE);
    test("riched20.dll", L"RichEdit20W", 0, WS_EX_CLIENTEDGE, FALSE);
    test("msftedit.dll", L"RichEdit50W", 0, 0, TRUE);
    return 0;
}
