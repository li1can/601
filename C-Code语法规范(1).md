# C-Code 模块语法规范

## 1. 概述

C-Code 是 GCKontrol 中的一种自定义算法模块（Block），允许用户通过编写 C/C++ 代码自定义模块的运算逻辑。用户可基于系统提供的模板文件进行改写，也可从零编写后导入。C-Code 模块支持将已有的 C/C++ 代码加入仿真模型，多个 C-Code 模块可导入相同或不同的 C/C++ 代码文件，支持第三方库加载及环境变量引用。

### 1.1 适用范围

本文档用于约束 GCKontrol 中 `C_Code` 模块的用户代码写法。规范依据当前导入、解析、画布同步、代码预览和代码生成的实现整理。

本文档关注的是"能够被系统正确导入、正确解析、正确映射端口、正确参与仿真计算，并能在代码预览中稳定查看"的最小约束集。

### 1.2 模块内部名称

在 GCKontrol 内部，C-Code 模块的类型标识为 `MMT_C_Block`，默认实例名为 `C_Code`。每个 C-Code 模块对应一个 `GCCodeDataEntity` 数据实体，负责管理模块的代码文件路径、变量信息、编译参数和代码生成逻辑。

### 1.3 支持的语言

| 语言 | 源文件扩展名 | 模板文件 |
|------|-------------|---------|
| C    | `.c`        | `userCodeC.c` + `userCodeC.h` |
| C++  | `.cpp`      | `userCode.cpp` + `userCode.h` |

---

## 2. 文件组织规范

### 2.1 必须同时提供源文件和头文件

- 导入时用户选择的是源文件（`.c` 或 `.cpp`）。
- 系统要求在同级目录下存在**同名**的 `.h` 文件。
- 若未找到同名头文件，导入会直接失败，提示"与c文件同级目录下，未找到同名的头文件，请检查！"。

示例：

- `userCode.c` 对应 `userCode.h`
- `userCode.cpp` 对应 `userCode.h`
- `myAlgorithm.cpp` 对应 `myAlgorithm.h`

> **注意**：系统根据源文件路径，通过替换最后一个 `.` 后的扩展名为 `h` 来定位头文件，因此源文件名中不应包含额外的 `.` 字符。

### 2.2 实际解析对象是头文件

- 系统真正解析输入、输出、参数定义时，使用的是 `.h` 文件内容。
- 因此结构体、函数声明、参数默认值注释**必须写在头文件中**。
- 仅在 `.c/.cpp` 中实现、但未在 `.h` 中声明的内容，不能被导入流程识别。
- 系统在解析头文件时，会先移除所有注释（`/* */` 和 `//` 形式），再进行结构体和函数的匹配（参数默认值解析除外，默认值从原始注释中提取）。

### 2.3 导入后文件会被复制到工程目录

- 导入成功后，系统会将 `.c/.cpp` 和 `.h` 文件复制到工程内部的 `UserBlock/` 子目录中。
- 后续模块更新、保存到库、代码预览均依赖该工程内副本。
- 规范上不应依赖导入前原始路径中的临时文件状态。
- 子系统保存到库时，C-Code 文件会一起保存到库中。

### 2.4 文件编码

- 模板文件使用 **UTF-8** 编码。
- 用户代码文件也建议使用 UTF-8 编码。
- 在 Windows 平台上运行时，如果需要处理中文路径或文本输出，模板中提供了 `utf8ToLocal` 辅助函数用于 UTF-8 到本地编码（GBK）的转换。

---

## 3. 接口命名规范

### 3.1 必须定义的四个结构体

头文件中必须定义以下四个结构体，且名称必须完全一致（**大小写敏感**）：

```c
typedef struct InVar  { ... } InVar;   // 输入变量结构体
typedef struct OutVar { ... } OutVar;  // 输出变量结构体
typedef struct ParVar { ... } ParVar;  // 参数结构体
typedef struct SimVar { ... } SimVar;  // 仿真上下文结构体
```

系统在代码中通过以下常量进行匹配：

- `InVar`：输入变量结构体
- `OutVar`：输出变量结构体
- `ParVar`：参数结构体
- `SimVar`：仿真上下文结构体

如果修改上述名称，导入解析、生成代码和代码预览都会失效。

### 3.2 SimVar 结构体的固定内容

`SimVar` 结构体由系统在仿真运行时填充，用户**不应修改其成员名称**，但可以选择不同类型：

