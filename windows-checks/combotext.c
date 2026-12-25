/* combotext.c: what is selected in the edit field of a combo box after the program has set its text in different ways.
 * Runs on a desktop of its own ("combotext.exe desktop") so that it doesn't touch the visible one. */
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <string.h>

static HWND parent, other, combo, edit;

static void show( const char *what )
{
    char text[100]; DWORD from = 99, to = 99, efrom = 99, eto = 99;
    MSG msg;
    while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
    GetWindowTextA( combo, text, sizeof(text) );
    SendMessageA( combo, CB_GETEDITSEL, (WPARAM)&from, (LPARAM)&to );
    SendMessageA( edit, EM_GETSEL, (WPARAM)&efrom, (LPARAM)&eto );
    printf( "  %-52s \"%s\" %lu-%lu (edit %lu-%lu) item %d focus %s\n", what, text, from, to, efrom, eto,
            (int)SendMessageA( combo, CB_GETCURSEL, 0, 0 ), GetFocus() == edit ? "edit" : GetFocus() == other ? "other" : GetFocus() == combo ? "combo" : "none" );
}

static void run( const char *name, DWORD style, BOOL focus )
{
    COMBOBOXINFO info = { sizeof(info) };

    printf( "%s, %s the focus\n", name, focus ? "with" : "without" );
    combo = CreateWindowA( "ComboBox", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_AUTOHSCROLL | style, 10, 10, 200, 150, parent, (HMENU)1, 0, 0 );
    GetComboBoxInfo( combo, &info ); edit = info.hwndItem;
    SendMessageA( combo, CB_ADDSTRING, 0, (LPARAM)"first" );
    SendMessageA( combo, CB_ADDSTRING, 0, (LPARAM)"second" );
    SetFocus( focus ? combo : other );
    show( "start" );
    SetWindowTextA( combo, "text" );                             show( "SetWindowText(combo)" );
    SendMessageA( edit, EM_SETSEL, 2, 2 );                       show( "cursor to 2" );
    SetWindowTextA( combo, "text" );                             show( "SetWindowText(combo), same text" );
    SendMessageA( edit, EM_SETSEL, 0, -1 );                      show( "all selected" );
    SetWindowTextA( combo, "other" );                            show( "SetWindowText(combo)" );
    SendMessageA( combo, CB_SETCURSEL, 1, 0 );                   show( "CB_SETCURSEL 1" );
    SetWindowTextA( combo, "text" );                             show( "SetWindowText(combo)" );
    SendMessageA( combo, CB_SETCURSEL, -1, 0 );                  show( "CB_SETCURSEL -1" );
    SetWindowTextA( combo, "text" );                             show( "SetWindowText(combo)" );
    SendMessageA( edit, EM_SETSEL, 4, 4 );
    SendMessageA( combo, CB_INSERTSTRING, 0, (LPARAM)"text" );   show( "CB_INSERTSTRING" );
    SendMessageA( combo, CB_SETCURSEL, -1, 0 );                  show( "CB_SETCURSEL -1" );
    SetWindowTextA( combo, "text" );                             show( "SetWindowText(combo)" );
    SendMessageA( combo, CB_SETCURSEL, 0, 0 );                   show( "CB_SETCURSEL 0" );
    SendMessageA( combo, CB_SELECTSTRING, -1, (LPARAM)"sec" );   show( "CB_SELECTSTRING" );
    SetWindowTextA( edit, "direct" );                            show( "SetWindowText(edit)" );
    SetFocus( focus ? other : combo );                           show( "focus moved" );
    SetFocus( focus ? combo : other );                           show( "focus back" );
    SendMessageA( edit, EM_SETSEL, 1, 1 );
    MoveWindow( combo, 10, 10, 150, 150, TRUE );                 show( "cursor to 1, narrower" );
    SetWindowTextA( combo, "text" );
    SendMessageA( combo, CB_RESETCONTENT, 0, 0 );                show( "SetWindowText(combo), CB_RESETCONTENT" );
    DestroyWindow( combo );
}

int main( int argc, char **argv )
{
    HDESK desk = 0; INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES }; int i;

    setvbuf( stdout, NULL, _IONBF, 0 );
    if (argc > 1 && !strcmp( argv[1], "desktop" ))
    {
        desk = CreateDesktopA( "combotext", NULL, NULL, 0, GENERIC_ALL, NULL );
        printf( "own desktop: %d\n", desk && SetThreadDesktop( desk ) );
    }
    printf( "InitCommonControlsEx %d\n", InitCommonControlsEx( &icc ) );
    parent = CreateWindowA( "Static", "combotext", WS_POPUP | WS_VISIBLE, 50, 50, 300, 200, 0, 0, 0, 0 );
    other = CreateWindowA( "Button", "other", WS_CHILD | WS_VISIBLE, 10, 160, 80, 24, parent, 0, 0, 0 );
    SetActiveWindow( parent );
    { char module[MAX_PATH] = ""; combo = CreateWindowA( "ComboBox", "", WS_CHILD, 0, 0, 10, 10, parent, 0, 0, 0 );
      GetModuleFileNameA( (HMODULE)GetClassLongPtrA( combo, GCLP_HMODULE ), module, sizeof(module) );
      printf( "class from %s\n", module ); DestroyWindow( combo ); }
    for (i = 0; i < 2; i++)
    {
        run( "CBS_DROPDOWN", CBS_DROPDOWN, i );
        run( "CBS_SIMPLE", CBS_SIMPLE, i );
    }
    DestroyWindow( parent );
    printf( "done\n" );
    return 0;
}
