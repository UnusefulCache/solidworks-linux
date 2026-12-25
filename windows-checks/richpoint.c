/*
 * richpoint.c: where does ITextRange::GetPoint say that a character is, and how does MoveEnd count lines?
 * Shows a small window for a moment, sends no input. gcc -O2 -Wall -o richpoint.exe richpoint.c -lole32 -loleaut32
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

static HWND edit;
static ITextDocument *doc;

static POINT char_pos(int pos)
{
    POINTL pt = {0};
    POINT ret;

    SendMessageW(edit, EM_POSFROMCHAR, (WPARAM)&pt, pos);
    ret.x = pt.x; ret.y = pt.y;
    ClientToScreen(edit, &ret);
    return ret;
}

static void show_point(int start, int end, LONG type)
{
    ITextRange *range;
    LONG x = -7777, y = -7777;
    POINT s = char_pos(start), e = char_pos(end);
    HRESULT hr;

    ITextDocument_Range(doc, start, end, &range);
    hr = ITextRange_GetPoint(range, type, &x, &y);
    ITextRange_Release(range);
    if (x == -7777 && y == -7777) printf(" [%ld: %lx unchanged]", type, hr);
    else printf(" [%ld: %lx start%+ld,%+ld end%+ld,%+ld]", type, hr, x - s.x, y - s.y, x - e.x, y - e.y);
}

static void show_move(int start, int end, LONG count)
{
    ITextRange *range;
    LONG delta = -7777;
    HRESULT hr;

    ITextDocument_Range(doc, start, end, &range);
    hr = ITextRange_MoveEnd(range, tomLine, count, &delta);
    ITextRange_GetStart(range, (LONG *)&start);
    ITextRange_GetEnd(range, (LONG *)&end);
    ITextRange_Release(range);
    if (delta == -7777) printf(" [%+ld: %lx delta unchanged, %d-%d]", count, hr, start, end);
    else printf(" [%+ld: %lx %+ld, %d-%d]", count, hr, delta, start, end);
}

static void test(const char *dll, const WCHAR *class)
{
    static const LONG types[] = { 0, 2, 6, 8, 10, 24, 26, 32, 34, 38, 40, 56, 256, 258, 512, 1, 4, 16, 64 };
    static const int counts[] = { -1, 1, -2, 2, -20, 20 };
    CHARFORMATW format = { sizeof(format) };
    IRichEditOle *ole = NULL;
    int i, k, lines, length, positions[30], n = 0;
    ITextRange *range;
    HRESULT hr;
    LONG x, y;
    MSG msg;

    printf("== %s\n", dll);
    if (!LoadLibraryA(dll)) { printf("no such library\n"); return; }
    edit = CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE, class, L"", WS_POPUP | WS_VISIBLE | ES_MULTILINE, 200, 150, 260, 300, 0, 0, 0, NULL);
    if (!edit) { printf("no window\n"); return; }
    format.dwMask = CFM_FACE | CFM_SIZE;
    format.yHeight = 200;
    lstrcpyW(format.szFaceName, L"Arial");
    SendMessageW(edit, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&format);
    SetWindowTextW(edit, L"one two\rthree\vfour\r\rthis is a paragraph that has more than one line because it is long\rend");
    while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
    SendMessageW(edit, EM_GETOLEINTERFACE, 0, (LPARAM)&ole);
    if (!ole || FAILED(IUnknown_QueryInterface((IUnknown *)ole, &my_ITextDocument, (void **)&doc))) { printf("no document\n"); return; }

    ITextDocument_Range(doc, 0, 0, &range);
    ITextRange_GetStoryLength(range, (LONG *)&length);
    lines = SendMessageW(edit, EM_GETLINECOUNT, 0, 0);
    printf("story length %d, %d lines:", length, lines);
    for (i = 0; i < lines; i++)
    {
        int first = SendMessageW(edit, EM_LINEINDEX, i, 0);
        POINT pt = char_pos(first);
        printf(" %d(%ld,%ld)", first, pt.x - 200, pt.y - 150);
        positions[n++] = first;
        if (i == 0) positions[n++] = 3;
        if (i == 0) positions[n++] = 7;
        if (i == 1) positions[n++] = 13;
        if (i == 5) positions[n++] = first + 3;
    }
    positions[n++] = length - 1;
    positions[n++] = length;
    hr = ITextRange_GetPoint(range, 0, NULL, &y); printf("\nno x: %lx", hr);
    hr = ITextRange_GetPoint(range, 0, &x, NULL); printf(", no y: %lx\n", hr);
    ITextRange_Release(range);

    printf("GetPoint, range 1-3:\n ");
    for (i = 0; i < sizeof(types) / sizeof(types[0]); i++) show_point(1, 3, types[i]);
    printf("\nGetPoint, right end of ranges from 0:\n");
    for (i = 0; i < n; i++)
    {
        printf(" 0-%d:", positions[i]);
        show_point(0, positions[i], 2); show_point(0, positions[i], 0); show_point(0, positions[i], 10);
        printf(" empty range:"); show_point(positions[i], positions[i], 2); printf("\n");
    }
    printf("MoveEnd by lines, ranges from 0:\n");
    for (i = 0; i < n; i++)
    {
        printf(" 0-%d:", positions[i]);
        for (k = 0; k < sizeof(counts) / sizeof(counts[0]); k++) show_move(0, positions[i], counts[k]);
        printf("\n");
    }
    printf("MoveEnd by lines, ranges from 2 before the end, and empty ranges:\n");
    for (i = 1; i < n; i++)
    {
        printf(" %d-%d:", max(positions[i] - 2, 0), positions[i]);
        show_move(max(positions[i] - 2, 0), positions[i], -1);
        printf(" %d-%d:", positions[i], positions[i]);
        show_move(positions[i], positions[i], -1); show_move(positions[i], positions[i], 1); printf("\n");
    }

    MoveWindow(edit, 200, 150, 260, 30, TRUE);
    SendMessageW(edit, EM_SETSEL, 0, 0); SendMessageW(edit, EM_SCROLLCARET, 0, 0);
    printf("character outside the window, 0-%d:", length - 1);
    show_point(0, length - 1, 0); show_point(0, length - 1, 2); show_point(0, length - 1, 512); show_point(0, length - 1, 514); printf("\n");
    ShowWindow(edit, SW_HIDE);
    printf("window hidden, 0-3:"); show_point(0, 3, 0); show_point(0, 3, 512); printf("\n");
    DestroyWindow(edit);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    OleInitialize(NULL);
    test("riched20.dll", L"RichEdit20W");
    test("msftedit.dll", L"RichEdit50W");
    return 0;
}