**C 模板中的定义：**
```c
typedef struct SimVar
{
    int bUpdateContinuousState;  // 1：连续求解器在更新状态  0：其他
    double stepTime;             // 调度步长
    double simTime;              // 仿真时间
} SimVar;
```

**C++ 模板中的定义：**
```cpp
typedef struct SimVar
{
    bool bUpdateContinuousState;  // true：连续求解器  false：离散求解器
    double stepTime;              // 调度步长
    double simTime;               // 仿真时间
} SimVar;
```

> **提示**：`bUpdateContinuousState` 的类型在 C 和 C++ 模板中有差异（`int` vs `bool`），但语义一致。建议统一使用 `int` 类型以获得最佳兼容性。

### 3.3 必须声明的两个入口函数

头文件中必须声明以下两个函数，名称和参数签名必须保持兼容：

```c
int userInit(const InVar in, OutVar* out, ParVar* globalVar, const SimVar simPar);
int userDoStep(InVar in1, OutVar* out1, ParVar globalVar, const SimVar simPar);
```

约束说明：

- `userDoStep` 是导入检查中的入口函数标识。若头文件中未发现 `userDoStep`，导入会报错"c文件中未发现入口函数！"。
- `userInit` 用于第 0 拍初始化输出和参数初值。

### 3.4 函数参数传递规则

| 参数 | `userInit` 中 | `userDoStep` 中 | 说明 |
|------|--------------|-----------------|------|
| `InVar`  | `const InVar in`（值传递，只读） | `InVar in1`（值传递） | 输入为只读 |
| `OutVar` | `OutVar* out`（指针传递） | `OutVar* out1`（指针传递） | 通过指针写回输出 |
| `ParVar` | `ParVar* globalVar`（指针传递） | `ParVar globalVar`（值传递） | Init 中可修改参数，DoStep 中只读 |
| `SimVar` | `const SimVar simPar`（值传递，只读） | `const SimVar simPar`（值传递，只读） | 仿真上下文，只读 |

### 3.5 C++ 代码需要保持 C 接口导出

如果使用 `.cpp`，**必须**在头文件中使用 `extern "C"` 包裹函数声明：

```cpp
#ifdef __cplusplus
extern "C"
{
#endif

int userInit(const InVar in, OutVar* out, ParVar* globalVar, const SimVar simPar);
int userDoStep(InVar in1, OutVar* out1, ParVar globalVar, const SimVar simPar);

#ifdef __cplusplus
}
#endif
```

这样可以避免符号名被 C++ 名称修饰（name mangling），降低编译和链接风险。

---

## 4. 变量定义规范

### 4.1 输入、输出、参数必须定义在对应结构体中

- 输入变量只能定义在 `InVar` 中 → 对应模块的输入端口。
- 输出变量只能定义在 `OutVar` 中 → 对应模块的输出端口。
- 参数变量只能定义在 `ParVar` 中 → 对应模块的参数表。

导入后，系统会根据这三个结构体中的成员自动生成模块端口和参数表。

### 4.2 支持的数据类型

推荐使用以下基础类型：

