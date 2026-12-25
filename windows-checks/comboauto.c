/* comboauto.c: programs that choose an entry or open the list themselves while the user types (auto-completion).
 * "comboauto.exe desktop" runs on a desktop of its own and doesn't touch the visible one. */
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
static int act_on, act_what;
static void act( int code )
{
    char typed[60]; int n = act_what; DWORD len;
    if (code != act_on) return;
    act_on = 0;  /* once only */
    add( "[" );
    GetWindowTextA( edit, typed, 60 ); len = strlen( typed );
    switch (n)
    {
    case 0: SendMessageA( combo, CB_SELECTSTRING, -1, (LPARAM)typed ); SendMessageA( combo, CB_SETEDITSEL, 0, MAKELPARAM( len, -1 ) ); break;
    case 1: SendMessageA( combo, CB_SETCURSEL, 3, 0 ); break;
    case 2: SendMessageA( combo, CB_SHOWDROPDOWN, 1, 0 ); break;
    case 3: SetWindowTextA( combo, "other" ); break;
    case 4: SendMessageA( combo, CB_RESETCONTENT, 0, 0 ); SendMessageA( combo, CB_ADDSTRING, 0, (LPARAM)"new" ); break;
    }
    add( "]" );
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
        case CBN_EDITCHANGE: add( "editchange" ); act( CBN_EDITCHANGE ); break;
        case CBN_EDITUPDATE: add( "editupdate" ); act( CBN_EDITUPDATE ); break;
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

static void fill(void)
{
    static const char *items[] = { "one", "first", "second", "seven", "third", "a", "b", "c", "d", "e", "f", "g", "seventh", "h" };
    int j;
    SendMessageA( combo, CB_SHOWDROPDOWN, 0, 0 );
    SendMessageA( combo, CB_RESETCONTENT, 0, 0 );
    for (j = 0; j < 14; j++) SendMessageA( combo, CB_ADDSTRING, 0, (LPARAM)items[j] );
}

int main( int argc, char **argv )
{
    static const char *what[] = { "CB_SELECTSTRING", "CB_SETCURSEL 3", "CB_SHOWDROPDOWN 1", "SetWindowText", "new content" };
    static const char *typed[] = { "t", "q" };
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES }; WNDCLASSA cls = { 0 }; HDESK desk; int i, k, open, code;
    COMBOBOXINFO info = { sizeof(info) }; char line[80];

    setvbuf( stdout, NULL, _IONBF, 0 );
    if (argc > 1 && !strcmp( argv[1], "desktop" ))
    {
        desk = CreateDesktopA( "comboauto", NULL, NULL, 0, GENERIC_ALL, NULL );
        printf( "own desktop: %d\n", desk && SetThreadDesktop( desk ) );
    }
    InitCommonControlsEx( &icc );
    cls.lpfnWndProc = proc; cls.lpszClassName = "comboauto"; cls.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); RegisterClassA( &cls );
    parent = CreateWindowA( "comboauto", "comboauto", WS_POPUP | WS_VISIBLE, 50, 50, 300, 300, 0, 0, 0, 0 );
    SetActiveWindow( parent );
    combo = CreateWindowA( "ComboBox", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_AUTOHSCROLL | CBS_NOINTEGRALHEIGHT | CBS_DROPDOWN, 10, 10, 200, 100, parent, (HMENU)1, 0, 0 );
    GetComboBoxInfo( combo, &info ); edit = info.hwndItem; list = info.hwndList;
    for (code = CBN_EDITUPDATE; code >= CBN_EDITCHANGE; code--)
        for (open = 0; open < 2; open++)
        {
            printf( "in %s, list %s\n", code == CBN_EDITUPDATE ? "editupdate" : "editchange", open ? "open" : "closed" );
            for (i = 0; i < 5; i++)
                for (k = 0; k < 2; k++)
                {
                    act_on = 0; fill(); SetFocus( combo ); SendMessageA( combo, CB_SETCURSEL, 1, 0 );
                    if (open) SendMessageA( combo, CB_SHOWDROPDOWN, 1, 0 );
                    pump( 0 ); events[0] = 0; act_on = code; act_what = i;
                    PostMessageA( edit, WM_CHAR, (BYTE)typed[k][0], 1 );
                    sprintf( line, "%s, typed \"%s\"", what[i], typed[k] ); show( line );
                }
        }
    DestroyWindow( parent );
    printf( "done\n" );
    return 0;
}
