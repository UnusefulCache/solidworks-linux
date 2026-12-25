/* comboclick.c: which window has the mouse while the list of a combo box is open, and what a click elsewhere does.
 * "comboclick.exe desktop" runs on a desktop of its own and doesn't touch the visible one. */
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
static void clean(void) { static BYTE state[256]; SetKeyboardState( state ); }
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

static const char *name_of( HWND hwnd ) { return !hwnd ? "none" : hwnd == combo ? "combo" : hwnd == edit ? "edit" : hwnd == list ? "list" : hwnd == parent ? "parent" : hwnd == other ? "other" : "?"; }
/* a click as the real mouse would send it: to the window that has the capture, otherwise to the target */
static void real( UINT msg, WPARAM keys, HWND target, int x, int y )
{
    HWND hwnd = GetCapture(); POINT pt = { x, y };
    if (!hwnd) hwnd = target;
    MapWindowPoints( target, hwnd, &pt, 1 );
    PostMessageA( hwnd, msg, keys, MAKELPARAM( pt.x, pt.y ) ); pump( 0 );
}
static void click( HWND target, int x, int y ) { real( WM_LBUTTONDOWN, MK_LBUTTON, target, x, y ); real( WM_LBUTTONUP, 0, target, x, y ); }
static void press( UINT vk ) { clean(); PostMessageA( edit, WM_KEYDOWN, vk, 1 ); PostMessageA( edit, WM_KEYUP, vk, 0xc0000001 ); pump( 0 ); }
static void altpress( UINT vk ) { clean(); PostMessageA( edit, WM_SYSKEYDOWN, vk, 0x20000001 ); PostMessageA( edit, WM_SYSKEYUP, vk, 0xe0000001 ); pump( 0 ); }

static void open_list( int how )
{
    RECT rc;
    SendMessageA( combo, CB_SHOWDROPDOWN, 0, 0 ); if (GetCapture()) ReleaseCapture();
    SetFocus( combo ); SendMessageA( combo, CB_SETCURSEL, 1, 0 ); pump( 0 );
    GetClientRect( combo, &rc );
    if (how == 0) SendMessageA( combo, CB_SHOWDROPDOWN, 1, 0 );
    if (how == 1) click( combo, rc.right - 8, 8 );
    if (how == 2) press( VK_F4 );
    pump( 0 );
}

int main( int argc, char **argv )
{
    static const char *items[] = { "one", "first", "second", "seven", "third", "a", "b", "c", "d", "e", "f", "g", "seventh", "h" };
    static const char *hows[] = { "CB_SHOWDROPDOWN", "a click on the arrow", "F4" };
    static const char *thens[] = { "nothing", "Down", "typed \"thi\"", "typed \"zz\"" };
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES }; WNDCLASSA cls = { 0 }; HDESK desk; int i, j, k; RECT rc;
    COMBOBOXINFO info = { sizeof(info) }; char line[80];

    setvbuf( stdout, NULL, _IONBF, 0 );
    if (argc > 1 && !strcmp( argv[1], "desktop" ))
    {
        desk = CreateDesktopA( "comboclick", NULL, NULL, 0, GENERIC_ALL, NULL );
        printf( "own desktop: %d\n", desk && SetThreadDesktop( desk ) );
    }
    InitCommonControlsEx( &icc );
    cls.lpfnWndProc = proc; cls.lpszClassName = "comboclick"; cls.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); RegisterClassA( &cls );
    parent = CreateWindowA( "comboclick", "comboclick", WS_POPUP | WS_VISIBLE, 50, 50, 300, 300, 0, 0, 0, 0 );
    other = CreateWindowA( "Button", "other", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 10, 220, 80, 24, parent, 0, 0, 0 );
    SetActiveWindow( parent );
    combo = CreateWindowA( "ComboBox", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_AUTOHSCROLL | CBS_NOINTEGRALHEIGHT | CBS_DROPDOWN, 10, 10, 200, 100, parent, (HMENU)1, 0, 0 );
    GetComboBoxInfo( combo, &info ); edit = info.hwndItem; list = info.hwndList; GetClientRect( combo, &rc );
    for (j = 0; j < 14; j++) SendMessageA( combo, CB_ADDSTRING, 0, (LPARAM)items[j] );
    edit_proc = (WNDPROC)SetWindowLongPtrA( edit, GWLP_WNDPROC, (LONG_PTR)sub_proc );
    for (i = 0; i < 3; i++)
    {
        printf( "list opened with %s\n", hows[i] );
        for (j = 0; j < 4; j++)
            for (k = 0; k < (i == 1 ? 5 : 3); k++)
            {
                static const char *where[] = { "into the text", "beside it", "on the arrow", "into the list", "on the button" };
                open_list( i );
                if (j == 1) press( VK_DOWN );
                if (j >= 2) { const char *p = j == 2 ? "thi" : "zz"; while (*p) { clean(); PostMessageA( edit, WM_CHAR, (BYTE)*p++, 1 ); pump( 0 ); } }
                if (!k) printf( "  %s, mouse belongs to: %s\n", thens[j], name_of( GetCapture() ) );
                events[0] = 0;
                if (k == 0) click( edit, 12, 5 );
                if (k == 1) click( parent, 250, 200 );
                if (k == 2) click( combo, rc.right - 8, 8 );
                if (k == 3) click( list, 10, 5 );
                if (k == 4) click( other, 10, 10 );
                sprintf( line, "  click %s", where[k] ); show( line );
                if (GetCapture()) printf( "      mouse still belongs to: %s\n", name_of( GetCapture() ) );
                if (GetFocus() != edit) printf( "      focus: %s\n", name_of( GetFocus() ) );
            }
    }
    printf( "Alt and the arrow keys\n" );
    open_list( 3 ); events[0] = 0; altpress( VK_DOWN );                 show( "list closed, Alt+Down" );
    open_list( 3 ); events[0] = 0; altpress( VK_UP );                   show( "list closed, Alt+Up" );
    open_list( 2 ); events[0] = 0; altpress( VK_DOWN );                 show( "list open, Alt+Down" );
    open_list( 2 ); press( VK_DOWN ); events[0] = 0; altpress( VK_UP ); show( "list open, Down, Alt+Up" );
    printf( "double clicks without the focus\n" );
    for (i = 1; i < 6; i += 2)
    {
        leave( "one two" ); mouse( WM_LBUTTONDOWN, MK_LBUTTON, i ); mouse( WM_LBUTTONUP, 0, i );
        mouse( WM_LBUTTONDBLCLK, MK_LBUTTON, i ); mouse( WM_LBUTTONUP, 0, i );
        sprintf( line, "  double click at %d", i ); show( line );
    }
    DestroyWindow( parent );
    printf( "done\n" );
    return 0;
}