| 类型族 | 支持的类型 |
|--------|-----------|
| 字符   | `char`, `signed char`, `unsigned char` |
| 短整型 | `short`, `unsigned short` |
| 整型   | `int`, `unsigned int`, `long`, `unsigned long` |
| 长整型 | `long long`, `unsigned long long` |
| 浮点   | `float`, `double` |
| 定宽整型 | `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `int32_t`, `uint32_t`, `int64_t`, `uint64_t` |
| 其他   | `size_t` |

需要包含 `<stdint.h>` 以使用定宽整型。

> **注意**：如果使用 `typedef` 后的别名或自定义封装类型，系统可能无法正确识别，会将其回退为 `real` 类型处理。建议用户结构体成员尽量直接写基础类型。

### 4.3 模块端口支持的维度和类型

根据用户手册，C-Code 模块的输入、输出和参数端口支持：

- **维度**：标量、矢量（一维数组）、矩阵（二维数组）
- **类型**：`real`, `bool`, `int8`, `uint8`, `int16`, `uint16`, `int32`, `uint32`, `int64`, `uint64`

### 4.4 禁止使用指针类型作为结构体成员

以下写法不允许：

```c
double* in1;
float *out1;
int* param1;
```

原因：当前解析器会直接拒绝带指针的成员定义，错误信息为"不能含有指针，请用数组代替！"。

替代方式：
- 标量直接使用基本类型
- 向量或矩阵使用数组

### 4.5 数组只支持一维和二维

允许：

```c
double a[8];       // 一维数组，解析为 1×8 矩阵
double b[3][3];    // 二维数组，解析为 3×3 矩阵
```

不允许：

```c
double c[2][3][4]; // 三维及以上数组，会报错
```

系统通过正则表达式匹配数组维度：
- 一维数组正则：`[a-zA-z_][a-zA-z0-9_]*\[[1-9][0-9]*\]`
- 二维数组正则：`[a-zA-z_][a-zA-z0-9_]*\[[1-9][0-9]*\]\[[1-9][0-9]*\]`
- 如果匹配到三维及以上数组，报错"变量目前只支持一维或二维数组!"

> **注意**：一维数组 `double a[N]` 默认被解析为 **1行N列** 的矩阵维度。数组维度索引必须是正整数（不能是0或负数）。

> **重要**：数组的维度必须是**确定的整数字面量**，**不能使用宏定义**。系统解析维度时直接对方括号内的内容做数字匹配（正则只匹配 `[1-9][0-9]*`），无法展开预处理宏，因此使用宏定义的维度会导致解析失败。

允许：

```c
double data[3][3];      // 字面量维度，可以正确解析
```

不允许：

```c
#define ROWS 3
#define COLS 3
double data[ROWS][COLS]; // 宏定义维度，系统无法解析，会被当作普通标量处理或解析失败
```

### 4.6 变量名必须合法且不可重复

变量名必须满足：
- 只能由数字、字母、下划线组成
- 首字符不能是数字
- 不能是 C 语言关键字（系统通过 `GCommonFunc::GetCKeyWordsList()` 获取关键字列表）
- 不能与其他输入、输出、参数成员重名（跨结构体也不能重复）

系统通过 `GStringCheck::ObjectNameCheck()` 进行变量名合法性校验。

推荐写法：

```c
double speed_ref;
double torque_cmd;
double gain_k1;
```

不推荐/不允许写法：

```c
double 1speed;      // 数字开头
double float;       // C语言关键字
double value-a;     // 包含非法字符
```

> **重要**：如果 `InVar`、`OutVar`、`ParVar` 三个结构体中存在同名成员，系统会报错"文件中含有重复的变量，请检查！"。

### 4.7 延迟输入标识（USERPREVSTEP）

如需将某个输入标记为可用于解代数环（延迟输入），可在类型前增加 `USERPREVSTEP` 标识：

```c
#define USERPREVSTEP

typedef struct InVar
{
    USERPREVSTEP double feedback;  // 标记为延迟输入，可解代数环
    double cmd;
} InVar;
```

约束说明：
- `USERPREVSTEP` 实际定义为空宏（`#define USERPREVSTEP`），不影响编译
- 该标识只对输入结构体成员生效
- 系统内部通过检测 `USERPREVSTEP` 关键字来识别延迟输入变量
- 标记了 `USERPREVSTEP` 的变量在属性页面上会显示"[该变量具有延迟标识]"
- 延迟输入目前只支持标量，**不支持矩阵类型的延迟输入**
- 建议仅在确有延迟输入语义时使用，不要滥用

---

## 5. 参数默认值规范

### 5.1 参数默认值必须写在头文件成员注释中

参数默认值通过 `ParVar` 成员后的注释读取，格式如下：

```c
double gain; //[default]1.0
```

系统通过正则表达式 `\[\s*default\s*\]\s*(?<defaultValue>.+)` 匹配 `[default]` 关键字后的默认值内容。

若未写 `[default]`，系统默认值按 `0` 处理。

### 5.2 矩阵参数默认值格式必须与维度一致

二维矩阵示例：

```c
double mat_k[3][3]; //[default][1 2 3;4 5 6;7 8 9]
```

一维数组也建议使用矩阵格式表达：

```c
double vec_k[1][3]; //[default][1 2 3]
```

约束说明：
- 默认值注释由头文件解析
- 后续属性页保存时，系统还会检查输入值与声明维度是否一致
- 矩阵参数值不允许使用标量数字，必须使用矩阵格式

### 5.3 推荐显式填写所有参数默认值

虽然未填写时系统会回退为 `0`，但建议：
- 所有参数都显式写出默认值
- 矩阵参数必须给出完整维度对应的默认值

这样可以降低导入后参数语义不清的问题。

### 5.4 参数值的运行时设置

参数可以在属性面板中通过以下方式设置：

1. **直接输入数值**：如 `1.0`、`0.05`
2. **引用数据字典中的全局参数**：如 `Tyre_v`
3. **引用系统页面全局参数**：使用 `root.` 前缀引用系统页面下的参数，如 `root.Type_v`
4. **矩阵格式**：如 `[1 2 3;4 5 6;7 8 9]`
5. **表达式**：支持算术表达式

