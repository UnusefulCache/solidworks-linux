/* fmload PATH-OF-FM20.DLL: loads this copy of the forms library (nothing is registered), puts a label, a button and a
   check box into a frame in memory, sets colours and prints them.
   x86_64-w64-mingw32-gcc -O1 -o fmload.exe fmload.c -lole32 -loleaut32 -luuid -lversion */
#define COBJMACROS
#include <windows.h>
#include <oleauto.h>
#include <stdio.h>
static const CLSID CLSID_Frame20 = {0x6e182020,0xf460,0x11ce,{0x9b,0xcd,0x00,0xaa,0x00,0x60,0x8e,0x01}};

static HRESULT invoke( IDispatch *d, const WCHAR *name, WORD flags, VARIANT *res, int n, VARIANT *args )
{
    DISPID id, put = DISPID_PROPERTYPUT; DISPPARAMS p = { args, NULL, n, 0 }; HRESULT hr;
    hr = IDispatch_GetIDsOfNames( d, &IID_NULL, (WCHAR **)&name, 1, LOCALE_USER_DEFAULT, &id );
    if (hr) return hr;
    if (flags == DISPATCH_PROPERTYPUT) { p.rgdispidNamedArgs = &put; p.cNamedArgs = 1; }
    return IDispatch_Invoke( d, id, &IID_NULL, LOCALE_USER_DEFAULT, flags, &p, res, NULL, NULL );
}
static ULONG get( IDispatch *d, const WCHAR *name )
{
    VARIANT v; VariantInit( &v );
    return invoke( d, name, DISPATCH_PROPERTYGET, &v, 0, NULL ) ? 0xdeadbeef : V_UI4( &v );
}
static HRESULT put( IDispatch *d, const WCHAR *name, LONG value )
{
    VARIANT v; V_VT( &v ) = VT_I4; V_I4( &v ) = value;
    return invoke( d, name, DISPATCH_PROPERTYPUT, NULL, 1, &v );
}
int main( int argc, char **argv )
{
    HRESULT (WINAPI *get_class)( REFCLSID, REFIID, void ** ); IClassFactory *cf; IDispatch *frame, *ctls, *c; VARIANT v, a[3];
    static const WCHAR *names[] = { L"Forms.Label.1", L"Forms.CommandButton.1", L"Forms.CheckBox.1" };
    char path[MAX_PATH], buf[4096]; VS_FIXEDFILEINFO *info; UINT len, i; HRESULT hr; HMODULE mod;

    setvbuf( stdout, NULL, _IONBF, 0 );
    if (argc < 2) return 1;
    CoInitialize( NULL );
    if (!(mod = LoadLibraryA( argv[1] ))) { printf( "not loaded: %lu\n", GetLastError() ); return 1; }
    GetModuleFileNameA( mod, path, sizeof(path) );
    if (GetFileVersionInfoA( path, 0, sizeof(buf), buf ) && VerQueryValueA( buf, "\\", (void **)&info, &len ))
        printf( "%s version %u.%u.%u.%u\n", path, HIWORD(info->dwFileVersionMS), LOWORD(info->dwFileVersionMS), HIWORD(info->dwFileVersionLS), LOWORD(info->dwFileVersionLS) );
    get_class = (void *)GetProcAddress( mod, "DllGetClassObject" );
    hr = get_class( &CLSID_Frame20, &IID_IClassFactory, (void **)&cf ); printf( "class %lx\n", hr ); if (hr) return 1;
    hr = IClassFactory_CreateInstance( cf, NULL, &IID_IDispatch, (void **)&frame ); printf( "frame %lx\n", hr ); if (hr) return 1;
    hr = invoke( frame, L"Controls", DISPATCH_PROPERTYGET, &v, 0, NULL ); printf( "controls %lx\n", hr ); if (hr) return 1;
    ctls = V_DISPATCH( &v );
    for (i = 0; i < 3; i++)
    {
        WCHAR name[8]; wsprintfW( name, L"c%u", i );
        V_VT( &a[2] ) = VT_BSTR; V_BSTR( &a[2] ) = SysAllocString( names[i] );
        V_VT( &a[1] ) = VT_BSTR; V_BSTR( &a[1] ) = SysAllocString( name );
        V_VT( &a[0] ) = VT_BOOL; V_BOOL( &a[0] ) = VARIANT_TRUE;
        VariantInit( &v ); hr = invoke( ctls, L"Add", DISPATCH_METHOD, &v, 3, a );
        printf( "%ls: added %lx", names[i], hr ); if (hr) { printf( "\n" ); continue; }
        c = V_DISPATCH( &v );
        printf( " fore %lx back %lx", get( c, L"ForeColor" ), get( c, L"BackColor" ) );
        hr = put( c, L"ForeColor", 0xff ); printf( " | set %lx", hr ); hr = put( c, L"BackColor", 0xffff ); printf( " %lx", hr );
        printf( " -> fore %lx back %lx\n", get( c, L"ForeColor" ), get( c, L"BackColor" ) );
    }
    printf( "forms libraries loaded: %s%s\n", path, GetModuleHandleA( "riched20.dll" ) ? ", riched20" : "" );
    return 0;
}
