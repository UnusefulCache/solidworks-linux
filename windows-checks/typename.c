/* typename: Save As dialog: is the file name selected after the program sets it in OnTypeChange, and what does typing do then?
 * Opens the dialog a few times and closes it by itself. Saves nothing. "desktop" as argument: on a desktop of its own, invisible.
 * build: x86_64-w64-mingw32-gcc -O2 -o typename.exe typename.c -lole32 -luuid -lshell32
 */
#define COBJMACROS
#include <windows.h>
#include <shobjidl.h>
#include <stdio.h>

static IFileDialog *dialog;
static int step;
static HWND top, types;

static BOOL CALLBACK find( HWND h, LPARAM l ) { char c[80]; GetClassNameA( h, c, 80 ); if (!lstrcmpiA( c, "ComboBox" ) && SendMessageA( h, CB_GETCOUNT, 0, 0 ) == 4) types = h; return TRUE; }
static BOOL CALLBACK findtop( HWND h, LPARAM l ) { char c[80]; GetClassNameA( h, c, 80 ); if (!strcmp( c, "#32770" ) && IsWindowVisible( h )) top = h; return TRUE; }

static HRESULT WINAPI qi( IFileDialogEvents *i, REFIID r, void **o ) { *o = i; return S_OK; }
static ULONG WINAPI ref( IFileDialogEvents *i ) { return 2; }
static HRESULT WINAPI ok( IFileDialogEvents *i, IFileDialog *d ) { return S_OK; }
static HRESULT WINAPI changing( IFileDialogEvents *i, IFileDialog *d, IShellItem *s ) { return S_OK; }
static HRESULT WINAPI share( IFileDialogEvents *i, IFileDialog *d, IShellItem *s, FDE_SHAREVIOLATION_RESPONSE *r ) { return E_NOTIMPL; }
static HRESULT WINAPI over( IFileDialogEvents *i, IFileDialog *d, IShellItem *s, FDE_OVERWRITE_RESPONSE *r ) { return E_NOTIMPL; }
static int mode; static HWND name;
static void sel( const char *what ) { DWORD a = 0, b = 0; WCHAR *n = NULL; char c[80] = "none"; HWND f = GetFocus(); if (f) GetClassNameA( f, c, 80 );
    SendMessageA( name, EM_GETSEL, (WPARAM)&a, (LPARAM)&b ); IFileDialog_GetFileName( dialog, &n );
    printf( "    %-42s name \"%ls\" selection %lu-%lu, focus %s\n", what, n ? n : L"", a, b, f == types ? "list of types" : f == name ? "file name" : c ); CoTaskMemFree( n ); }
static HRESULT WINAPI type( IFileDialogEvents *i, IFileDialog *d )
{
    UINT n = 0; IFileDialog_GetFileTypeIndex( d, &n ); if (n != 2) return S_OK;
    sel( "type changed, before the program acts" );
    if (mode == 0) { SetFocus( name ); sel( "after SetFocus" ); IFileDialog_SetFileName( d, L"Part1.xyz" ); sel( "after SetFileName" ); }
    if (mode == 1) { IFileDialog_SetFileName( d, L"Part1.xyz" ); sel( "after SetFileName" ); SetFocus( name ); sel( "after SetFocus" ); }
    if (mode == 2) { IFileDialog_SetFileName( d, L"Part1.xyz" ); sel( "after SetFileName" ); }
    if (mode == 3) { SetFocus( name ); sel( "after SetFocus" ); IFileDialog_SetFileName( d, L"Part1.bbb" ); sel( "after SetFileName, same name" ); }
    if (mode == 4) { SetFocus( name ); SendMessageA( name, EM_SETSEL, 2, 4 ); sel( "after SetFocus and EM_SETSEL 2,4" ); IFileDialog_SetFileName( d, L"Part1.xyz" ); sel( "after SetFileName" ); }
    return S_OK;
}
static IFileDialogEventsVtbl vt = { qi, ref, ref, ok, changing, ok, ok, share, type, over };
static IFileDialogEvents events = { &vt };

static void key( WPARAM k ) { BYTE none[256] = { 0 }; SetKeyboardState( none ); PostMessageA( GetFocus() ? GetFocus() : top, WM_KEYDOWN, k, 1 ); PostMessageA( GetFocus() ? GetFocus() : top, WM_KEYUP, k, 0xc0000001 ); }


static const char *modes[] = { "SetFocus, then SetFileName", "SetFileName, then SetFocus", "SetFileName only", "SetFocus, then SetFileName with the same name", "SetFocus, EM_SETSEL, then SetFileName" };
static void CALLBACK tick( HWND h, UINT m, UINT_PTR id, DWORD t )
{
    if (!top) { EnumThreadWindows( GetCurrentThreadId(), findtop, 0 ); if (!top) return; }
    switch (++step)
    {
    case 1: case 2: return;
    case 3: name = GetFocus(); EnumChildWindows( top, find, 0 ); printf( "  %s\n", modes[mode] ); sel( "at the start" );
        if (!mode) { IFileDialog_SetFileName( dialog, L"Other.aaa" ); sel( "SetFileName without a change of the type" ); IFileDialog_SetFileName( dialog, L"Part1.aaa" ); }
        SetFocus( types ); sel( "list of types focused" ); SendMessageA( types, CB_SHOWDROPDOWN, 1, 0 ); key( VK_DOWN ); return;
    case 4: key( VK_RETURN ); return;
    case 5: sel( "after Down, Enter" ); if (GetFocus()) PostMessageA( GetFocus(), WM_CHAR, 'x', 1 ); return;
    case 6: sel( "after typing x" ); fflush( stdout ); IFileDialog_Close( dialog, S_OK ); return;
    default: if (step > 20) ExitProcess( 2 ); PostMessageA( top, WM_COMMAND, IDCANCEL, 0 );
    }
}

int main( int argc, char **argv )
{
    COMDLG_FILTERSPEC specs[4] = { { L"First (*.aaa)", L"*.aaa" }, { L"Second (*.bbb)", L"*.bbb" }, { L"Third (*.ccc)", L"*.ccc" }, { L"Fourth (*.ddd)", L"*.ddd" } };
    if (argc > 1) SetThreadDesktop( CreateDesktopA( "typename", 0, 0, 0, GENERIC_ALL, 0 ) );
    CoInitialize( 0 );
    for (mode = 0; mode < 5; mode++)
    {
        DWORD cookie; UINT_PTR timer;
        if (CoCreateInstance( &CLSID_FileSaveDialog, NULL, CLSCTX_INPROC, &IID_IFileDialog, (void **)&dialog )) return 1;
        IFileDialog_SetFileTypes( dialog, 4, specs ); IFileDialog_SetFileName( dialog, L"Part1.aaa" ); IFileDialog_SetDefaultExtension( dialog, L"aaa" );
        IFileDialog_Advise( dialog, &events, &cookie );
        top = types = 0; step = 0; timer = SetTimer( 0, 0, 300, tick ); IFileDialog_Show( dialog, 0 ); KillTimer( 0, timer );
        fflush( stdout ); IFileDialog_Unadvise( dialog, cookie ); IFileDialog_Release( dialog );
    }
    printf( "done\n" ); return 0;
}