> 如果 C-Code 模块在系统页面中，变量直接使用系统页面中全局参数。如果 C-Code 模块在虚拟子系统页面中，变量使用虚拟子系统页面参数。

---

## 6. 版本标识规范

### 6.1 CCODE_VERSION 宏

头文件中应定义版本宏：

```c
#define CCODE_VERSION "1.0.0"
```

- 系统通过查找 `CCODE_VERSION` 字符串来解析版本号
- 如果头文件中没有 `CCODE_VERSION`，系统按 `"0.0.0"` 版本处理
- 版本号影响代码生成的行为：
  - **有版本号**（非空）：生成代码时会包含 `SimVar` 结构体的初始化和传递
  - **无版本号**（旧版模板）：生成代码时不传递 `SimVar`，且 DoStep 会包裹在 `if(m_isUpdateContinuousState == 0)` 条件中

> **建议**：始终在头文件中定义 `CCODE_VERSION`，以获得完整的仿真控制能力。

---

## 7. 函数实现规范

### 7.1 `userInit` 的职责

`userInit` 在仿真第 0 拍时由系统自动调用，用于：

1. 初始化输出值（由于第 0 拍无法得到计算值，需要给输出一个初始值）
2. 初始化参数运行初值（可在函数中给全局参数赋初值，也可通过属性页设置）
3. 执行首拍前的准备逻辑
4. 如果需要让 `userDoStep` 在仿真第一步就生效，可以在 `userInit` 中调用 `userDoStep`

```c
int userInit(const InVar in, OutVar* out, ParVar* globalVar, const SimVar simPar)
{
    out->out1 = 0.0;                          // 初始化输出
    userDoStep(in, out, *globalVar, simPar);   // 可选：让第一步立即生效
    return 0;
}
```

约束说明：
- 函数名、参数类型、参数个数不能修改
- 输入结构体中的变量不能在函数中修改（`const` 约束）
- 返回值 `0` 代表成功，非零值代表函数执行失败
- 该函数在仿真第 0 拍时系统自动调用，不需要用户手动调用

### 7.2 `userDoStep` 的职责

`userDoStep` 是主计算入口函数，仿真第一步调用 `userInit` 后，之后每一步都会调用 `userDoStep`。

```c
int userDoStep(InVar in, OutVar* out, ParVar globalVar, const SimVar simPar)
{
    out->out1 = in.in1;  // 计算逻辑
    return 0;
}
```

调度行为：
- **离散求解器**下：每个调度周期内调用 1 次
- **定步长连续求解器**下：每个调度周期内会被调用多次（按求解器算法）
- **变步长求解器**下：每个调度周期内被调用的次数不定

### 7.3 连续/离散模式处理

对于带版本号的模板（`CCODE_VERSION` 已定义），可以通过 `SimVar` 中的 `bUpdateContinuousState` 区分连续/离散模式：

```c
int userDoStep(InVar in, OutVar* out, ParVar globalVar, const SimVar simPar)
{
    if (simPar.bUpdateContinuousState)
    {
        // 连续求解器在更新状态值时调用
        // 这里写连续相关的代码和输出更新
    }
    else
    {
        // 离散输出更新
    }
    return 0;
}
```

> 对于旧版模板（无 `CCODE_VERSION`），系统会在代码生成层面自动包裹 `if(m_isUpdateContinuousState == 0)` 条件。

### 7.4 SimVar 的运行时值

`SimVar` 结构体在仿真运行时由系统自动填充：

| 成员 | 含义 |
|------|------|
| `bUpdateContinuousState` | 连续求解器是否正在迭代更新状态值。`1`/`true`=正在更新状态值，`0`/`false`=计算模块输出值 |
| `stepTime` | 调度步长（秒） |
| `simTime` | 当前仿真时间（秒） |

### 7.5 返回值约定

- 返回 `0` 表示成功
- 返回非 `0` 表示执行失败

规范建议：
- 成功路径统一返回 `0`
- 失败路径保留可区分的错误码，便于后续问题定位

### 7.6 资源文件访问

模板中提供了 `GetResourcePath()` 函数和 `PATH_RES` 宏，用于访问资源文件：

```c
extern char* GetResourcePath(void);
#define PATH_RES strcat(GetResourcePath(), "userfile.txt")
```

