/* Which message makes an edit control select everything on Ctrl+A: WM_KEYDOWN 'A' or the character 1?
 * Prints the selection after each message, for the edit controls of user32 (version 5) and comctl32 version 6.
 * SOLIDWORKS' tables pass only the character to the edit control.
 *
 * x86_64-w64-mingw32-gcc -O2 -Wall -o ctrla.exe ctrla.c -lgdi32 */
#include <windows.h>
#include <stdio.h>

static const char manifest[] =
    "<assembly xmlns=\"urn:schemas-microsoft-com:asm.v1\" manifestVersion=\"1.0\">"
    "<assemblyIdentity type=\"win32\" name=\"test\" version=\"1.0.0.0\"/>"
    "<dependency><dependentAssembly><assemblyIdentity type=\"win32\" name=\"Microsoft.Windows.Common-Controls\" "
    "version=\"6.0.0.0\" processorArchitecture=\"*\" publicKeyToken=\"6595b64144ccf1df\" language=\"*\"/>"
    "</dependentAssembly></dependency></assembly>";

static void set_ctrl( BOOL down )
{
    BYTE keys[256];

    GetKeyboardState( keys );
    keys[VK_CONTROL] = keys[VK_LCONTROL] = down ? 0x80 : 0;
    SetKeyboardState( keys );
}

static void run( const char *what, DWORD style )
{
    static const struct { const char *name; UINT msg; WPARAM wp; } tests[] =
    {
        { "WM_KEYDOWN 'A'", WM_KEYDOWN, 'A' },
        { "WM_CHAR 1", WM_CHAR, 1 },
    };
    unsigned int i, ctrl;

    for (i = 0; i < 2; i++) for (ctrl = 0; ctrl < 2; ctrl++)
    {
        HWND edit = CreateWindowExA( 0, "Edit", "some text", WS_POPUP | WS_VISIBLE | style, 100, 100, 200, 60, 0, 0, 0, NULL );
        DWORD start = 99, end = 99;
        LRESULT ret;
        char text[50];

        SetFocus( edit );
        SendMessageA( edit, EM_SETSEL, 2, 2 );
        set_ctrl( ctrl );
        ret = SendMessageA( edit, tests[i].msg, tests[i].wp, 0x1e0001 );
        set_ctrl( FALSE );
        SendMessageA( edit, EM_GETSEL, (WPARAM)&start, (LPARAM)&end );
        GetWindowTextA( edit, text, sizeof(text) );
        printf( "%-22s %-15s Ctrl %d: selection %lu-%lu, returns %d, text \"%s\"\n", what, tests[i].name, ctrl, start, end, (int)ret, text );
        DestroyWindow( edit );
    }
}

int main( void )
{
    char path[MAX_PATH], dir[MAX_PATH];
    ACTCTXA ctx = { sizeof(ctx) };
    ULONG_PTR cookie;
    HANDLE file, act;
    DWORD n;

    run( "v5 single line", ES_AUTOHSCROLL );
    run( "v5 multiline", ES_MULTILINE );
    GetTempPathA( sizeof(dir), dir );
    GetTempFileNameA( dir, "man", 0, path );
    file = CreateFileA( path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, 0 );
    WriteFile( file, manifest, sizeof(manifest) - 1, &n, NULL );
    CloseHandle( file );
    ctx.lpSource = path;
    act = CreateActCtxA( &ctx );
    if (act == INVALID_HANDLE_VALUE || !ActivateActCtx( act, &cookie )) printf( "no activation context: %lu\n", GetLastError() );
    LoadLibraryA( "comctl32.dll" );
    run( "v6 single line", ES_AUTOHSCROLL );
    run( "v6 multiline", ES_MULTILINE );
    DeleteFileA( path );
    return 0;
}
