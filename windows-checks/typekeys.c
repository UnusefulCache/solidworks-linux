/* typekeys: Save As and Open dialogs: which keys and clicks in the list of file types tell the program, and when.
 * Opens each dialog a few times and closes it by itself. Saves and opens nothing. "desktop" as argument: on a desktop of its own, invisible.
 * build: x86_64-w64-mingw32-gcc -O2 -o typekeys.exe typekeys.c -lole32 -luuid -lshell32
 */
#define COBJMACROS
#include <windows.h>
#include <shobjidl.h>
#include <stdio.h>

static IFileDialog *dialog;
static int step;
static HWND top, types;

static HWND walk( HWND h, const char *cls ) { return h ? FindWindowExA( h, 0, cls, NULL ) : 0; }
/* the way SOLIDWORKS seems to take */
static HWND sink( void ) { return walk( walk( walk( top, "DUIViewWndClassName" ), "DirectUIHWND" ), "FloatNotifySink" ); }

static BOOL CALLBACK find( HWND h, LPARAM l ) { char c[80]; GetClassNameA( h, c, 80 ); if (!lstrcmpiA( c, "ComboBox" ) && SendMessageA( h, CB_GETCOUNT, 0, 0 ) == 4) types = h; return TRUE; }
static BOOL CALLBACK findtop( HWND h, LPARAM l ) { char c[80]; GetClassNameA( h, c, 80 ); if (!strcmp( c, "#32770" ) && IsWindowVisible( h )) top = h; return TRUE; }

static HRESULT WINAPI qi( IFileDialogEvents *i, REFIID r, void **o ) { *o = i; return S_OK; }
static ULONG WINAPI ref( IFileDialogEvents *i ) { return 2; }
static HRESULT WINAPI ok( IFileDialogEvents *i, IFileDialog *d ) { return S_OK; }
static HRESULT WINAPI changing( IFileDialogEvents *i, IFileDialog *d, IShellItem *s ) { return S_OK; }
static HRESULT WINAPI share( IFileDialogEvents *i, IFileDialog *d, IShellItem *s, FDE_SHAREVIOLATION_RESPONSE *r ) { return E_NOTIMPL; }
static HRESULT WINAPI over( IFileDialogEvents *i, IFileDialog *d, IShellItem *s, FDE_OVERWRITE_RESPONSE *r ) { return E_NOTIMPL; }
static HRESULT WINAPI type( IFileDialogEvents *i, IFileDialog *d )
{
    UINT n = 0; IFileDialog_GetFileTypeIndex( d, &n ); printf( "    the program is told: type %u\n", n );
    return S_OK;
}
static IFileDialogEventsVtbl vt = { qi, ref, ref, ok, changing, ok, ok, share, type, over };
static IFileDialogEvents events = { &vt };

static void key( WPARAM k ) { BYTE none[256] = { 0 }; SetKeyboardState( none ); PostMessageA( GetFocus() ? GetFocus() : top, WM_KEYDOWN, k, 1 ); PostMessageA( GetFocus() ? GetFocus() : top, WM_KEYUP, k, 0xc0000001 ); }


static const struct { const char *name; int keys[8]; } runs[] =
{
    { "Down, Down, Enter", { VK_DOWN, VK_DOWN, VK_RETURN } },
    { "Down, Down, Escape", { VK_DOWN, VK_DOWN, VK_ESCAPE } },
    { "Down, Down, F4", { VK_DOWN, VK_DOWN, VK_F4 } },
    { "F4, Down, Enter", { VK_F4, VK_DOWN, VK_RETURN } },
    { "Down, Down, focus to the file name", { VK_DOWN, VK_DOWN, -1 } },
    { "Down, Enter (nothing changed)", { VK_DOWN, VK_RETURN } },
    { "Down, Down, Enter, Down, Up, Enter", { VK_DOWN, VK_DOWN, VK_RETURN, VK_DOWN, VK_UP, VK_RETURN } },
    { "End", { VK_END } },
    { "the letter T", { 'T' } },
    { "click in the third row", { -2, -3 } },
};
static int run, pos; static HWND name;
static void state( const char *what ) { int i = SendMessageA( types, CB_GETCURSEL, 0, 0 ); WCHAR *n = NULL; UINT t = 0; char c[80] = "none"; HWND f = GetFocus(); if (f) GetClassNameA( f, c, 80 );
    IFileDialog_GetFileName( dialog, &n ); IFileDialog_GetFileTypeIndex( dialog, &t );
    printf( "    %-12s entry %d, list %s, dialog says type %u, name \"%ls\", focus %s\n", what, i, SendMessageA( types, CB_GETDROPPEDSTATE, 0, 0 ) ? "open" : "closed", t, n ? n : L"", f == types ? "list of types" : f == name ? "file name" : c ); CoTaskMemFree( n ); }