当用户的 C 代码需要调用外部数据文件（如 `.txt`、`.dat`、`.csv`）时，需要将数据文件放到工程的 `UserBlock/resources/` 目录下，然后通过 `GetResourcePath()` 获取路径。

---

## 8. 编译依赖规范

### 8.1 编译器兼容性要求

C-Code 中的用户代码文件（`.c`/`.cpp` 和 `.h`）至少要符合以下**其中一个**编译器的语法规范：

| 编译器 | 版本 |
|--------|------|
| MinGW-w64 GCC | 8.1.0 |
| Visual Studio | 2012 (MSVC 11.0) |
| Visual Studio | 2015 (MSVC 14.0) |
| Visual Studio | 2019 (MSVC 16.0) |

> **说明**：GCKontrol 在代码生成和仿真引擎编译时会使用上述编译器之一。用户代码如果使用了更高版本编译器特有的语法特性（如 C++17/20 独有特性），可能导致编译失败。建议以 **C99/C11**（C 语言）或 **C++11/C++14**（C++ 语言）标准编写代码，以获得最佳兼容性。

### 8.2 路径设置（属性面板 → 路径设置）

如果用户代码依赖外部头文件或库，需要在模块属性的"路径设置"页面中配置：

| 配置项 | 说明 | 示例 |
|--------|------|------|
| 附加包含目录 | 指定一个或多个要添加到包含路径中的目录 | `C:\Test\include` |
| 附加库目录 | 指定库文件搜索目录，只支持 `.a` 的静态库 | `C:\Test\lib` |
| 附加依赖项 | 指定要添加到链接命令行的库文件名 | `libgc32.a` |

配置规则：
- 当目录不止一个时，用**分号**分隔
- 支持本机电脑配置的环境变量
- 支持系统内部环境变量：`$(ProjectDir)/` 和 `$(WorkSpaceDir)/`
- 路径分隔符建议使用 `/`，系统会自动将 `\` 转换为 `/`

### 8.3 不要把关键依赖写死为本机绝对路径

不推荐：

```c
#include "D:/temp/local_only/header.h"
```

推荐：
- 使用相对可迁移目录
- 或通过附加包含目录/附加库目录维护依赖

这样更利于工程复制、保存到库和团队协作。

### 8.4 编译期间的宏定义

系统在编译 C-Code 文件时，会自动为四个结构体名和两个函数名添加 `-D` 宏定义，将它们重命名为带目录前缀的名称，以避免多个 C-Code 模块之间的命名冲突：

```
-DInVar=<dirName>InVar
-DOutVar=<dirName>OutVar
-DParVar=<dirName>ParVar
-DuserDoStep=<dirName>userDoStep
-DuserInit=<dirName>userInit
```

其中 `<dirName>` 是 C-Code 文件所在文件夹的名称。这意味着用户**不需要**手动处理多实例命名问题。

> **注意**：上述宏重命名仅作用于四个结构体名和两个入口函数名，**不会**对用户自定义的其他函数进行重命名。

### 8.5 多个 C-Code 模块之间的同名函数冲突

一个工程中所有 C-Code 模块对应的源码文件（`.c`/`.cpp`）都会参与编译。如果不同 C-Code 模块的源文件中存在**同名的普通函数**（非 `userInit`/`userDoStep`），链接阶段会报**重定义错误**。

解决方式有两种，根据实际情况选择：

**方式一：将重名函数改为 `static`（适用于函数实现不同的情况）**

如果多个 C-Code 文件中存在同名但实现逻辑不同的辅助函数，应将它们声明为 `static`，使其作用域限制在各自的编译单元内，互不冲突。

```c
// C-Code模块A 的 userCodeA.c
static double compute_gain(double x) {
    return x * 2.0;  // 实现A
}

// C-Code模块B 的 userCodeB.c
static double compute_gain(double x) {
    return x * 3.0;  // 实现B，与A不同
}
```

**方式二：仅保留一份实现，其他文件中只留声明（适用于函数实现相同的情况）**

如果多个 C-Code 文件中存在同名且实现完全相同的公共函数，应只在其中一个源文件中保留函数的定义，在其他源文件中删除函数体、仅保留 `extern` 声明（或通过共享头文件声明）。

```c
// C-Code模块A 的 userCodeA.c —— 保留完整实现
double shared_helper(double x) {
    return x + 1.0;
}

