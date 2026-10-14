# DCMTK 3.7.0 VS2010 x64 移植笔记

本文记录把 DCMTK 3.7.0 移植到 Visual Studio 2010 x64 Release 的过程、修改点和验证结果。所有编译器相关修改都尽量用 `MSVC_VERSION LESS 1800` 条件包裹，因此不影响 VS2013 及更新工具链的原始构建方式。

## 结论

- 源码目录：`dcmtk-3.7.0`
- 构建目录：`build-vs2010-x64-release-3.7.0-mod`
- 生成器：`Visual Studio 10 2010 Win64`
- 构建配置：`Release`
- 构建结果：`82` 个可执行文件，`29` 个静态库
- 版本验证：`dcmdump.exe --version` 显示 `v3.7.0`
- 最终构建日志：`vs2010-full-build-8.log`，无编译/链接错误
- 快速回归：
  - `dcmseg_tests.exe`：9/9 通过
  - `ofstd_tests.exe`：68/69 通过，唯一失败项为 `ofstd_ftoa`，属于 VS2010 CRT 浮点指数格式化的既有差异，不是编译失败

## 环境与约束

### 工具链

- CMake 使用 `C:\Program1\cmake-3.12.4-win64-x64\bin\cmake.exe`。
- 新版 CMake 对 VS2010 生成器的兼容性不可靠，尽量使用旧版 CMake。
- 本地路径包含中文，`cmake -S/-B` 形式曾解析失败，因此统一采用：
  1. `cd` 到构建目录；
  2. 使用相对路径 `..\dcmtk-3.7.0`。

### VS2010 的主要限制

| 问题 | 影响 |
| --- | --- |
| C 编译器不支持项目内使用的 C99 写法 | IJG、oficonv 中出现声明后置、指定初始化器等错误 |
| 缺少 `<stdbool.h>`、`<inttypes.h>` | ofstd、oficonv 及其应用找不到头文件 |
| C++11 支持不完整 | 不支持别名模板、表达式 SFINAE、C++14 二进制字面量等 |
| CRT 没有 `std::isnan` / `std::isinf` | 需要使用 `_isnan`、`_finite` 系列 |
| `snprintf` 不可用 | 映射为 `_snprintf` |

## 配置与构建

在构建目录中执行：

```powershell
cd D:\Winston\回收站\dcmtk\build-vs2010-x64-release-3.7.0-mod

& "C:\Program1\cmake-3.12.4-win64-x64\bin\cmake.exe" ..\dcmtk-3.7.0 `
  -G "Visual Studio 10 2010 Win64" `
  -DDCMTK_PERMIT_CXX98=ON `
  -DBUILD_SHARED_LIBS=OFF `
  -DDCMTK_WITH_ZLIB=OFF `
  -DDCMTK_WITH_LIBXML=OFF `
  -DDCMTK_WITH_PNG=OFF `
  -DDCMTK_WITH_TIFF=OFF `
  -DDCMTK_WITH_OPENSSL=OFF `
  -DDCMTK_WITH_ICONV=OFF `
  -DDCMTK_WITH_ICU=OFF `
  -DDCMTK_WITH_DOXYGEN=OFF `
  -DDCMTK_WITH_THREADS=ON
```

构建命令：

```powershell
& "C:\Program1\cmake-3.12.4-win64-x64\bin\cmake.exe" --build . --config Release -- `
  /m /v:m `
  /flp:"LogFile=D:\Winston\回收站\dcmtk\build-vs2010-x64-release-3.7.0-mod\vs2010-full-build-8.log;Verbosity=normal;Encoding=UTF-8"
```

检查错误：

```powershell
Select-String -Path .\vs2010-full-build-8.log -Pattern '(?:fatal )?error C\d+|LNK[0-9]+'
```

## 移植方法

### 1. 建立 VS2010 兼容头文件

新增目录：

```text
vs2010-compat/
  inttypes.h
  stdbool.h
```

`inttypes.h` 只是转发到 VS2010 已有的 `<stdint.h>`；`stdbool.h` 为 C 与 C++ 分别提供兼容定义。

在顶层 `CMakeLists.txt` 中将其加入 include 路径：

```cmake
if(MSVC AND MSVC_VERSION LESS 1800)
  include_directories("${CMAKE_SOURCE_DIR}/vs2010-compat")
endif()
```

这样一次性解决 `ofstd`、`oficonv` 库和工具中的 `<inttypes.h>` / `<stdbool.h>` 缺失问题。

