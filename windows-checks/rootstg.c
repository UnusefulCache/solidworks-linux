/* rootstg.c: which storages have IRootStorage, and what SwitchToFile does. Prints a table; run it on Windows and with Wine. */
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <objbase.h>
#include <stdio.h>

static WCHAR dir[MAX_PATH];
static const WCHAR *path( const WCHAR *name )
{
    static WCHAR buf[8][MAX_PATH]; static int n; WCHAR *p = buf[n++ % 8];
    lstrcpyW( p, dir ); lstrcatW( p, name ); return p;
}
static const char *stgname( IStorage *stg )
{
    static char out[600]; STATSTG st; HRESULT hr; const WCHAR *p;
    memset( &st, 0, sizeof(st) );
    hr = IStorage_Stat( stg, &st, STATFLAG_DEFAULT );
    if (hr) { sprintf( out, "Stat %08lx", hr ); return out; }
    if (!st.pwcsName) return "no name";
    p = wcsrchr( st.pwcsName, '\\' );
    sprintf( out, "%s%ls mode %lx", p ? "...\\" : "", p ? p + 1 : st.pwcsName, st.grfMode );
    if (p && !wcsncmp( p + 1, L"rst", 3 )) ; else if (p) sprintf( out, "(other file) mode %lx", st.grfMode );
    CoTaskMemFree( st.pwcsName );
    return out;
}
static void root( const char *what, IStorage *stg )
{
    IRootStorage *r = NULL; IStorage *s = NULL; IUnknown *u1 = NULL, *u2 = NULL; HRESULT hr;
    if (!stg) { printf( "%-34s no storage\n", what ); return; }
    hr = IStorage_QueryInterface( stg, &IID_IRootStorage, (void **)&r );
    printf( "%-34s IRootStorage %08lx, %s", what, hr, stgname( stg ) );
    if (r)
    {
        IRootStorage_QueryInterface( r, &IID_IStorage, (void **)&s );
        IRootStorage_QueryInterface( r, &IID_IUnknown, (void **)&u1 );
        IStorage_QueryInterface( stg, &IID_IUnknown, (void **)&u2 );
        printf( ", same object %d %d", s == stg, u1 == u2 );
        if (s) IStorage_Release( s );
        if (u1) IUnknown_Release( u1 );
        if (u2) IUnknown_Release( u2 );
        IRootStorage_Release( r );
    }
    printf( "\n" );
}
static void put( IStorage *stg, const WCHAR *name, const char *text )
{
    IStream *stm; HRESULT hr; ULONG n;
    hr = IStorage_CreateStream( stg, name, STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, 0, &stm );
    if (hr) { printf( "    CreateStream %ls %08lx\n", name, hr ); return; }
    IStream_Write( stm, text, strlen( text ), &n );
    IStream_Release( stm );
}
static void list( IStorage *stg )
{
    IEnumSTATSTG *e; STATSTG st; ULONG n;
    if (IStorage_EnumElements( stg, 0, NULL, 0, &e )) { printf( "can't list" ); return; }
    while (IEnumSTATSTG_Next( e, 1, &st, &n ) == S_OK)
    {
        IStream *stm; char buf[40] = ""; ULONG got = 0;
        printf( " %ls", st.pwcsName );
        if (st.type == STGTY_STREAM && !IStorage_OpenStream( stg, st.pwcsName, NULL, STGM_READ | STGM_SHARE_EXCLUSIVE, 0, &stm ))
        {
            IStream_Read( stm, buf, sizeof(buf) - 1, &got ); buf[got] = 0;
            printf( "=%s", buf ); IStream_Release( stm );
        }
        CoTaskMemFree( st.pwcsName );
    }
    IEnumSTATSTG_Release( e );
}
/* what a file holds, read through a copy so that sharing doesn't matter */
static void content( const WCHAR *name )
{
    IStorage *stg; HRESULT hr; BOOL copied; HANDLE h;
    printf( "    %ls:", name );
    if (GetFileAttributesW( path( name ) ) == INVALID_FILE_ATTRIBUTES) { printf( " doesn't exist\n" ); return; }
    h = CreateFileW( path( name ), GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, 0 );
    printf( h == INVALID_HANDLE_VALUE ? " in use (%lu)," : " free,", GetLastError() );
    if (h != INVALID_HANDLE_VALUE) CloseHandle( h );
    copied = CopyFileW( path( name ), path( L"rstcopy.tmp" ), FALSE );
    if (!copied) { printf( " can't be copied (%lu)\n", GetLastError() ); return; }
    hr = StgOpenStorage( path( L"rstcopy.tmp" ), NULL, STGM_READ | STGM_SHARE_DENY_WRITE, NULL, 0, &stg );
    if (hr) printf( " open %08lx", hr );
    else { list( stg ); IStorage_Release( stg ); }
    printf( "\n" );
    DeleteFileW( path( L"rstcopy.tmp" ) );
}
static void clean(void)
{
    static const WCHAR *names[] = { L"rsta.stg", L"rstb.stg", L"rstc.stg", L"rstcopy.tmp" };
    int i; for (i = 0; i < 4; i++) DeleteFileW( path( names[i] ) );
}
static void make( const WCHAR *name )
{
    IStorage *stg = NULL, *sub = NULL;
    StgCreateDocfile( path( name ), STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, &stg );
    put( stg, L"one", "old" );
    IStorage_CreateStorage( stg, L"sub", STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, 0, &sub );
    put( sub, L"inner", "old" );
    IStorage_Release( sub ); IStorage_Release( stg );
}
/* open rsta.stg with mode, change it, switch to a new file, change it again, commit, release */
static void sw( const char *what, DWORD mode, const WCHAR *target, BOOL target_exists, BOOL open_sub, BOOL commit_first )
{
    IStorage *stg = NULL, *sub = NULL; IRootStorage *r = NULL; HRESULT hr; IStream *stm = NULL; ULONG n; char buf[10] = "";
    BOOL rw = (mode & 3) != STGM_READ;

    clean(); make( L"rsta.stg" );
    if (target_exists) make( L"rstb.stg" );
    printf( "\n%s\n", what );
    hr = StgOpenStorage( path( L"rsta.stg" ), NULL, mode, NULL, 0, &stg );
    if (hr) { printf( "    open %08lx\n", hr ); return; }
    if (rw) put( stg, L"two", "before" );
    if (commit_first) IStorage_Commit( stg, 0 );
    if (open_sub)
    {
        hr = IStorage_OpenStorage( stg, L"sub", NULL, (mode & STGM_TRANSACTED) | (rw ? STGM_READWRITE : STGM_READ) | STGM_SHARE_EXCLUSIVE, NULL, 0, &sub );
        if (hr) printf( "    open sub %08lx\n", hr );
        hr = IStorage_OpenStream( stg, L"one", NULL, (rw ? STGM_READWRITE : STGM_READ) | STGM_SHARE_EXCLUSIVE, 0, &stm );
        if (hr) printf( "    open one %08lx\n", hr );
    }
    hr = IStorage_QueryInterface( stg, &IID_IRootStorage, (void **)&r );
    if (hr) { printf( "    IRootStorage %08lx\n", hr ); goto done; }
    hr = IRootStorage_SwitchToFile( r, target ? (WCHAR *)path( target ) : NULL );
    printf( "    SwitchToFile %08lx, now %s\n", hr, stgname( stg ) );
    IRootStorage_Release( r );
    content( L"rsta.stg" ); content( L"rstb.stg" );
    if (stm)
    {
        hr = IStream_Read( stm, buf, 3, &n ); printf( "    open stream still works: %08lx \"%s\"\n", hr, buf );
        if (rw) { hr = IStream_Write( stm, "er", 2, &n ); printf( "    writing to it %08lx\n", hr ); }
        IStream_Release( stm );
    }
    if (sub)
    {
        if (rw) put( sub, L"inner", "new" );
        hr = IStorage_Commit( sub, 0 ); printf( "    Commit of sub %08lx\n", hr ); IStorage_Release( sub );
    }
    if (rw) put( stg, L"three", "after" );
    hr = IStorage_Commit( stg, 0 );
    printf( "    Commit %08lx\n", hr );
    content( L"rsta.stg" ); content( L"rstb.stg" );
done:
    n = IStorage_Release( stg );
    printf( "    Release %lu\n", n );
    content( L"rsta.stg" ); content( L"rstb.stg" );
}

