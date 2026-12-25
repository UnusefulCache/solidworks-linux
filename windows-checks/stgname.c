/* stgname: which name does IStorage::Stat give for the root and for inner storages of a compound file?
 * Writes one small file stgname.tmp into the current folder and deletes it at the end.
 * Build: x86_64-w64-mingw32-gcc -O2 -Wall -o stgname.exe stgname.c -lole32 -luuid */
#define COBJMACROS
#include <windows.h>
#include <ole2.h>
#include <stdio.h>

static void name(const char *what, IStorage *stg)
{
    STATSTG st; HRESULT hr = stg ? IStorage_Stat(stg, &st, STATFLAG_DEFAULT) : 0;
    if (!stg) { printf("  %-34s not opened\n", what); return; }
    printf("  %-34s %08lx type %lu mode %08lx \"%ls\"\n", what, hr, hr ? 0 : st.type, hr ? 0 : st.grfMode, hr || !st.pwcsName ? L"(null)" : st.pwcsName);
    if (!hr) CoTaskMemFree(st.pwcsName);
}
static void stream(const char *what, IStorage *stg)
{
    IStream *stm = NULL; STATSTG st; HRESULT hr;
    if (IStorage_OpenStream(stg, L"data", NULL, STGM_READ | STGM_SHARE_EXCLUSIVE, 0, &stm)) return;
    hr = IStream_Stat(stm, &st, STATFLAG_DEFAULT);
    printf("  %-34s %08lx type %lu \"%ls\"\n", what, hr, st.type, st.pwcsName ? st.pwcsName : L"(null)");
    CoTaskMemFree(st.pwcsName); IStream_Release(stm);
}
static void look(const char *title, DWORD root_mode, DWORD sub_mode)
{
    IStorage *root = NULL, *apc = NULL, *deep = NULL; HRESULT hr;
    hr = StgOpenStorage(L"stgname.tmp", NULL, root_mode, NULL, 0, &root);
    printf("%s: root mode %lx, inner mode %lx, opened %08lx\n", title, root_mode, sub_mode, hr);
    if (hr) return;
    name("root", root);
    hr = IStorage_OpenStorage(root, L"apc", NULL, sub_mode, NULL, 0, &apc); if (hr) printf("  inner: %08lx\n", hr);
    name("inner storage apc", apc);
    if (apc)
    {
        IPersistFile *pf; IUnknown *unk;
        stream("stream in apc", apc);
        hr = IStorage_OpenStorage(apc, L"deep", NULL, sub_mode, NULL, 0, &deep); if (hr) printf("  deep: %08lx\n", hr);
        name("storage deep in apc", deep);
        IStorage_Release(root); root = NULL;
        name("apc, root released", apc);
        hr = IStorage_QueryInterface(apc, &IID_IPersistFile, (void **)&pf); printf("  apc has IPersistFile: %08lx\n", hr); if (!hr) IPersistFile_Release(pf);
        hr = IStorage_QueryInterface(apc, &IID_IRootStorage, (void **)&unk); printf("  apc has IRootStorage: %08lx\n", hr); if (!hr) IUnknown_Release(unk);
    }
    if (deep) IStorage_Release(deep);
    if (apc) IStorage_Release(apc);
    if (root) IStorage_Release(root);
}
int main(void)
{
    IStorage *root, *apc, *deep; IStream *stm; HRESULT hr;
    CoInitialize(NULL);
    hr = StgCreateDocfile(L"stgname.tmp", STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE | STGM_TRANSACTED, 0, &root);
    printf("created %08lx\n", hr); if (hr) return 1;
    IStorage_CreateStorage(root, L"apc", STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, 0, &apc);
    IStorage_CreateStorage(apc, L"deep", STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, 0, &deep);
    IStorage_CreateStream(apc, L"data", STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, 0, &stm); IStream_Write(stm, "abc", 3, NULL); IStream_Release(stm);
    name("new root", root); name("new inner storage apc", apc); name("new storage deep in apc", deep);
    IStorage_Release(deep); IStorage_Commit(apc, 0); IStorage_Release(apc); IStorage_Commit(root, 0); IStorage_Release(root);
    look("as SOLIDWORKS opens a macro", 0x10022, 0x10012);
    look("direct", STGM_READWRITE | STGM_SHARE_EXCLUSIVE, STGM_READWRITE | STGM_SHARE_EXCLUSIVE);
    look("read only", STGM_READ | STGM_SHARE_DENY_WRITE, STGM_READ | STGM_SHARE_EXCLUSIVE);
    look("read only, transacted", STGM_READ | STGM_SHARE_DENY_NONE | STGM_TRANSACTED, STGM_READ | STGM_SHARE_EXCLUSIVE);
    DeleteFileW(L"stgname.tmp");
    return 0;
}