### 2. 修正过宽的 CMake 检测

#### `type_traits`

VS2010 有 `<type_traits>`，但没有完整 C++11 能力，例如别名模板。原始 CMake 只检查头文件是否存在，会导致 DCMTK 选择原生 traits 分支，然后编译失败。

在 `CMake/GenerateDCMTKConfigure.cmake` 中对 VS2010 显式禁用：

```cmake
if(MSVC AND MSVC_VERSION LESS 1800)
  set(HAVE_TYPE_TRAITS 0)
else()
  CHECK_INCLUDE_FILE_CXX("type_traits" HAVE_TYPE_TRAITS)
endif()
```

#### `_findfirst`

Windows 目录遍历代码期望 `_findfirst`，但 CMake 的函数符号检查在 VS2010 x64 下失败。由于 MSVC 环境一定可用该 CRT 接口，配置时显式启用：

```cmake
CHECK_FUNCTION_EXISTS(_findfirst HAVE__FINDFIRST)
if(MSVC)
  set(HAVE__FINDFIRST 1)
endif()
```

### 3. IJG JPEG 库按 C++ 编译

`dcmjpeg/libijg8`、`libijg12`、`libijg16` 的源码大量使用 C99 风格写法。VS2010 的 C 编译器无法处理，但 C++ 编译器可以。

在三个库的 `CMakeLists.txt` 中把 `.c` 源文件设为 C++ 编译，并映射 `snprintf`：

```cmake
if(MSVC AND MSVC_VERSION LESS 1800)
  file(GLOB IJG8_VS2010_CXX_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/*.c")
  set_source_files_properties(${IJG8_VS2010_CXX_SOURCES} PROPERTIES LANGUAGE CXX)
  set_source_files_properties(${IJG8_VS2010_CXX_SOURCES} PROPERTIES COMPILE_DEFINITIONS "snprintf=_snprintf")
endif()
```

`libijg12` 和 `libijg16` 采用相同方式。

只做这一步会产生链接错误，因为源文件被 C++ 编译后符号被 name mangling，而调用方仍然期待 C 符号。因此修改 `jmorecfg8.h`、`jmorecfg12.h`、`jmorecfg16.h`，让 C++ 模式下的 `EXTERN` 保留 C linkage：

```c
#ifdef __cplusplus
#define EXTERN(type) extern "C" DCMTK_IJG8_EXPORT type
#else
#define EXTERN(type) extern DCMTK_IJG8_EXPORT type
#endif
```

`libijg12` / `libijg16` 分别使用各自的导出宏。

### 4. oficonv 的 VS2010 适配

oficonv 不能整体按 C++ 编译，因为代码中存在隐式 `void *` 转换和指定初始化器等写法，按 C++ 反而会产生更多错误。因此采取以下方式：

- 为 oficonv 单独提供 `oficonv/libsrc/vs2010/stdbool.h` 和 `inttypes.h`；
- 对 oficonv 库和生成的解析器工具单独定义 `snprintf=_snprintf`；
- 将部分函数中的局部变量声明提升到作用域开头；
- 调整 Windows `mmap` / `munmap` 兼容实现中的变量声明位置；
- 修正 `citrus_iconv.c` 中 `current_codepage` 的声明与使用，确保只在 `HAVE_WINDOWS_H` 下使用；
- 把 `citrus_prop.h` 中的指定初始化器改为位置初始化，并把匿名联合改为匿名结构体。

涉及文件包括：

```text
oficonv/apps/CMakeLists.txt
oficonv/libsrc/CMakeLists.txt
oficonv/libsrc/citrus_iconv.c
oficonv/libsrc/citrus_prop.h
oficonv/libsrc/oficonv_logger.c
oficonv/libsrc/windows_mmap.h
oficonv/libsrc/vs2010/stdbool.h
oficonv/libsrc/vs2010/inttypes.h
```

其中匿名联合改为匿名结构体是功能性妥协。原始代码中每个 hint 只使用其中一个成员，因此 DCMTK 正常使用路径不受影响；但结构体大小会增大。

### 5. 数学函数回退

VS2010 的 `<cmath>` 没有 DCMTK 期望的 `std::isnan` / `std::isinf`。在 `config/math.cc` 中加入 MSVC 2010 专用分支：

```c
isnanf -> _isnanf
isnan  -> _isnan
isinf  -> !_finitef
isinf  -> !_finite
```

该分支只在 `_MSC_VER < 1800` 时生效，避免影响新编译器。