int main(void)
{
    IStorage *stg, *sub; ILockBytes *lb; HRESULT hr; IRootStorage *r;

    setvbuf( stdout, NULL, _IONBF, 0 );
    CoInitialize( NULL );
    GetTempPathW( MAX_PATH, dir );
    clean(); make( L"rsta.stg" );

    stg = NULL; StgOpenStorage( path( L"rsta.stg" ), NULL, STGM_READWRITE | STGM_SHARE_EXCLUSIVE, NULL, 0, &stg );
    root( "direct, read and write", stg );
    sub = NULL; IStorage_OpenStorage( stg, L"sub", NULL, STGM_READWRITE | STGM_SHARE_EXCLUSIVE, NULL, 0, &sub );
    root( "  its inner storage", sub ); IStorage_Release( sub ); IStorage_Release( stg );
    stg = NULL; StgOpenStorage( path( L"rsta.stg" ), NULL, STGM_TRANSACTED | STGM_READWRITE | STGM_SHARE_DENY_WRITE, NULL, 0, &stg );
    root( "transacted, deny write", stg );
    sub = NULL; IStorage_OpenStorage( stg, L"sub", NULL, STGM_TRANSACTED | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, NULL, 0, &sub );
    root( "  its inner storage, transacted", sub ); IStorage_Release( sub ); IStorage_Release( stg );
    stg = NULL; StgOpenStorage( path( L"rsta.stg" ), NULL, STGM_TRANSACTED | STGM_READWRITE | STGM_SHARE_DENY_NONE, NULL, 0, &stg );
    root( "transacted, deny none", stg ); if (stg) IStorage_Release( stg );
    stg = NULL; StgOpenStorage( path( L"rsta.stg" ), NULL, STGM_READ | STGM_SHARE_DENY_WRITE, NULL, 0, &stg );
    root( "direct, read only", stg ); if (stg) IStorage_Release( stg );
    stg = NULL; StgCreateDocfile( NULL, STGM_READWRITE | STGM_SHARE_EXCLUSIVE | STGM_DELETEONRELEASE, 0, &stg );
    root( "temporary file", stg ); if (stg) IStorage_Release( stg );
    stg = NULL; StgCreateDocfile( path( L"rstc.stg" ), STGM_SIMPLE | STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, &stg );
    root( "simple mode", stg ); if (stg) IStorage_Release( stg );
    stg = NULL; StgOpenStorage( path( L"rsta.stg" ), NULL, STGM_DIRECT_SWMR | STGM_READWRITE | STGM_SHARE_DENY_WRITE, NULL, 0, &stg );
    root( "single writer, many readers", stg ); if (stg) IStorage_Release( stg );
    stg = NULL; CreateILockBytesOnHGlobal( NULL, TRUE, &lb );
    StgCreateDocfileOnILockBytes( lb, STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, &stg );
    root( "in memory", stg );
    if (stg && !IStorage_QueryInterface( stg, &IID_IRootStorage, (void **)&r ))
    {
        put( stg, L"mem", "x" );
        hr = IRootStorage_SwitchToFile( r, (WCHAR *)path( L"rstb.stg" ) );
        printf( "    SwitchToFile %08lx, now %s\n", hr, stgname( stg ) );
        content( L"rstb.stg" ); IRootStorage_Release( r );
    }
    if (stg) IStorage_Release( stg );
    ILockBytes_Release( lb );

    sw( "transacted, exclusive", STGM_TRANSACTED | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, L"rstb.stg", FALSE, FALSE, FALSE );
    sw( "transacted, exclusive, committed before", STGM_TRANSACTED | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, L"rstb.stg", FALSE, FALSE, TRUE );
    sw( "transacted, deny write", STGM_TRANSACTED | STGM_READWRITE | STGM_SHARE_DENY_WRITE, L"rstb.stg", FALSE, FALSE, FALSE );
    sw( "transacted, deny none", STGM_TRANSACTED | STGM_READWRITE | STGM_SHARE_DENY_NONE, L"rstb.stg", FALSE, FALSE, FALSE );
    sw( "transacted, with open parts", STGM_TRANSACTED | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, L"rstb.stg", FALSE, TRUE, FALSE );
    sw( "transacted, target exists", STGM_TRANSACTED | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, L"rstb.stg", TRUE, FALSE, FALSE );
    sw( "transacted, target is the same file", STGM_TRANSACTED | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, L"rsta.stg", FALSE, FALSE, FALSE );
    sw( "transacted, target in a missing folder", STGM_TRANSACTED | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, L"rstnone\\rstb.stg", FALSE, FALSE, FALSE );
    sw( "transacted, no name", STGM_TRANSACTED | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, NULL, FALSE, FALSE, FALSE );
    sw( "transacted, read only", STGM_TRANSACTED | STGM_READ | STGM_SHARE_DENY_WRITE, L"rstb.stg", FALSE, FALSE, FALSE );
    sw( "direct, exclusive", STGM_READWRITE | STGM_SHARE_EXCLUSIVE, L"rstb.stg", FALSE, FALSE, FALSE );
    sw( "direct, with open parts", STGM_READWRITE | STGM_SHARE_EXCLUSIVE, L"rstb.stg", FALSE, TRUE, FALSE );
    sw( "direct, target exists", STGM_READWRITE | STGM_SHARE_EXCLUSIVE, L"rstb.stg", TRUE, FALSE, FALSE );
    sw( "direct, read only", STGM_READ | STGM_SHARE_DENY_WRITE, L"rstb.stg", FALSE, FALSE, FALSE );
    clean();
    CoUninitialize();
    printf( "\ndone\n" );
    return 0;
}
