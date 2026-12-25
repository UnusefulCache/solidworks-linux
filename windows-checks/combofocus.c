/* combofocus.c: what a combo box selects when it gets and loses the focus in different ways, and what it tells its parent.
 * "combofocus.exe desktop" runs on a desktop of its own and doesn't touch the visible one. */
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <string.h>

static HWND parent, other, combo, edit, second;
static char events[400];

static void add( const char *text ) { if (strlen( events ) + strlen( text ) + 2 < sizeof(events)) { strcat( events, " " ); strcat( events, text ); } }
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
static INT_PTR CALLBACK dlgproc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_COMMAND) proc( hwnd, msg, wp, lp );
    return FALSE;
}
static void pump(void) { MSG msg; while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) { TranslateMessage( &msg ); DispatchMessageA( &msg ); } }
static const char *focus_name(void)
{
    HWND focus = GetFocus();
    return focus == edit ? "edit" : focus == other ? "other" : focus == combo ? "combo" : focus == parent ? "parent" : focus ? "?" : "none";
}
static void show( const char *what )
{
    DWORD from = 99, to = 99; char text[60];
    pump();
    SendMessageA( edit, EM_GETSEL, (WPARAM)&from, (LPARAM)&to );
    GetWindowTextA( combo, text, sizeof(text) );
    printf( "  %-44s \"%s\" %lu-%lu item %d %s focus %s;%s\n", what, text, from, to, (int)SendMessageA( combo, CB_GETCURSEL, 0, 0 ),
            SendMessageA( combo, CB_GETDROPPEDSTATE, 0, 0 ) ? "open" : "closed", focus_name(), events );
    events[0] = 0;
}
static void click( HWND hwnd, int x, int y )
{
    SendMessageA( hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( x, y ) );
    SendMessageA( hwnd, WM_LBUTTONUP, 0, MAKELPARAM( x, y ) );
}
static void key( HWND hwnd, UINT vk ) { SendMessageA( hwnd, WM_KEYDOWN, vk, 1 ); SendMessageA( hwnd, WM_KEYUP, vk, 0xc0000001 ); }
static void leave(void) { SetFocus( other ); SetWindowTextA( combo, "second" ); pump(); events[0] = 0; }

static void run( const char *name, DWORD style )
{
    COMBOBOXINFO info = { sizeof(info) }; RECT rc; int x, i;

    printf( "%s\n", name );
    combo = CreateWindowA( "ComboBox", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_TABSTOP | CBS_AUTOHSCROLL | style, 10, 10, 200, 150, parent, (HMENU)1, 0, 0 );
    GetComboBoxInfo( combo, &info ); edit = info.hwndItem;
    SendMessageA( combo, CB_ADDSTRING, 0, (LPARAM)"first" );
    SendMessageA( combo, CB_ADDSTRING, 0, (LPARAM)"second" );
    for (i = 0; i < 2; i++)
    {
        printf( " round %d\n", i + 1 );
        leave(); SetFocus( combo );                                   show( "SetFocus(combo)" );
        SendMessageA( edit, EM_SETSEL, 2, 2 ); SetFocus( combo );     show( "cursor to 2, SetFocus(combo) again" );
        SendMessageA( edit, EM_SETSEL, 2, 2 ); SetFocus( edit );      show( "cursor to 2, SetFocus(edit)" );
        SetFocus( other );                                            show( "SetFocus(other)" );
        SetFocus( edit );                                             show( "SetFocus(edit) from other" );
        SendMessageA( edit, EM_SETSEL, 1, 3 ); SetFocus( other );     show( "select 1-3, SetFocus(other)" );
        SetFocus( combo ); SendMessageA( edit, EM_SETSEL, 1, 3 ); SetFocus( 0 );       show( "select 1-3, SetFocus(0)" );
        SetFocus( combo );                                            show( "SetFocus(combo)" );
        leave(); x = (short)LOWORD( SendMessageA( edit, EM_POSFROMCHAR, 3, 0 ) );
        click( edit, x + 1, 5 );                                      show( "click into the text at 3" );
        leave(); GetClientRect( combo, &rc );
        if ((style & 3) == CBS_DROPDOWN)
        {
            click( combo, rc.right - 8, 8 );                          show( "click on the arrow" );
            key( edit, VK_DOWN );                                     show( "Down" );
            key( edit, VK_ESCAPE );                                   show( "Escape" );
            leave(); click( combo, rc.right - 8, 8 );                 show( "click on the arrow" );
            click( combo, rc.right - 8, 8 );                          show( "click on the arrow again" );
            SendMessageA( edit, EM_SETSEL, 2, 2 ); click( combo, rc.right - 8, 8 );  show( "cursor to 2, click on the arrow" );
            key( edit, VK_RETURN );                                   show( "Enter" );
            SendMessageA( combo, CB_SHOWDROPDOWN, 1, 0 );             show( "CB_SHOWDROPDOWN 1" );
            SetFocus( other );                                        show( "SetFocus(other) while open" );
        }
        leave(); SetFocus( combo ); SendMessageA( edit, EM_SETSEL, 2, 2 );
        key( edit, VK_UP );                                           show( "cursor to 2, Up" );
        SendMessageA( edit, WM_CHAR, 'x', 1 );                        show( "type x" );
        leave(); SetFocus( combo ); SendMessageA( edit, EM_SETSEL, 1, 3 ); SetActiveWindow( second );  show( "select 1-3, other window active" );
        SetActiveWindow( parent );                                    show( "window active again" );
        SetFocus( other ); events[0] = 0;
    }
    DestroyWindow( combo ); events[0] = 0;
}