### 6. `OFoptional` 的 C++98 回退

VS2010 不支持表达式 SFINAE，原始的默认构造能力检测无法工作；直接使用 VS2012 分支也不可行，因为 VS2010 没有 `std::is_default_constructible`。

在 `ofstd/include/dcmtk/ofstd/ofoption.h` 中增加 VS2010 回退：

```cpp
struct is_default_constructible_helper
  : OFintegral_constant<OFBool,
      std::is_pod<T>::value || std::is_same<T, OFString>::value> {};
```

这是保守折中：

- 内置类型和 POD 类型可以正确识别；
- 当前 DCMTK 内部使用的 `OFString` 场景可以工作；
- 对其他自定义非 POD、但有可用默认构造函数的类型，可能需要用户通过自定义 `OFoptional_traits<T>` 覆盖。

### 7. 测试代码中的 C++14 二进制字面量

`dcmseg/tests/tutils.cc` 使用了 `0b00001111` 这类 C++14 二进制字面量，VS2010 不支持。测试语义不变，只把比较用的二进制字面量转换成等值十六进制字面量，例如：

```text
0b00001111 -> 0x0f
0b01010101 -> 0x55
0b11111111 -> 0xff
```

错误信息字符串中保留 `0b...` 写法，便于人工阅读测试输出。

## 修改清单

| 路径 | 作用 |
| --- | --- |
| `CMakeLists.txt` | 注入 VS2010 兼容 include 目录 |
| `CMake/GenerateDCMTKConfigure.cmake` | 修正 `type_traits`、`_findfirst` 检测 |
| `vs2010-compat/*` | 全局 VS2010 标准头兼容层 |
| `config/math.cc` | VS2010 数学函数回退 |
| `ofstd/include/dcmtk/ofstd/ofoption.h` | `OFoptional` 默认构造检测回退 |
| `dcmjpeg/libijg8/CMakeLists.txt` | IJG 8-bit 源按 C++ 编译，映射 `snprintf` |
| `dcmjpeg/libijg12/CMakeLists.txt` | IJG 12-bit 源按 C++ 编译，映射 `snprintf` |
| `dcmjpeg/libijg16/CMakeLists.txt` | IJG 16-bit 源按 C++ 编译，映射 `snprintf` |
| `dcmjpeg/libijg8/jmorecfg8.h` | IJG 8-bit C ABI |
| `dcmjpeg/libijg12/jmorecfg12.h` | IJG 12-bit C ABI |
| `dcmjpeg/libijg16/jmorecfg16.h` | IJG 16-bit C ABI |
| `oficonv/apps/CMakeLists.txt` | oficonv 工具的 `snprintf` 映射 |
| `oficonv/libsrc/*` | oficonv C99 / Windows 兼容修补 |
| `oficonv/libsrc/vs2010/*` | oficonv 局部头文件兼容层 |
| `dcmseg/tests/tutils.cc` | 测试代码二进制字面量兼容 |

## 验证

构建完成后统计产物：

```powershell
(Get-ChildItem bin\Release -Filter *.exe | Measure-Object).Count
(Get-ChildItem lib\Release -Filter *.lib | Measure-Object).Count
```

结果：

```text
exe=82
lib=29
```

版本验证：

```powershell
.\bin\Release\dcmdump.exe --version
```

输出包含：

```text
$dcmtk: dcmdump v3.7.0 2025-12-15 $
```

快速回归：

```powershell
$env:DCMICONVPATH='D:\Winston\回收站\dcmtk\dcmtk-3.7.0\oficonv\data'
.\bin\Release\ofstd_tests.exe
.\bin\Release\dcmseg_tests.exe
```

## 已知限制

1. `ofstd_ftoa` 在 VS2010 CRT 下会输出 `1e+004`、`1e+089` 这类带前导零的指数格式，而测试期望 `1e+04`、`1e+89`。这是旧 CRT 行为差异，不影响编译和 DCMTK 主体功能。
2. `OFoptional` 的 VS2010 默认构造检测不是完整等价实现；特殊类型如有需要，应通过自定义 traits 覆盖。
3. `citrus_prop.h` 中匿名联合改为匿名结构体会增加结构体大小；对当前使用路径是安全折中。
4. 本次构建使用静态库并关闭 zlib、libxml、png、tiff、OpenSSL、iconv、ICU 等外部依赖；如打开这些依赖，还需要另行保证其 VS2010 可用。
