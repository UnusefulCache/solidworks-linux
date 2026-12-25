/* tippending: does a tooltip that is still waiting for its delay appear, although its owner has hidden it
 * or the pointer has moved on? SOLIDWORKS does this in its tree: one tool for the whole tree, one relayed
 * WM_MOUSEMOVE when the pointer enters the top row, and ShowWindow( SW_HIDE ) when it leaves that row.
 *   x86_64-w64-mingw32-gcc -O2 -o tippending.exe tippending.c -lcomctl32 -lgdi32
 * Puts a small window under the pointer for about 12 seconds and moves the pointer by 60 pixels in cases 3 to 5
 * (and back at the end). No clicks, no keys, no focus. */
#define _WIN32_IE 0x0600
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms; MSG m;
    while (GetTickCount() < end) { while (PeekMessageA( &m, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &m ); Sleep( 5 ); }
}
int main( int argc, char **argv )
{
    static const char *names[] = { "", "relayed once", "relayed once, hidden after 100 ms", "relayed once, pointer moved after 100 ms",
                                   "relayed once, hidden and pointer moved after 100 ms", "shown first, then hidden and pointer moved" };
    char ver[MAX_PATH] = "", dir[MAX_PATH], man[MAX_PATH]; POINT start, pt; HWND w, tip; ACTCTXA ctx = { sizeof(ctx) }; ULONG_PTR cookie; HANDLE h; FILE *f; int v, i;
    GetCursorPos( &start ); GetTempPathA( MAX_PATH, dir ); snprintf( man, MAX_PATH, "%stippending.manifest", dir );
    f = fopen( man, "w" ); fputs( "<assembly xmlns=\"urn:schemas-microsoft-com:asm.v1\" manifestVersion=\"1.0\"><dependency><dependentAssembly><assemblyIdentity type=\"win32\" "
        "name=\"Microsoft.Windows.Common-Controls\" version=\"6.0.0.0\" processorArchitecture=\"*\" publicKeyToken=\"6595b64144ccf1df\" language=\"*\"/></dependentAssembly></dependency></assembly>", f ); fclose( f );
    ctx.lpSource = man; h = CreateActCtxA( &ctx ); if (!ActivateActCtx( h, &cookie )) printf( "no version 6\n" );
    LoadLibraryA( "comctl32.dll" ); GetModuleFileNameA( GetModuleHandleA( "comctl32.dll" ), ver, MAX_PATH ); v = !!strstr( ver, "6.0" ); printf( "%s%s\n", ver, v ? "" : " (?)" );
    { INITCOMMONCONTROLSEX ic = { sizeof(ic), ICC_BAR_CLASSES }; ((BOOL (WINAPI *)( INITCOMMONCONTROLSEX * ))GetProcAddress( GetModuleHandleA( "comctl32.dll" ), "InitCommonControlsEx" ))( &ic ); }
    w = CreateWindowExA( WS_EX_NOACTIVATE | WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "static", "", WS_POPUP | WS_BORDER | SS_NOTIFY, start.x - 100, start.y - 100, 200, 200, 0, 0, 0, 0 );
    ShowWindow( w, SW_SHOWNOACTIVATE ); pump( 200 );
    for (i = 1; i <= 5; i++)
    {
        TTTOOLINFOA ti = { sizeof(ti) }; MSG m = { 0 }; int shown = 0; DWORD t0, at = 0;
        SetCursorPos( start.x, start.y );
        tip = CreateWindowExA( WS_EX_TOPMOST, TOOLTIPS_CLASSA, 0, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, 0, 0, 0, 0, w, 0, 0, 0 );
        ti.hwnd = w; ti.uId = 1; GetClientRect( w, &ti.rect ); ti.lpszText = (char *)"tooltip text"; SendMessageA( tip, TTM_ADDTOOLA, 0, (LPARAM)&ti );
        SendMessageA( tip, TTM_ACTIVATE, 1, 0 );
        m.hwnd = w; m.message = WM_MOUSEMOVE; SendMessageA( tip, TTM_RELAYEVENT, 0, (LPARAM)&m );
        SendMessageA( tip, TTM_SETDELAYTIME, TTDT_INITIAL, 500 );
        t0 = GetTickCount(); pump( i == 5 ? 1000 : 100 );
        if (i == 5) printf( "   before: %s\n", IsWindowVisible( tip ) ? "visible" : "hidden" );
        if (i == 2 || i >= 4) ShowWindow( tip, SW_HIDE );
        if (i >= 3) SetCursorPos( start.x, start.y + 60 );
        while (GetTickCount() - t0 < 2200) { pump( 20 ); if (!shown && IsWindowVisible( tip )) { shown = 1; at = GetTickCount() - t0; } }
        GetCursorPos( &pt ); printf( "%d %s: %s", i, names[i], shown ? "appears" : "stays hidden" ); if (shown) printf( " after %lu ms", at );
        printf( "%s\n", pt.x != start.x || pt.y != start.y + (i >= 3 ? 60 : 0) ? "  (the pointer was moved by someone else!)" : "" );
        DestroyWindow( tip );
    }
    SetCursorPos( start.x, start.y ); DeleteFileA( man ); return 0;
}
