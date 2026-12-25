/* What happens to the part of a window that still has to be painted when the window is moved or resized?
 * Marks a part of a child window (or of its parent) as invalid, moves the child, and prints what is invalid afterwards.
 * Shows a small window for about three seconds, doesn't activate it, sends no input and changes nothing.
 *
 * x86_64-w64-mingw32-gcc -O2 -Wall -o pending.exe pending.c -lgdi32 */
#include <windows.h>
#include <stdio.h>

static HWND parent;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_PAINT)
    {
        PAINTSTRUCT ps;
        BeginPaint( hwnd, &ps );
        EndPaint( hwnd, &ps );
        return 0;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static void flush( void )
{
    DWORD end = GetTickCount() + 20;
    MSG msg;

    do
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 5 );
    } while ((int)(end - GetTickCount()) > 0);
    RedrawWindow( parent, NULL, 0, RDW_VALIDATE | RDW_ALLCHILDREN );
}

static const char *region( HWND hwnd )
{
    static char buffer[2][80];
    static int n;
    HRGN rgn = CreateRectRgn( 0, 0, 0, 0 );
    int type = GetUpdateRgn( hwnd, rgn, FALSE );
    char *ret = buffer[n++ % 2];
    RECT r = { 0 };

    GetRgnBox( rgn, &r );
    if (type == NULLREGION) strcpy( ret, "nothing" );
    else sprintf( ret, "(%ld,%ld)-(%ld,%ld)%s", r.left, r.top, r.right, r.bottom, type == COMPLEXREGION ? " complex" : "" );
    DeleteObject( rgn );
    return ret;
}

int main( void )
{
    static const struct { const char *name; UINT style; DWORD ex; } kinds[] =
    {
        { "normal child", 0, 0 },
        { "child with CS_HREDRAW | CS_VREDRAW", CS_HREDRAW | CS_VREDRAW, 0 },
        { "child with WS_EX_TRANSPARENT", 0, WS_EX_TRANSPARENT },
    };
    static const struct { const char *name; int x, y, cx, cy; UINT flags; } moves[] =
    {
        { "same place, NOREDRAW", 20, 20, 100, 60, SWP_NOREDRAW },
        { "moved, NOREDRAW", 40, 50, 100, 60, SWP_NOREDRAW },
        { "larger, NOREDRAW", 20, 20, 150, 90, SWP_NOREDRAW },
        { "wider, NOREDRAW", 20, 20, 150, 60, SWP_NOREDRAW },
        { "smaller, NOREDRAW", 20, 20, 80, 50, SWP_NOREDRAW },
        { "moved and larger, NOREDRAW", 40, 50, 150, 90, SWP_NOREDRAW },
        { "moved", 40, 50, 100, 60, 0 },
        { "larger", 20, 20, 150, 90, 0 },
        { "smaller", 20, 20, 80, 50, 0 },
    };
    static const RECT parts[] = { { 0, 0, 0, 0 }, { 10, 10, 30, 20 }, { 0, 0, 100, 60 } };
    WNDCLASSA cls = { .lpfnWndProc = proc, .hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1) };
    static const char *names[] = { "nothing invalid", "part invalid", "all invalid" };
    unsigned int i, j, k;
    HWND child;
    RECT r;

    cls.lpszClassName = "swl pending parent";
    RegisterClassA( &cls );
    parent = CreateWindowExA( WS_EX_NOACTIVATE | WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "swl pending parent", "", WS_POPUP | WS_BORDER,
                              60, 60, 300, 220, 0, 0, 0, NULL );
    ShowWindow( parent, SW_SHOWNOACTIVATE );
    for (i = 0; i < 3; i++)
    {
        char name[40];

        sprintf( name, "swl pending child %u", i );
        cls.lpszClassName = name;
        cls.style = kinds[i].style;
        RegisterClassA( &cls );
        printf( "%s\n", kinds[i].name );
        child = CreateWindowExA( kinds[i].ex, name, "", WS_CHILD | WS_VISIBLE, 20, 20, 100, 60, parent, 0, 0, NULL );
        for (j = 0; j < 3; j++)
        {
            printf( "  %s\n", names[j] );
            for (k = 0; k < ARRAYSIZE(moves); k++)
            {
                SetWindowPos( child, 0, 20, 20, 100, 60, SWP_NOZORDER | SWP_NOACTIVATE );
                flush();
                if (j) InvalidateRect( child, &parts[j], TRUE );
                SetWindowPos( child, 0, moves[k].x, moves[k].y, moves[k].cx, moves[k].cy, moves[k].flags | SWP_NOZORDER | SWP_NOACTIVATE );
                printf( "    %-28s child %-28s parent %s\n", moves[k].name, region( child ), region( parent ) );
            }
        }
        /* only the upper half of the child is inside the invalid part of the parent, and then inside the parent itself */
        SetWindowPos( child, 0, 20, 20, 100, 60, SWP_NOZORDER | SWP_NOACTIVATE );
        flush();
        SetRect( &r, 0, 0, 300, 50 );
        InvalidateRect( parent, &r, TRUE );
        printf( "  upper half invalid in the parent: child %s", region( child ) );
        SetWindowPos( child, 0, 40, 50, 100, 60, SWP_NOREDRAW | SWP_NOZORDER | SWP_NOACTIVATE );
        printf( ", after moving with NOREDRAW: child %s\n", region( child ) );
        GetClientRect( parent, &r );
        SetWindowPos( child, 0, 20, r.bottom - 30, 100, 60, SWP_NOZORDER | SWP_NOACTIVATE );
        flush();
        InvalidateRect( parent, NULL, TRUE );
        printf( "  lower half outside the parent: child %s", region( child ) );
        SetWindowPos( child, 0, 40, 50, 100, 60, SWP_NOREDRAW | SWP_NOZORDER | SWP_NOACTIVATE );
        printf( ", after moving with NOREDRAW: child %s\n", region( child ) );
        DestroyWindow( child );
    }
    DestroyWindow( parent );
    return 0;
}