// C-Code模块B 的 userCodeB.c —— 仅声明，不定义
extern double shared_helper(double x);
```

> **提示**：`userInit` 和 `userDoStep` 这两个入口函数已经由系统通过 `-D` 宏自动重命名，不会产生冲突，无需用户额外处理。

### 8.6 不要让相同的源文件出现在多个 C-Code 模块中

GCKontrol 在编译时会将所有 C-Code 模块目录下的源文件（`.c`/`.cpp`）都编译成目标文件（`.o`/`.obj`），然后统一链接。如果**同一个源文件被多个 C-Code 模块引用**（例如通过复制或附加包含目录指向了同一份文件），链接时该文件中的所有函数和全局变量都会出现**重定义错误**。

解决方式：**删除其中一个 C-Code 模块目录中的重复文件，只保留一份**。需要引用该文件的其他 C-Code 模块，通过"路径设置"中的**附加包含目录**指向保留文件所在目录即可。

> **注意**：这与 8.5 中"同名函数"冲突不同——此处是**同一份文件被编译了多次**，所有符号都会重复，仅靠 `static` 或 `extern` 无法解决，必须从物理上确保每个源文件只在一个 C-Code 模块的编译范围内。

### 8.7 不建议在头文件中额外定义数据结构

除了 `InVar`、`OutVar`、`ParVar`、`SimVar` 这四个必需的结构体外，**不建议在头文件中定义其他数据结构**（如额外的 `struct`、`enum`、`union` 或全局变量）。

原因：
- C-Code 模块的头文件在代码生成阶段会被多处 `#include`，如果在头文件中定义了数据结构（而非仅声明），**编译时可能引发重定义错误**
- 系统在生成 `generatedHeader.h` 时会通过宏重命名的方式包含用户头文件，多个 C-Code 实例可能导致同一数据结构被重复定义

推荐做法：
- 必需的四个结构体按模板规范定义即可（这些会通过 `-D` 宏自动重命名避免冲突）
- 其他辅助数据结构应定义在 `.c/.cpp` 源文件中，或放在单独的头文件中并使用 `#pragma once` / include guard 保护
- 全局变量应定义在源文件中，头文件中仅放置 `extern` 声明

示例 — **不推荐**的写法（在用户头文件中直接定义）：

```c
// userCode.h 中
struct MyHelper {
    double temp;
    int count;
};  // 可能引发重定义

int g_counter = 0;  // 全局变量定义在头文件中，会引发重定义
```

示例 — **推荐**的写法：

```c
// userCode.h 中
extern int g_counter;  // 仅声明

// userCode.c 中
struct MyHelper {
    double temp;
    int count;
};

int g_counter = 0;  // 定义在源文件中
```

### 8.8 头文件依赖要可解析

若用户代码依赖外部头文件或库：
- 头文件路径应在模块属性页"附加包含目录"中配置
- 库目录应在"附加库目录"中配置
- 依赖库名应在"附加依赖项"中配置

### 8.9 C++ 中兼容 C 代码

C++ 模板中提供了兼容 C 代码的模式，如果在 C++ 文件中需要引用纯 C 的头文件：

```cpp
#ifdef __cplusplus
extern "C"
{
#endif
    #include "用户c的头文件"
#ifdef __cplusplus
}
#endif
```

---

## 9. 与画布映射相关的规范

### 9.1 结构体成员变更会直接影响模块端口

导入或更新头文件后，系统会根据新变量列表自动：
- 重命名已有端口（按位置匹配旧端口）
- 新增端口（新增的变量自动创建端口）
- 删除已不存在的端口（删除的变量对应的端口会被移除）

因此建议：
- 已经连线的正式模型中，避免频繁修改输入输出变量名
- 若必须修改，需同步检查画布端口和上下游连线影响

### 9.2 变量名应保持稳定

推荐：
- 一旦模块已经接入系统模型，除非必要，不再改动 `InVar` 和 `OutVar` 的成员名

这样可以降低端口重命名造成的连线、映射和回归验证成本。

### 9.3 类型兼容性校验

系统在生成代码前（`ChangeEndAttribute`）会对连线进行类型兼容性校验：
- 输入变量：检查连线另一端的数据类型是否与文件中声明的类型兼容
- 输出变量：类型由文件中声明决定
- 参数变量：检查全局参数的类型是否与文件中声明的类型相符
- 矩阵维度也会被校验（行数和列数必须一致）

不兼容时的错误信息示例：
- "C_Code模块XX的变量 YY，输入数据类型与文件中指定的数据类型不兼容"
- "C_Code模块XX的变量 YY，输入矩阵维度与文件中指定的矩阵维度不一致"
- "C_Code模块XX参数数据类型与全局参数YY不相符"

