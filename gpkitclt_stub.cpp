// GPKitClt.dll 兼容空壳 + SuperStar 文件读取等待优化
//
// 原 GPKitClt.dll 为 VMProtect 保护的 32 位 DLL，导出表只剩一个裸地址数组，
// 仅有 2 个无名（按序号）导出：
//   序号 1  ->  RVA 0x10f0   工厂/创建函数
//   序号 2  ->  RVA 0x1020   释放函数
// 参照同行（FantasyTale）的 stub 形态：
//   序号 1 = _gp_create@8   (2 个参数，返回对象指针)
//   序号 2 = _gp_release@0  (0 个参数)
// 返回对象带 4 个虚方法：接受客户端上下文 / 接受客户端上下文 / 接受客户端上下文 / 停止。
//
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define STDCALL __stdcall

// ---------------------------------------------------------------- 回调类型
typedef void (STDCALL *fnSendToSvr)(void* object, unsigned char* data, unsigned long len);

// ---------------------------------------------------------------- 假对象
// 原对象是 C++ 多态对象；用函数指针表还原同样的内存布局：
//   [0]        = 指向 vtable 的指针
//   [4]        = 目标对象的虚方法槽位（4 项）
struct GpkStubMethods {
    int (STDCALL *accept)(void* self, void* a, void* b);
    int (STDCALL *accept2)(void* self, void* a, void* b);
    int (STDCALL *accept3)(void* self, void* a, void* b);
    int (STDCALL *stop)(void* self);
};

struct GpkStubClient {
    const GpkStubMethods* methods;
};

static int STDCALL stub_accept(void* self, void* a, void* b) { (void)self; (void)a; (void)b; return 1; }
static int STDCALL stub_accept2(void* self, void* a, void* b) { (void)self; (void)a; (void)b; return 1; }
static int STDCALL stub_accept3(void* self, void* a, void* b) { (void)self; (void)a; (void)b; return 1; }
static int STDCALL stub_stop(void* self) { (void)self; return 0; }

static const GpkStubMethods g_methods = {
    stub_accept,
    stub_accept2,
    stub_accept3,
    stub_stop
};

static GpkStubClient g_client = { &g_methods };

// ---------------------------------------------------------------- 导出 1 / 2
// 序号 1：相当于 GPKStart(UpdateServerURL, GameCode) —— 2 个参数，返回对象指针。
extern "C" void* STDCALL gp_create(void* updateServerUrl, void* gameCode) {
    (void)updateServerUrl;
    (void)gameCode;
    return &g_client;
}

// 序号 2：相当于 Release() —— 无参数，返回 0。
extern "C" int STDCALL gp_release(void) {
    return 0;
}

// ---------------------------------------------------------------- DllMain
static void tuneFilePolling() {
    auto base = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    if (base != reinterpret_cast<BYTE*>(0x400000)) return;
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto pe = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (pe->FileHeader.TimeDateStamp != 0x4e5d9402 || pe->OptionalHeader.SizeOfImage != 0xb93000) return;

    // SuperStar.exe DD18463F: check all three instructions before changing any delay.
    BYTE* wait = base + 0x275c1a;
    BYTE* idle = base + 0x2763b1;
    BYTE* read = base + 0x27655a;
    if (wait[0] != 0x6a || wait[1] != 5 || idle[0] != 0xb3 || idle[1] != 10 ||
        read[0] != 0xb3 || read[1] != 5) return;

    const SIZE_T size = read + 2 - wait;
    DWORD old;
    if (!VirtualProtect(wait, size, PAGE_EXECUTE_READWRITE, &old)) return;
    wait[1] = idle[1] = 1;
    // Check completion immediately once; unfinished I/O still uses the original retry delay.
    read[1] = 0;
    VirtualProtect(wait, size, old, &old);
    FlushInstructionCache(GetCurrentProcess(), wait, size);
}

extern "C" BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) tuneFilePolling();
    return TRUE;
}
