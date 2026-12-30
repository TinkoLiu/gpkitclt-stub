# GPKitClt.dll 空壳替代品

## 这是什么

一份**结构兼容、无任何实际功能**的 `GPKitClt.dll`，用来顶替原版。

## 原版事实（逆向结论）

| 项目            | 观测值                                                                                                        |
| --------------- | ------------------------------------------------------------------------------------------------------------- |
| 文件            | `GPKitClt.dll`，701800 字节                                                                                   |
| SHA-256         | `61c8f0fb…325e480c`                                                                                           |
| 架构            | PE32 / i386 (`Machine=0x14c`)                                                                                 |
| ImageBase       | `0x10000000`                                                                                                  |
| 节表            | `.text .rdata .data .rsrc .data0 .data1 .data2 .reloc`                                                        |
| `SizeOfRawData` | 前 5 节全为 **0**，`PointerToRawData` 前 4 节同指 `0x1000`、后 3 节同指 `0x2000`（互相重叠，非法）            |
| 入口点          | RVA `0x1a6f72`，落在 `.data2`                                                                                 |
| 入口字节        | `68 aa32505c e8 5b0a0000 9c 9c 60 …`（VMProtect 3.x 典型头）                                                  |
| 主体熵          | 7.75–7.85 bits/byte（整段加密）                                                                               |
| 导出目录        | 只有 `{0x10f0, 0x1020}` 一个地址数组，`Name/Base/NumberOfFunctions/AddressOfNames/AddressOfNameOrdinals` 全空 |
| 导出符号        | **仅 2 个，全部无名（按序号调用）**：序号 1 = RVA `0x10f0`，序号 2 = RVA `0x1020`                             |

因为导出目录被破坏，按 RVA 定位过去取到的不是代码（落在 `.rdata`/`.rsrc` 的元数据上）。
所以**无法从这份文件里直接读回原始函数体**；替代品只保证导出序号与调用形态一致。

## 替代品的实现

导出顺序与形态参照同代 GPK 客户端的 stub 惯例（FantasyTale 项目的 `gpk_stub.dll`）：

```
序号 1  _gp_create@8    2 个参数，返回对象指针     ← 对应 GPKStart(url, gameCode)
序号 2  _gp_release@0   0 个参数，返回 0          ← 对应 Release()
```

返回的对象是：

```
对象            [0] = 指向方法表的指针
方法表 [0..2]   accept(self, a, b) -> 1
方法表 [3]      stop(self)         -> 0
```

`.def`：

```
LIBRARY GPKitClt
EXPORTS
    gp_create  @1 NONAME
    gp_release @2 NONAME
```

## 实测结果

用 32 位宿主 `tester.exe`（`LoadLibraryA` + `GetProcAddress(h, (LPCSTR)序号)`）实跑：

```
LoadLibraryA("GPKitClt.dll") = 0x718E0000
GetProcAddress(#1) = 0x718E1000
GetProcAddress(#2) = 0x718E1010
create(url,code) -> 0x718E4000
vtable @ 0x718E2000
accept0() = 0x00000001
accept1() = 0x00000001
accept2() = 0x00000001
stop()     = 0x00000000
release()  = 0x00000000
OK
```

## 文件清单

| 文件                      | 说明                              |
| ------------------------- | --------------------------------- |
| `GPKitClt.dll`            | 成品，4096 字节，32 位            |
| `gpkitclt_stub.cpp`       | 源码（不依赖任何 Windows SDK 头） |
| `gpkitclt_stub.def`       | 导出定义                          |
| `tester.c` / `tester.exe` | 32 位加载测试宿主                 |
| `kernel32.def`            | 给测试宿主生成导入库用            |

## 已知限制

- 只保证**加载与调用不崩**，不实现任何 GPK 功能：不校验、不加密、不回连服务器。
- 序号 1 的参数个数按 `@8`（2 个 4 字节参数）推定，与原版是否完全一致**未能从二进制中证实**（原版函数体在壳里）。
  如果实际调用方式不同（例如按名调用 `GPKStart`），需要在 `.def` 里改成带名字导出。
- 原版是 C++ 导出，函数名可能经过修饰；本替代品用 `NONAME` 序号导出，覆盖按序号取的情况。

## 额外补充

巨星主程序硬编码检查 `gpk\Sddyn02.dll` 的文件尺寸是否为 `241664` 字节，记得造一个空的放进去，`gpk` 目录下其它文件均可删除。
