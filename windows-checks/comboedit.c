/* comboedit.c: clicking and dragging in the text of a combo box, and which item is selected while typing.
 * "comboedit.exe desktop" runs on a desktop of its own and doesn't touch the visible one. */
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <string.h>

static HWND parent, other, combo, edit, list;
static char events[600];

static void add( const char *text )
{
    char buf[40];
    sprintf( buf, " %s(%d)", text, (int)SendMessageA( combo, CB_GETCURSEL, 0, 0 ) );
    if (strlen( events ) + strlen( buf ) + 1 < sizeof(events)) strcat( events, buf );
}
static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_COMMAND && lp && (HWND)lp == combo)
        switch (HIWORD( wp ))
        {
        case CBN_DROPDOWN: add( "dropdown" ); break;
        case CBN_CLOSEUP: add( "closeup" ); break;
        case CBN_SELENDOK: add( "selendok" ); break;
        case CBN_SELENDCANCEL: add( "selendcancel" ); break;
        case CBN_SELCHANGE: add( "selchange" ); break;
        case CBN_EDITCHANGE: add( "editchange" ); break;
        case CBN_EDITUPDATE: add( "editupdate" ); break;
        }
    return DefWindowProcA( hwnd, msg, wp, lp );
}
static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms; MSG msg;
    do { while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) { TranslateMessage( &msg ); DispatchMessageA( &msg ); } if (ms) Sleep( 5 ); } while ((int)(end - GetTickCount()) > 0);
}
static void show( const char *what )
{
    DWORD from = 99, to = 99; char text[60];
    pump( 0 );
    SendMessageA( edit, EM_GETSEL, (WPARAM)&from, (LPARAM)&to );
    GetWindowTextA( edit, text, sizeof(text) );
    printf( "  %-42s \"%s\" %lu-%lu", what, text, from, to );
    if (combo) printf( " item %d %s; list sel %d caret %d top %d;%s", (int)SendMessageA( combo, CB_GETCURSEL, 0, 0 ),
                       SendMessageA( combo, CB_GETDROPPEDSTATE, 0, 0 ) ? "open" : "closed", (int)SendMessageA( list, LB_GETCURSEL, 0, 0 ),
                       (int)SendMessageA( list, LB_GETCARETINDEX, 0, 0 ), (int)SendMessageA( list, LB_GETTOPINDEX, 0, 0 ), events );
    printf( "\n" );
    events[0] = 0;
}
static int pos( int i ) { return (short)LOWORD( SendMessageA( edit, EM_POSFROMCHAR, i, 0 ) ) + 1; }
static void mouse( UINT msg, WPARAM keys, int i ) { SendMessageA( edit, msg, keys, MAKELPARAM( pos( i ), 5 ) ); }
static void leave( const char *text ) { SetFocus( other ); SetWindowTextA( combo ? combo : edit, text ); pump( 0 ); events[0] = 0; }
static void key( UINT vk ) { PostMessageA( edit, WM_KEYDOWN, vk, 1 ); PostMessageA( edit, WM_KEYUP, vk, 0xc0000001 ); pump( 0 ); }
static void type( char c ) { char text[20]; PostMessageA( edit, WM_CHAR, (BYTE)c, 1 ); sprintf( text, c == 8 ? "Backspace" : "type %c", c ); show( text ); }

static void clicks(void)
{
    leave( "second" ); mouse( WM_LBUTTONDOWN, MK_LBUTTON, 3 );       show( "press at 3" );
    pump( 250 );                                                     show( "  after 250 ms" );
    mouse( WM_MOUSEMOVE, MK_LBUTTON, 3 );                            show( "  move at 3" );
    mouse( WM_MOUSEMOVE, MK_LBUTTON, 4 );                            show( "  move to 4" );
    mouse( WM_MOUSEMOVE, MK_LBUTTON, 1 );                            show( "  move to 1" );
    mouse( WM_LBUTTONUP, 0, 1 );                                     show( "  release" );
    mouse( WM_LBUTTONDOWN, MK_LBUTTON, 3 );                          show( "press at 3 again" );
    mouse( WM_MOUSEMOVE, MK_LBUTTON, 5 );                            show( "  move to 5" );
    mouse( WM_LBUTTONUP, 0, 5 );                                     show( "  release" );
    leave( "second" ); mouse( WM_LBUTTONDOWN, MK_LBUTTON, 3 ); mouse( WM_LBUTTONUP, 0, 3 );    show( "click at 3" );
    mouse( WM_LBUTTONDOWN, MK_LBUTTON, 3 ); mouse( WM_LBUTTONUP, 0, 3 );                       show( "click at 3 again" );
    leave( "one two" ); mouse( WM_LBUTTONDOWN, MK_LBUTTON, 5 ); mouse( WM_LBUTTONUP, 0, 5 );
    mouse( WM_LBUTTONDBLCLK, MK_LBUTTON, 5 ); mouse( WM_LBUTTONUP, 0, 5 );                     show( "double click at 5" );
    leave( "second" ); mouse( WM_LBUTTONDOWN, MK_LBUTTON | MK_SHIFT, 3 ); mouse( WM_LBUTTONUP, MK_SHIFT, 3 );  show( "Shift+click at 3" );
    leave( "second" ); mouse( WM_RBUTTONDOWN, MK_RBUTTON, 3 );                                 show( "right button at 3" );
}