---

## 10. 代码预览与审查建议

代码导入后，右侧代码预览窗口会基于工程内 `CodeLink` 目录展示相关代码。为保证代码预览和审查体验，建议遵循以下规范：

- 头文件中的接口声明与源文件实现保持一致
- 结构体成员命名清晰，能直接对应模型端口含义
- 参数默认值在注释中写完整，避免审查时无法判断初始语义
- 输入、输出、参数分组保持简洁，不在结构体中混入无关成员
- 对外部依赖、宏开关和行为边界增加必要注释

---

## 11. 导入前审查清单

提交导入前，至少逐项检查以下内容：

| # | 检查项 | 通过条件 |
|---|--------|---------|
| 1 | 文件配对 | 同时提供了同名 `.c/.cpp` 与 `.h` |
| 2 | 四结构体声明 | `.h` 中声明了 `InVar`、`OutVar`、`ParVar`、`SimVar` |
| 3 | 入口函数声明 | `.h` 中声明了 `userInit` 和 `userDoStep` |
| 4 | 变量归属正确 | 输入/输出/参数成员分别定义在正确结构体中 |
| 5 | 无指针成员 | 结构体成员不含指针类型 |
| 6 | 数组维度合规 | 不存在三维及以上数组，且维度为整数字面量（未使用宏定义） |
| 7 | 变量名合法 | 变量名不含关键字、非法字符，且跨结构体无重复 |
| 8 | 参数默认值 | 参数使用了 `[default]` 格式注释 |
| 9 | 矩阵默认值维度 | 矩阵默认值维度与声明一致 |
| 10 | C++ extern "C" | C++ 头文件使用了 `extern "C"` 包裹函数声明 |
| 11 | 依赖路径可解析 | 依赖头文件和库路径可在目标工程环境中解析 |
| 12 | 端口影响评估 | 修改输入输出变量名后，评估过现有模型端口影响 |
| 13 | 版本宏定义 | 头文件中定义了 `CCODE_VERSION` |
| 14 | 文件编码 | 文件使用 UTF-8 编码 |
| 15 | 编译器兼容性 | 代码至少兼容 mingw64-8.1.0 / VS2012 / VS2015 / VS2019 之一 |
| 16 | 头文件无额外数据结构定义 | 头文件中除四个必需结构体外，未定义其他 struct/enum/全局变量 |
| 17 | 跨模块无同名函数冲突 | 多个 C-Code 源文件中的自定义函数无重名，或已用 `static` / `extern` 声明处理 |
| 18 | 无重复源文件 | 同一源文件未同时出现在多个 C-Code 模块目录中 |

---

## 12. 推荐最小模板

### 12.1 C 语言最小头文件模板

```c
#ifndef USERCODE_H_
#define USERCODE_H_

#include <string.h>
#include <math.h>
#include <stdint.h>

#define CCODE_VERSION "1.0.0"
#define USERPREVSTEP

typedef struct InVar
{
    double in1;
} InVar;

typedef struct OutVar
{
    double out1;
} OutVar;

typedef struct ParVar
{
    double gain; //[default]1.0
} ParVar;

#ifndef DEFINE_SimVar
#define DEFINE_SimVar
typedef struct SimVar
{
    int bUpdateContinuousState;
    double stepTime;
    double simTime;
} SimVar;
#endif

int userInit(const InVar in, OutVar* out, ParVar* globalVar, const SimVar simPar);
int userDoStep(InVar in1, OutVar* out1, ParVar globalVar, const SimVar simPar);

#endif
```

### 12.2 C 语言最小源文件模板

```c
#include "userCodeC.h"

int userInit(const InVar in, OutVar* out, ParVar* globalVar, const SimVar simPar)
{
    out->out1 = 0.0;
    userDoStep(in, out, *globalVar, simPar);
    return 0;
}

int userDoStep(InVar in, OutVar* out, ParVar globalVar, const SimVar simPar)
{
    out->out1 = in.in1 * globalVar.gain;
    return 0;
}
```

### 12.3 C++ 最小头文件模板

