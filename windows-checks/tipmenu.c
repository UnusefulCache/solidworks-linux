/* tipmenu.c: does a tooltip appear while a menu is open, if the pointer was on the tool for less than the delay before?
 * SOLIDWORKS' tree feeds its tooltip with invented mouse movements and never reports mouse buttons to it.
 * Shows a small window for about ten seconds and moves the mouse pointer into it (and back at the end). */
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>

static HWND window, tip;
static HMENU menu;
static char result[300];

static void add( const char *text ) { if (strlen( result ) + strlen( text ) + 2 < sizeof(result)) { strcat( result, " " ); strcat( result, text ); } }
static BOOL CALLBACK find_menu( HWND hwnd, LPARAM lp )
{
    char name[20]; DWORD pid;
    GetWindowThreadProcessId( hwnd, &pid );
    if (pid == GetCurrentProcessId() && IsWindowVisible( hwnd ) && GetClassNameA( hwnd, name, sizeof(name) ) && !strcmp( name, "#32768" )) { *(HWND *)lp = hwnd; return FALSE; }
    return TRUE;
}
static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    char text[100];
    if (msg == WM_TIMER)
    {
        HWND popup = 0, above; BOOL front = FALSE;
        KillTimer( hwnd, wp );
        EnumWindows( find_menu, (LPARAM)&popup );
        for (above = popup; above; above = GetWindow( above, GW_HWNDPREV )) if (above == tip) front = TRUE;
        sprintf( text, "tooltip %s, menu %s%s;", IsWindowVisible( tip ) ? "visible" : "hidden", popup ? "open" : "none",
                 popup && IsWindowVisible( tip ) ? front ? " (tooltip in front)" : " (menu in front)" : "" );
        add( text );
        if (wp == 2) EndMenu();
        return 0;
    }
    if (msg == WM_NOTIFY && ((NMHDR *)lp)->hwndFrom == tip)
    {
        if (((NMHDR *)lp)->code == TTN_SHOW) add( "[show]" );
        if (((NMHDR *)lp)->code == TTN_POP) add( "[pop]" );
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}
static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms; MSG msg;
    do { while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) { TranslateMessage( &msg ); DispatchMessageA( &msg ); } Sleep( 5 ); } while ((int)(end - GetTickCount()) > 0);
}
static void run( const char *name, DWORD style, int menu_dx, int menu_dy, BOOL with_menu, BOOL capture, UINT relay )
{
    TTTOOLINFOA tool = { sizeof(tool) }; MSG msg = { 0 }; POINT pt = { 60, 40 };

    result[0] = 0;
    SetCursorPos( 5, 5 ); pump( 100 );
    tip = CreateWindowExA( WS_EX_TOPMOST, TOOLTIPS_CLASSA, NULL, WS_POPUP | TTS_NOPREFIX | style, 0, 0, 0, 0, window, 0, 0, 0 );
    ClientToScreen( window, &pt ); SetCursorPos( pt.x, pt.y ); pump( 100 );
    tool.hwnd = window; tool.uId = 1; GetClientRect( window, &tool.rect ); tool.lpszText = (char *)"a tooltip with a long text";
    SendMessageA( tip, TTM_ADDTOOLA, 0, (LPARAM)&tool );
    SendMessageA( tip, TTM_ACTIVATE, 1, 0 );
    msg.hwnd = window; msg.message = WM_MOUSEMOVE;
    SendMessageA( tip, TTM_RELAYEVENT, 0, (LPARAM)&msg );
    if (relay) { pump( 50 ); msg.message = relay; SendMessageA( tip, TTM_RELAYEVENT, 0, (LPARAM)&msg ); }
    SetTimer( window, 1, 200, NULL );
    SetTimer( window, 2, 1200, NULL );
    if (capture) SetCapture( window );
    if (with_menu) TrackPopupMenu( menu, 0, pt.x + menu_dx, pt.y + menu_dy, 0, window, NULL );
    else pump( 1400 );
    if (capture) ReleaseCapture();
    printf( "%-46s%s\n", name, result );
    DestroyWindow( tip );
    pump( 50 );
}

int main(void)
{
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES | ICC_BAR_CLASSES }; WNDCLASSA cls = { 0 }; POINT old;

    setvbuf( stdout, NULL, _IONBF, 0 );
    InitCommonControlsEx( &icc );
    GetCursorPos( &old );
    cls.lpfnWndProc = proc; cls.lpszClassName = "tipmenu"; cls.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); cls.hCursor = LoadCursor( 0, IDC_ARROW ); RegisterClassA( &cls );
    window = CreateWindowExA( WS_EX_TOPMOST, "tipmenu", "tipmenu", WS_POPUP | WS_BORDER | WS_VISIBLE, 300, 300, 400, 300, 0, 0, 0, 0 );
    menu = CreatePopupMenu(); AppendMenuA( menu, 0, 1, "First entry" ); AppendMenuA( menu, 0, 2, "Second entry" );
    SetForegroundWindow( window ); pump( 200 );
    printf( "foreground %d\n", GetForegroundWindow() == window );
    run( "no menu", TTS_ALWAYSTIP, 0, 0, FALSE, FALSE, 0 );
    run( "menu beside the pointer", TTS_ALWAYSTIP, 5, 2, TRUE, FALSE, 0 );
    run( "menu beside the pointer, no TTS_ALWAYSTIP", 0, 5, 2, TRUE, FALSE, 0 );
    run( "menu under the pointer", TTS_ALWAYSTIP, -10, -10, TRUE, FALSE, 0 );
    run( "menu far away", TTS_ALWAYSTIP, 150, 100, TRUE, FALSE, 0 );
    run( "no menu, mouse captured", TTS_ALWAYSTIP, 0, 0, FALSE, TRUE, 0 );
    run( "no menu, button down reported", TTS_ALWAYSTIP, 0, 0, FALSE, FALSE, WM_RBUTTONDOWN );
    run( "menu beside the pointer, button down reported", TTS_ALWAYSTIP, 5, 2, TRUE, FALSE, WM_RBUTTONDOWN );
    DestroyWindow( window );
    SetCursorPos( old.x, old.y );
    printf( "done\n" );
    return 0;
}