int main( int argc, char **argv )
{
    static const char *items[] = { "one", "first", "second", "seven", "third", "a", "b", "c", "d", "e", "f", "g", "seventh", "h" };
    static const struct { const char *name; DWORD style; } styles[] = { { "CBS_DROPDOWN", CBS_DROPDOWN }, { "CBS_SIMPLE", CBS_SIMPLE } };
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES }; WNDCLASSA cls = { 0 }; HDESK desk; int i, j, open;

    setvbuf( stdout, NULL, _IONBF, 0 );
    if (argc > 1 && !strcmp( argv[1], "desktop" ))
    {
        desk = CreateDesktopA( "comboedit", NULL, NULL, 0, GENERIC_ALL, NULL );
        printf( "own desktop: %d\n", desk && SetThreadDesktop( desk ) );
    }
    InitCommonControlsEx( &icc );
    cls.lpfnWndProc = proc; cls.lpszClassName = "comboedit"; cls.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); RegisterClassA( &cls );
    parent = CreateWindowA( "comboedit", "comboedit", WS_POPUP | WS_VISIBLE, 50, 50, 300, 300, 0, 0, 0, 0 );
    other = CreateWindowA( "Button", "other", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 10, 220, 80, 24, parent, 0, 0, 0 );
    SetActiveWindow( parent );
    printf( "Edit\n" );
    edit = CreateWindowA( "Edit", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 10, 10, 200, 24, parent, 0, 0, 0 );
    clicks();
    DestroyWindow( edit );
    for (i = 0; i < 2; i++)
    {
        COMBOBOXINFO info = { sizeof(info) };
        printf( "%s\n", styles[i].name );
        combo = CreateWindowA( "ComboBox", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_AUTOHSCROLL | CBS_NOINTEGRALHEIGHT | styles[i].style, 10, 10, 200, 100, parent, (HMENU)1, 0, 0 );
        GetComboBoxInfo( combo, &info ); edit = info.hwndItem; list = info.hwndList;
        for (j = 0; j < 14; j++) SendMessageA( combo, CB_ADDSTRING, 0, (LPARAM)items[j] );
        clicks();
        for (open = 0; open < (i ? 1 : 2); open++)
        {
            printf( " %s\n", i ? "typing" : open ? "typing, list open" : "typing, list closed" );
            SetFocus( combo ); SendMessageA( combo, CB_SETCURSEL, 1, 0 );
            if (open) SendMessageA( combo, CB_SHOWDROPDOWN, 1, 0 );
            events[0] = 0;                                           show( "CB_SETCURSEL 1" );
            type( 's' ); type( 'e' ); type( 'v' ); type( 'e' ); type( 'n' ); type( 't' ); type( 'x' ); type( 8 );
            key( VK_DOWN );                                          show( "Down" );
            type( 'q' );
            key( VK_DOWN );                                          show( "Down" );
            key( VK_UP );                                            show( "Up" );
            key( VK_UP );                                            show( "Up" );
            key( VK_UP );                                            show( "Up" );
            SendMessageA( combo, CB_SETCURSEL, 1, 0 ); events[0] = 0;
            SendMessageA( edit, EM_REPLACESEL, 0, (LPARAM)"thi" );   show( "EM_REPLACESEL thi" );
            if (!i && !open) { SendMessageA( combo, CB_SHOWDROPDOWN, 1, 0 ); show( "CB_SHOWDROPDOWN 1" ); }
            if (!i) { key( VK_ESCAPE );                              show( "Escape" ); }
            SendMessageA( combo, CB_SETCURSEL, 1, 0 ); events[0] = 0;
            SetWindowTextA( edit, "seven" );                         show( "SetWindowText(edit) seven" );
            SetWindowTextA( combo, "seventh" );                      show( "SetWindowText(combo) seventh" );
            if (!i) { SendMessageA( combo, CB_SHOWDROPDOWN, 1, 0 );  show( "CB_SHOWDROPDOWN 1" ); key( VK_RETURN ); show( "Enter" ); }
            SendMessageA( combo, CB_SETCURSEL, 13, 0 ); events[0] = 0; key( VK_DOWN );  show( "last item, Down" );
            SendMessageA( combo, CB_SETCURSEL, 0, 0 ); events[0] = 0; key( VK_UP );     show( "first item, Up" );
            SetFocus( other ); events[0] = 0;
        }
        DestroyWindow( combo ); events[0] = 0;
    }
    DestroyWindow( parent );
    printf( "done\n" );
    return 0;
}