int main( int argc, char **argv )
{
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES }; WNDCLASSA cls = { 0 }; HDESK desk; int i;
    struct { DLGTEMPLATE t; WORD menu, cls, title; } tmpl = { { WS_POPUP | WS_VISIBLE, 0, 0, 20, 20, 150, 100 }, 0, 0, 0 };

    setvbuf( stdout, NULL, _IONBF, 0 );
    if (argc > 1 && !strcmp( argv[1], "desktop" ))
    {
        desk = CreateDesktopA( "combofocus", NULL, NULL, 0, GENERIC_ALL, NULL );
        printf( "own desktop: %d\n", desk && SetThreadDesktop( desk ) );
    }
    InitCommonControlsEx( &icc );
    cls.lpfnWndProc = proc; cls.lpszClassName = "combofocus"; cls.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); RegisterClassA( &cls );
    second = CreateWindowA( "Static", "second", WS_POPUP | WS_VISIBLE, 400, 50, 100, 100, 0, 0, 0, 0 );
    for (i = 0; i < 2; i++)
    {
        printf( "=== %s\n", i ? "dialog" : "plain window" );
        if (i) parent = CreateDialogIndirectParamA( 0, &tmpl.t, 0, dlgproc, 0 );
        else parent = CreateWindowA( "combofocus", "combofocus", WS_POPUP | WS_VISIBLE, 50, 50, 300, 200, 0, 0, 0, 0 );
        other = CreateWindowA( "Button", "other", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 10, 120, 80, 24, parent, 0, 0, 0 );
        SetActiveWindow( parent );
        run( "CBS_DROPDOWN", CBS_DROPDOWN );
        run( "CBS_SIMPLE", CBS_SIMPLE );
        if (i)
        {
            /* the dialog keys */
            MSG msg = { 0 };
            combo = CreateWindowA( "ComboBox", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_AUTOHSCROLL | CBS_DROPDOWN, 10, 10, 200, 150, parent, (HMENU)1, 0, 0 );
            { COMBOBOXINFO info = { sizeof(info) }; GetComboBoxInfo( combo, &info ); edit = info.hwndItem; }
            SetWindowTextA( combo, "second" ); SetFocus( other ); events[0] = 0; printf( "Tab\n" );
            for (i = 0; i < 4; i++)
            {
                msg.hwnd = GetFocus(); msg.message = WM_KEYDOWN; msg.wParam = VK_TAB; msg.lParam = 1;
                IsDialogMessageA( parent, &msg ); show( "Tab" );
                if (GetFocus() == edit) SendMessageA( edit, EM_SETSEL, 1, 1 );
            }
            i = 1;
        }
        DestroyWindow( parent );
    }
    printf( "done\n" );
    return 0;
}
