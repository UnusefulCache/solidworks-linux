/* combolist.c: how the open list of a combo box closes after typing part of an entry, and what the arrow keys report.
 * "combolist.exe desktop" runs on a desktop of its own and doesn't touch the visible one. */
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
        case CBN_SETFOCUS: add( "setfocus" ); break;
        case CBN_KILLFOCUS: add( "killfocus" ); break;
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
static WNDPROC edit_proc;
static LRESULT CALLBACK sub_proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    char buf[40];
    if (msg == EM_SETSEL) { sprintf( buf, "SETSEL %d,%d", (int)wp, (int)lp ); add( buf ); }
    if (msg == WM_SETTEXT) add( "SETTEXT" );
    return CallWindowProcA( edit_proc, hwnd, msg, wp, lp );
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


static void word( const char *text ) { while (*text) { PostMessageA( edit, WM_CHAR, (BYTE)*text++, 1 ); pump( 0 ); } }
static void begin( int item, BOOL open ) { SetFocus( combo ); SendMessageA( combo, CB_SHOWDROPDOWN, 0, 0 ); SendMessageA( combo, CB_SETCURSEL, item, 0 ); if (open) SendMessageA( combo, CB_SHOWDROPDOWN, 1, 0 ); pump( 0 ); events[0] = 0; }
static void arrow(void)
{
    RECT rc; GetClientRect( combo, &rc );
    SendMessageA( combo, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( rc.right - 8, 8 ) ); SendMessageA( combo, WM_LBUTTONUP, 0, MAKELPARAM( rc.right - 8, 8 ) );
}

int main( int argc, char **argv )
{
    static const char *items[] = { "one", "first", "second", "seven", "third", "a", "b", "c", "d", "e", "f", "g", "seventh", "h" };
    static const char *typed[] = { "thi", "third", "zz", "" };
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES }; WNDCLASSA cls = { 0 }; HDESK desk; int i, j;
    COMBOBOXINFO info = { sizeof(info) };

    setvbuf( stdout, NULL, _IONBF, 0 );
    if (argc > 1 && !strcmp( argv[1], "desktop" ))
    {
        desk = CreateDesktopA( "combolist", NULL, NULL, 0, GENERIC_ALL, NULL );
        printf( "own desktop: %d\n", desk && SetThreadDesktop( desk ) );
    }
    InitCommonControlsEx( &icc );
    cls.lpfnWndProc = proc; cls.lpszClassName = "combolist"; cls.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); RegisterClassA( &cls );
    parent = CreateWindowA( "combolist", "combolist", WS_POPUP | WS_VISIBLE, 50, 50, 300, 300, 0, 0, 0, 0 );
    other = CreateWindowA( "Button", "other", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 10, 220, 80, 24, parent, 0, 0, 0 );
    SetActiveWindow( parent );
    combo = CreateWindowA( "ComboBox", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_AUTOHSCROLL | CBS_NOINTEGRALHEIGHT | CBS_DROPDOWN, 10, 10, 200, 100, parent, (HMENU)1, 0, 0 );
    GetComboBoxInfo( combo, &info ); edit = info.hwndItem; list = info.hwndList;
    for (j = 0; j < 14; j++) SendMessageA( combo, CB_ADDSTRING, 0, (LPARAM)items[j] );
    edit_proc = (WNDPROC)SetWindowLongPtrA( edit, GWLP_WNDPROC, (LONG_PTR)sub_proc );
    SetFocus( combo );                                              show( "SetFocus(combo)" );
    SetFocus( other );                                              show( "SetFocus(other)" );
    for (i = 0; i < 4; i++)
    {
        printf( "item 1, list open, typed \"%s\"\n", typed[i] );
        begin( 1, TRUE ); word( typed[i] ); events[0] = 0; key( VK_RETURN );            show( "Enter" );
        begin( 1, TRUE ); word( typed[i] ); events[0] = 0; key( VK_ESCAPE );            show( "Escape" );
        begin( 1, TRUE ); word( typed[i] ); events[0] = 0; SetFocus( other );           show( "SetFocus(other)" );
        begin( 1, TRUE ); word( typed[i] ); events[0] = 0; arrow();                     show( "click on the arrow" );
        begin( 1, TRUE ); word( typed[i] ); events[0] = 0; SendMessageA( combo, CB_SHOWDROPDOWN, 0, 0 ); show( "CB_SHOWDROPDOWN 0" );
        begin( 1, TRUE ); word( typed[i] ); events[0] = 0; key( VK_F4 );                show( "F4" );
        begin( 1, TRUE ); word( typed[i] ); events[0] = 0; key( VK_DOWN );              show( "Down" );
        events[0] = 0; key( VK_RETURN );                                                show( "Down, Enter" );
        begin( 1, TRUE ); word( typed[i] ); key( VK_DOWN ); key( VK_DOWN ); events[0] = 0; key( VK_ESCAPE );  show( "Down, Down, Escape" );
        begin( 1, TRUE ); word( typed[i] ); key( VK_DOWN ); events[0] = 0; SetFocus( other );                 show( "Down, SetFocus(other)" );
        begin( 1, FALSE ); word( typed[i] ); events[0] = 0; SetFocus( other );          show( "list closed, SetFocus(other)" );
        begin( 1, FALSE ); word( typed[i] ); events[0] = 0; arrow();                    show( "list closed, click on the arrow" );
        begin( 1, FALSE ); word( typed[i] ); events[0] = 0; key( VK_F4 );               show( "list closed, F4" );
        events[0] = 0; key( VK_ESCAPE );                                                show( "  Escape" );
        begin( 1, FALSE ); word( typed[i] ); events[0] = 0; key( VK_UP );               show( "list closed, Up" );
    }
    printf( "other keys\n" );
    begin( 13, FALSE ); key( VK_NEXT );  show( "last item, Page Down" );
    begin( 0, FALSE ); key( VK_PRIOR );  show( "first item, Page Up" );
    begin( 5, FALSE ); key( VK_NEXT );   show( "item 5, Page Down" );
    begin( 5, FALSE ); key( VK_PRIOR );  show( "item 5, Page Up" );
    begin( 5, FALSE ); key( VK_HOME );   show( "item 5, Home" );
    begin( 5, FALSE ); key( VK_END );    show( "item 5, End" );
    begin( 0, FALSE ); SetWindowTextA( combo, "abc" ); events[0] = 0; key( VK_UP );  show( "item 0, other text, Up" );
    begin( -1, FALSE ); SetWindowTextA( combo, "abc" ); events[0] = 0; key( VK_UP ); show( "no item, other text, Up" );
    printf( "clicks\n" );
    leave( "one two" ); mouse( WM_LBUTTONDOWN, MK_LBUTTON, 1 ); mouse( WM_LBUTTONUP, 0, 1 );
    mouse( WM_LBUTTONDBLCLK, MK_LBUTTON, 1 ); mouse( WM_LBUTTONUP, 0, 1 );              show( "double click at 1" );
    leave( "one two" ); mouse( WM_LBUTTONDOWN, MK_LBUTTON, 1 );
    printf( "  capture %d\n", GetCapture() == edit ); mouse( WM_LBUTTONUP, 0, 1 );
    begin( 1, TRUE ); mouse( WM_LBUTTONDOWN, MK_LBUTTON, 2 ); mouse( WM_LBUTTONUP, 0, 2 );  show( "list open, click at 2" );
    DestroyWindow( parent );
    printf( "done\n" );
    return 0;
}
