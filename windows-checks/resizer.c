/* What do controls still have to paint after SOLIDWORKS' way of resizing a dialog (CDlgItemResizer in sldmfcu.dll)?
 * It marks the control's old position in the dialog and moves the control without redrawing. At the end it sets
 * WS_CLIPCHILDREN, invalidates the dialog, and updates it. Prints the update regions before the update, for a dialog
 * that gets smaller and one that gets larger, and the number of wrong pixels afterwards.
 *
 * x86_64-w64-mingw32-gcc -O2 -Wall -o resizer.exe resizer.c -lgdi32 */
#include <windows.h>
#include <stdio.h>

static HWND dlg, button, edit;
static SIZE last;

static void show_region( const char *name, HWND hwnd )
{
    HRGN rgn = CreateRectRgn( 0, 0, 0, 0 );
    int type = GetUpdateRgn( hwnd, rgn, FALSE );
    RECT box = { 0 }, client, window;

    GetRgnBox( rgn, &box );
    GetClientRect( hwnd, &client );
    GetWindowRect( hwnd, &window );
    printf( "  %-7s to paint: type %d box (%ld,%ld)-(%ld,%ld), client %ldx%ld, window %ldx%ld\n", name, type, box.left, box.top,
            box.right, box.bottom, client.right, client.bottom, window.right - window.left, window.bottom - window.top );
    DeleteObject( rgn );
}

static void move( HWND hwnd, int dx, int dy, int dw )
{
    RECT r;

    GetWindowRect( hwnd, &r );
    MapWindowPoints( 0, dlg, (POINT *)&r, 2 );
    InvalidateRect( dlg, &r, TRUE );
    MoveWindow( hwnd, r.left + dx, r.top + dy, r.right - r.left + dw, r.bottom - r.top, FALSE );
}

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_SIZE && button)
    {
        int dx = LOWORD(lp) - last.cx, dy = HIWORD(lp) - last.cy;

        last.cx = LOWORD(lp);
        last.cy = HIWORD(lp);
        show_region( "dialog", hwnd );
        move( button, dx, dy, 0 );
        move( edit, 0, 0, dx );
        SetWindowLongPtrA( hwnd, GWL_STYLE, GetWindowLongPtrA( hwnd, GWL_STYLE ) | WS_CLIPCHILDREN );
        InvalidateRect( hwnd, NULL, TRUE );
        show_region( "button", button );
        show_region( "edit", edit );
        UpdateWindow( hwnd );
        SetWindowLongPtrA( hwnd, GWL_STYLE, GetWindowLongPtrA( hwnd, GWL_STYLE ) & ~WS_CLIPCHILDREN );
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;

    while ((int)(end - GetTickCount()) > 0)
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 10 );
    }
}

/* compare the window with the same window after painting everything again */
static int wrong_pixels( HWND hwnd )
{
    HDC dc = GetDC( hwnd ), mem[2];
    int i, x, y, count = 0;
    RECT r;

    GetClientRect( hwnd, &r );
    for (i = 0; i < 2; i++)
    {
        mem[i] = CreateCompatibleDC( dc );
        SelectObject( mem[i], CreateCompatibleBitmap( dc, r.right, r.bottom ) );
        BitBlt( mem[i], 0, 0, r.right, r.bottom, dc, 0, 0, SRCCOPY );
        RedrawWindow( hwnd, NULL, 0, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN | RDW_UPDATENOW );
        pump( 200 );
    }
    for (y = 0; y < r.bottom; y++) for (x = 0; x < r.right; x++) count += GetPixel( mem[0], x, y ) != GetPixel( mem[1], x, y );
    ReleaseDC( hwnd, dc );
    return count;
}

int main( void )
{
    static const SIZE sizes[] = { { 400, 285 }, { 400, 300 }, { 380, 280 }, { 440, 330 }, { 300, 200 } };
    WNDCLASSA cls = { .style = CS_DBLCLKS | CS_SAVEBITS, .lpfnWndProc = proc, .lpszClassName = "resizer", .hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1) };
    unsigned int i;
    RECT r;

    RegisterClassA( &cls );
    cls.hCursor = LoadCursorA( 0, (LPCSTR)IDC_ARROW );
    dlg = CreateWindowExA( WS_EX_TOPMOST, "resizer", "resizer", WS_POPUP | WS_CAPTION | WS_THICKFRAME | WS_VISIBLE, 100, 100, 400, 300, 0, 0, 0, NULL );
    GetClientRect( dlg, &r );
    last.cx = r.right;
    last.cy = r.bottom;
    edit = CreateWindowExA( WS_EX_CLIENTEDGE, "Edit", "text", WS_CHILD | WS_VISIBLE, 10, 10, r.right - 20, 26, dlg, 0, 0, NULL );
    button = CreateWindowExA( 0, "Button", "OK", WS_CHILD | WS_VISIBLE, r.right - 100, r.bottom - 36, 90, 28, dlg, 0, 0, NULL );
    pump( 500 );
    for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
    {
        printf( "size %ldx%ld\n", sizes[i].cx, sizes[i].cy );
        SetWindowPos( dlg, 0, 0, 0, sizes[i].cx, sizes[i].cy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
        pump( 300 );
        printf( "  wrong pixels: %d\n", wrong_pixels( dlg ) );
    }
    return 0;
}
