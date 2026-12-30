// GPKitClt.dll 空壳替代品（仅结构兼容，无任何实际功能）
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
// 本文件不依赖任何 Windows SDK 头，可被 clang-cl 或 MSVC 直接编译。

typedef unsigned int   u32;
typedef void*          HANDLE;
typedef unsigned long  DWORD;
typedef int            BOOL;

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
BOOL STDCALL DllMain(HANDLE hInst, DWORD reason, void* reserved) {
    (void)hInst;
    (void)reason;
    (void)reserved;
    return 1;
}
