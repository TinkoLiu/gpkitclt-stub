// 32 位测试宿主：用 LoadLibrary + GetProcAddress(MAKEINTRESOURCE(n)) 按序号加载，
// 与 GPK 客户端实际调用方式一致。
typedef void*        HMODULE;
typedef unsigned int u32;
typedef void*        LPVOID;
typedef const char*  LPCSTR;

__declspec(dllimport) HMODULE __stdcall LoadLibraryA(LPCSTR);
__declspec(dllimport) void*   __stdcall GetProcAddress(HMODULE, LPCSTR);
__declspec(dllimport) int     __stdcall FreeLibrary(HMODULE);

__declspec(dllimport) void*  __stdcall GetStdHandle(u32);
__declspec(dllimport) int    __stdcall WriteFile(void*, const void*, u32, u32*, void*);
__declspec(dllimport) void   __stdcall ExitProcess(u32);

static char buf[2048];
static int  n = 0;
static void put(const char* s) { while (*s) buf[n++] = *s++; }
static void puthex(unsigned int v) {
    static const char* h = "0123456789ABCDEF";
    char t[11]; int i;
    t[0]='0'; t[1]='x';
    for (i = 0; i < 8; i++) t[2+i] = h[(v >> ((7-i)*4)) & 0xF];
    t[10]=0;
    for (i=0;i<10;i++) buf[n++]=t[i];
}
static void flush(void) { u32 w = 0; WriteFile(GetStdHandle((u32)-11), buf, (u32)n, &w, 0); }

typedef void* (__stdcall *fnCreate)(void*, void*);
typedef int   (__stdcall *fnRelease)();
typedef int   (__stdcall *fnAccept)(void*, void*, void*);
typedef int   (__stdcall *fnStop)(void*);

int __stdcall DllMain(void* h, u32 r, void* p) { (void)h; (void)r; (void)p; return 1; }

void __stdcall mainCRTStartup(void) {
    HMODULE h = LoadLibraryA("GPKitClt.dll");
    put("LoadLibraryA(\"GPKitClt.dll\") = ");
    if (!h) { put("NULL (FAIL)\r\n"); flush(); ExitProcess(1); }
    puthex((unsigned int)(unsigned long long)h); put("\r\n");

    fnCreate  create  = (fnCreate)  GetProcAddress(h, (LPCSTR)1);
    fnRelease release = (fnRelease) GetProcAddress(h, (LPCSTR)2);
    put("GetProcAddress(#1) = "); puthex((unsigned int)(unsigned long long)create);  put("\r\n");
    put("GetProcAddress(#2) = "); puthex((unsigned int)(unsigned long long)release); put("\r\n");

    if (!create || !release) { put("ordinal lookup FAILED\r\n"); flush(); ExitProcess(2); }

    void* obj = create((void*)"http://127.0.0.1:8088", (void*)"GAME001");
    put("create(url,code) -> "); puthex((unsigned int)(unsigned long long)obj); put("\r\n");
    if (!obj) { put("object NULL\r\n"); flush(); ExitProcess(3); }

    void** vt = *(void***)obj;
    put("vtable @ "); puthex((unsigned int)(unsigned long long)vt); put("\r\n");
    int i;
    for (i = 0; i < 3; i++) {
        fnAccept f = (fnAccept)vt[i];
        put("accept"); puthex((unsigned int)i); put("() = ");
        puthex((unsigned int)f(obj, 0, 0)); put("\r\n");
    }
    fnStop st = (fnStop)vt[3];
    put("stop() = "); puthex((unsigned int)st(obj)); put("\r\n");
    put("release() = "); puthex((unsigned int)release()); put("\r\n");
    FreeLibrary(h);
    put("OK\r\n");
    flush();
    ExitProcess(0);
}
