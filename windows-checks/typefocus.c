/* typefocus: the windows inside the Save As dialog, and where the keyboard goes after the file type changes.
 * Opens the dialog three times and closes it by itself. Saves nothing. "desktop" as argument: on a desktop of its own, invisible.
 * build: x86_64-w64-mingw32-gcc -O2 -o typefocus.exe typefocus.c -lole32 -luuid -lshell32
 */
#define COBJMACROS
#include <windows.h>
#include <shobjidl.h>
#include <stdio.h>

static IFileDialog *dialog;
static int mode, step;
static HWND top, types;

static HWND walk( HWND h, const char *cls ) { return h ? FindWindowExA( h, 0, cls, NULL ) : 0; }
/* the way SOLIDWORKS seems to take */
static HWND sink( void ) { return walk( walk( walk( top, "DUIViewWndClassName" ), "DirectUIHWND" ), "FloatNotifySink" ); }

static void line( const char *what, HWND h )
{
    char c[80] = ""; WCHAR t[80] = L""; DWORD a = 0, b = 0;
    if (h) { GetClassNameA( h, c, 80 ); SendMessageW( h, WM_GETTEXT, 80, (LPARAM)t ); }
    if (!lstrcmpiA( c, "Edit" )) SendMessageA( h, EM_GETSEL, (WPARAM)&a, (LPARAM)&b );
    printf( "%s: [%s] id %d \"%ls\" selection %lu-%lu\n", what, c, h ? (int)GetWindowLongPtrA( h, GWLP_ID ) : 0, t, a, b );
}
static void focus( const char *what ) { HWND h = GetFocus(); int d; line( what, h ); for (d = 0; h && h != top && d < 8; d++) { char c[80]; h = GetParent( h ); GetClassNameA( h, c, 80 ); printf( "      in [%s]\n", c ); } }
static void tree( HWND h, int d )
{
    char c[80] = ""; WCHAR t[40] = L""; RECT r; HWND k;
    GetClassNameA( h, c, 80 ); SendMessageW( h, WM_GETTEXT, 40, (LPARAM)t ); GetWindowRect( h, &r ); MapWindowPoints( 0, top, (POINT *)&r, 2 );
    printf( "%*s[%s] id %d%s%s (%ld,%ld)-(%ld,%ld) \"%ls\"\n", d * 2 + 2, "", c, (int)GetWindowLongPtrA( h, GWLP_ID ), GetWindowLongA( h, GWL_STYLE ) & WS_VISIBLE ? "" : " hidden",
            GetWindowLongA( h, GWL_STYLE ) & WS_DISABLED ? " disabled" : "", r.left, r.top, r.right, r.bottom, t );
    if (d < 6) for (k = GetWindow( h, GW_CHILD ); k; k = GetWindow( k, GW_HWNDNEXT )) tree( k, d + 1 );
}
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
    UINT n = 0; IFileDialog_GetFileTypeIndex( d, &n ); printf( "  the program is told: type %u\n", n );
    if (mode == 1) SetFocus( 0 );
    if (mode == 2) SetFocus( walk( walk( sink(), "ComboBox" ), "Edit" ) );
    return S_OK;
}
static IFileDialogEventsVtbl vt = { qi, ref, ref, ok, changing, ok, ok, share, type, over };
static IFileDialogEvents events = { &vt };

static void key( WPARAM k ) { BYTE none[256] = { 0 }; SetKeyboardState( none ); PostMessageA( GetFocus() ? GetFocus() : top, WM_KEYDOWN, k, 1 ); PostMessageA( GetFocus() ? GetFocus() : top, WM_KEYUP, k, 0xc0000001 ); }

static void CALLBACK tick( HWND h, UINT m, UINT_PTR id, DWORD t )
{
    if (!top) { EnumThreadWindows( GetCurrentThreadId(), findtop, 0 ); if (!top) return; }
    switch (step++)
    {
    case 0: case 1: return;
    case 2:
        if (!mode) { printf( "windows of the dialog\n" ); tree( top, 0 ); }
        printf( "%s\n", mode == 0 ? "the program does nothing when the type changes" : mode == 1 ? "the program calls SetFocus(NULL)" : "the program focuses DUIViewWndClassName > DirectUIHWND > FloatNotifySink > ComboBox > Edit" );
        EnumChildWindows( top, find, 0 ); focus( "  at the start" ); line( "  first FloatNotifySink", sink() ); line( "  ComboBox in it", walk( sink(), "ComboBox" ) ); line( "  Edit in it", walk( walk( sink(), "ComboBox" ), "Edit" ) );
        line( "  list of types", types ); SetFocus( types ); return;
    case 3: focus( "  type list focused" ); key( VK_DOWN ); return;
    case 4: focus( "  after Down" ); key( VK_DOWN ); return;
    case 5: focus( "  after Down again" ); if (GetFocus()) PostMessageA( GetFocus(), WM_CHAR, 'x', 1 ); return;
    case 6: { WCHAR *n = NULL; focus( "  after typing x" ); IFileDialog_GetFileName( dialog, &n ); printf( "  file name \"%ls\"\n", n ? n : L"" ); fflush( stdout ); IFileDialog_Close( dialog, S_OK ); } return;
    default: PostMessageA( top, WM_COMMAND, IDCANCEL, 0 );
    }
}

int main( int argc, char **argv )
{
    COMDLG_FILTERSPEC specs[4] = { { L"First (*.aaa)", L"*.aaa" }, { L"Second (*.bbb)", L"*.bbb" }, { L"Third (*.ccc)", L"*.ccc" }, { L"Fourth (*.ddd)", L"*.ddd" } };
    if (argc > 1) SetThreadDesktop( CreateDesktopA( "typefocus", 0, 0, 0, GENERIC_ALL, 0 ) );
    CoInitialize( 0 );
    for (mode = 0; mode < 3; mode++)
    {
        DWORD cookie; UINT_PTR timer; HRESULT hr;
        if (CoCreateInstance( &CLSID_FileSaveDialog, NULL, CLSCTX_INPROC, &IID_IFileDialog, (void **)&dialog )) return 1;
        IFileDialog_SetFileTypes( dialog, 4, specs ); IFileDialog_SetFileName( dialog, L"Part1.aaa" ); IFileDialog_SetDefaultExtension( dialog, L"aaa" );
        IFileDialog_Advise( dialog, &events, &cookie );
        top = types = 0; step = 0; timer = SetTimer( 0, 0, 500, tick ); hr = IFileDialog_Show( dialog, 0 ); KillTimer( 0, timer );
        printf( "closed, %#lx\n", hr ); fflush( stdout ); IFileDialog_Unadvise( dialog, cookie ); IFileDialog_Release( dialog );
    }
    printf( "done\n" ); return 0;
}