```cpp
#ifndef USERCODE_H_
#define USERCODE_H_

#include <string.h>
#include <math.h>
#include <stdint.h>

#define CCODE_VERSION "1.0.0"
#define USERPREVSTEP

typedef struct InVar
{
    double in1;
} InVar;

typedef struct OutVar
{
    double out1;
} OutVar;

typedef struct ParVar
{
    double gain; //[default]1.0
} ParVar;

#ifndef DEFINE_SimVar
#define DEFINE_SimVar
typedef struct SimVar
{
    bool bUpdateContinuousState;
    double stepTime;
    double simTime;
} SimVar;
#endif

#ifdef __cplusplus
extern "C"
{
#endif

int userInit(const InVar in, OutVar* out, ParVar* globalVar, const SimVar simPar);
int userDoStep(InVar in1, OutVar* out1, ParVar globalVar, const SimVar simPar);

#ifdef __cplusplus
}
#endif

#endif
```

---

## 13. 常见错误与排查

| 错误信息 | 原因 | 解决方法 |
|----------|------|---------|
| "与c文件同级目录下，未找到同名的头文件，请检查！" | 源文件和头文件不在同一目录或文件名不一致 | 确保同目录下有同名 `.h` 文件 |
| "c文件中未发现入口函数！" | 头文件中缺少 `userDoStep` 函数声明 | 在 `.h` 中添加 `userDoStep` 声明 |
| "不能含有指针，请用数组代替！" | 结构体成员使用了指针类型 | 将 `double*` 改为 `double arr[N]` |
| "变量目前只支持一维或二维数组!" | 使用了三维或更高维数组 | 降低数组维度至二维以内 |
| "变量名不能是C语言关键字…" | 变量名不合法 | 修改变量名，避免关键字和特殊字符 |
| "文件中含有重复的变量，请检查！" | 跨结构体存在同名变量 | 确保所有结构体中无重名成员 |
| "C_Code模块XX的变量 YY，输入数据类型与文件中指定的数据类型不兼容" | 连线类型不匹配 | 检查连线两端的数据类型和维度 |
| "C_Code模块XX参数数据类型与全局参数YY不相符" | 参数类型不匹配 | 确保全局参数类型与结构体中声明一致 |
| "model name: XX 模块未导入.c或.cpp文件。" | 模块未导入任何代码文件 | 通过属性面板导入或下载模板 |

---

## 14. 完整使用流程

### 14.1 基本操作流程

1. **拖拽模块**：从模型库中将 C-Code 模块拖拽到画布上
2. **下载模板**：双击模块打开属性面板，点击"下载C模板"或"下载C++模板"
3. **编辑代码**：点击"打开文件夹"按钮找到文件进行编辑，或使用"进入内部编辑器"
4. **上传文件**：编辑完成后点击"上传"按钮导入写好的 C/C++ 文件
5. **刷新模块**：如果模板内容发生变化（除函数体内实现部分），点击"刷新"按钮更新输入变量、输出变量和全局参数
6. **配置参数**：在参数表中设置参数值（支持直接数值、全局参数引用、矩阵格式等）
7. **配置路径**：如有外部依赖，在路径设置页面配置附加包含目录、库目录和依赖项
8. **连线与仿真**：将模块与其他模块连线，配置仿真参数后运行仿真

### 14.2 更新代码的流程

1. 修改本地 `.c/.cpp` 和 `.h` 文件
2. 在属性面板中点击"刷新"按钮
3. 系统会重新解析头文件，更新端口和参数
4. 如果部分参数初值与加载的文件不一致，系统会询问是否使用文件中的值
5. 检查画布上的连线是否仍然正确

---

## 15. 总结

导入 C-Code 能否成功，关键不在于 `.c/.cpp` 实现写得多复杂，而在于**头文件接口是否严格满足 GCKontrol 的约定**。审查重点应放在以下几项：

1. **文件是否成对且可复制** — 同名的 `.c/.cpp` 与 `.h`
2. **结构体和入口函数命名是否固定** — `InVar`、`OutVar`、`ParVar`、`SimVar`、`userInit`、`userDoStep`
3. **变量定义是否可解析** — 基础类型、无指针、维度合规、命名合法
4. **默认值、依赖项和端口变更是否可维护** — `[default]` 格式、路径配置、版本标识

建议所有待导入代码都以模板为起点编写，再按本规范逐项检查后导入。

---

## 16. 编译错误排查

GCKontrol 的编译错误会输出到软件界面底部的**【工程输出】**窗口中。当 C-Code 模块编译失败时，可以通过以下步骤排查问题：

1. 打开【工程输出】窗口，查看具体的报错信息（包括文件名、行号和错误描述）
2. 结合本文档中的规范逐项对照，定位问题原因（如重定义、类型不支持、维度不合规等）
3. 修正代码后，点击属性面板中的"刷新"按钮重新导入，再次编译验证

如果按照本文档排查后仍无法解决，请联系我们获取技术支持。