static void CALLBACK tick( HWND h, UINT m, UINT_PTR id, DWORD t )
{
    char what[20]; int k;
    if (!top) { EnumThreadWindows( GetCurrentThreadId(), findtop, 0 ); if (!top) return; }
    if (step++ < 2) return;
    if (step > 30) { printf( "    the dialog does not close, giving up\n" ); fflush( stdout ); ExitProcess( 2 ); }
    if (step == 3)
    {
        name = GetFocus(); EnumChildWindows( top, find, 0 );
        if (!run) { char c[80] = ""; HWND p; printf( "  windows around the file name:" ); for (p = name; p && p != top; p = GetParent( p )) { GetClassNameA( p, c, 80 ); printf( " [%s] %d", c, (int)GetWindowLongPtrA( p, GWLP_ID ) ); }
            printf( "\n  windows around the list of types:" ); for (p = types; p && p != top; p = GetParent( p )) { GetClassNameA( p, c, 80 ); printf( " [%s] %d", c, (int)GetWindowLongPtrA( p, GWLP_ID ) ); }
            printf( "\n  extended user interface: %d, FloatNotifySink in DirectUIHWND: %s\n", (int)SendMessageA( types, CB_GETEXTENDEDUI, 0, 0 ), sink() ? "yes" : "no" ); }
        printf( "  %s\n", runs[run].name ); SetFocus( types ); state( "before" ); pos = 0; return;
    }
    if (pos) { k = runs[run].keys[pos - 1]; sprintf( what, k == VK_DOWN ? "Down" : k == VK_UP ? "Up" : k == VK_RETURN ? "Enter" : k == VK_ESCAPE ? "Escape" : k == VK_F4 ? "F4" : k == VK_END ? "End" : k == -1 ? "focus" : k == -2 ? "click" : k == -3 ? "row" : "key" ); state( what ); }
    if (pos < 8 && (k = runs[run].keys[pos]))
    {
        COMBOBOXINFO ci = { sizeof(ci) }; pos++;
        GetComboBoxInfo( types, &ci );
        if (k == -1) SetFocus( name );
        else if (k == -2) { PostMessageA( types, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( ci.rcButton.left + 3, 6 ) ); PostMessageA( types, WM_LBUTTONUP, 0, MAKELPARAM( ci.rcButton.left + 3, 6 ) ); }
        else if (k == -3) { int y = 2 * SendMessageA( ci.hwndList, LB_GETITEMHEIGHT, 0, 0 ) + 5; PostMessageA( ci.hwndList, WM_MOUSEMOVE, 0, MAKELPARAM( 12, y - 3 ) ); PostMessageA( ci.hwndList, WM_MOUSEMOVE, 0, MAKELPARAM( 10, y ) ); PostMessageA( ci.hwndList, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM( 10, y ) ); PostMessageA( ci.hwndList, WM_LBUTTONUP, 0, MAKELPARAM( 10, y ) ); }
        else { key( k ); if (k == 'T') PostMessageA( types, WM_CHAR, 't', 1 ); }
        return;
    }
    fflush( stdout ); IFileDialog_Close( dialog, S_OK );
    if (step > 14) PostMessageA( top, WM_COMMAND, IDCANCEL, 0 );
}

int main( int argc, char **argv )
{
    COMDLG_FILTERSPEC specs[4] = { { L"First (*.aaa)", L"*.aaa" }, { L"Second (*.bbb)", L"*.bbb" }, { L"Third (*.ccc)", L"*.ccc" }, { L"Fourth (*.ddd)", L"*.ddd" } };
    int open;
    if (argc > 1) SetThreadDesktop( CreateDesktopA( "typekeys", 0, 0, 0, GENERIC_ALL, 0 ) );
    CoInitialize( 0 );
    for (open = 0; open < 2; open++) for (run = 0; run < sizeof(runs) / sizeof(runs[0]); run++)
    {
        DWORD cookie; UINT_PTR timer; HRESULT hr;
        if (CoCreateInstance( open ? &CLSID_FileOpenDialog : &CLSID_FileSaveDialog, NULL, CLSCTX_INPROC, &IID_IFileDialog, (void **)&dialog )) return 1;
        if (!run) printf( "%s\n", open ? "Open" : "Save As" );
        IFileDialog_SetFileTypes( dialog, 4, specs ); IFileDialog_SetFileName( dialog, L"Part1.aaa" ); IFileDialog_SetDefaultExtension( dialog, L"aaa" );
        IFileDialog_Advise( dialog, &events, &cookie );
        top = types = 0; step = 0; timer = SetTimer( 0, 0, 300, tick ); hr = IFileDialog_Show( dialog, 0 ); KillTimer( 0, timer ); (void)hr;
        fflush( stdout ); IFileDialog_Unadvise( dialog, cookie ); IFileDialog_Release( dialog );
    }
    printf( "done\n" ); return 0;
}
