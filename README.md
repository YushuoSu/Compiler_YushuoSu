# CompilerSystemApt

## 项目介绍

基于 C++17 实现的 ToyC 编译器前端，目前已完成词法分析、语法分析和语义分析模块。

## 实现原理

### 第一部分：词法分析（Lexer）

采用手写词法分析器，从左向右扫描源代码，识别关键字、标识符、整数常量、运算符及分隔符，支持最长匹配、注释处理、非法字符报告和错误恢复。

### 第二部分：语法分析与语义分析（Parser & Semantic Analysis）

- 语法分析：采用递归下降分析法，根据 Token 序列构建抽象语法树（AST），支持函数定义、变量声明、赋值、控制语句、函数调用和表达式解析，处理运算符优先级、左结合性及语法错误恢复。
- 语义分析：递归遍历 AST，利用函数符号表和变量作用域栈检查名称声明、重复定义、常量赋值、函数调用、表达式类型、返回值及循环控制语句；结合常量求值和控制流分析检查返回路径及可确定的除零错误。
- 错误诊断：记录错误位置，按照源码位置输出诊断；语义错误按行去重。

## 项目结构

```text
Compiler_YushuoSu/
├── CMakeLists.txt
├── README.md
└── src/
    ├── main.cpp
    ├── token.hpp
    ├── lexer.hpp
    ├── lexer.cpp
    ├── ast.hpp
    ├── parser.hpp
    ├── parser.cpp
    ├── semantic.hpp
    └── semantic.cpp
```

## 编译方法

需要 CMake 3.16 或以上版本，以及支持 C++17 的编译器。在项目根目录执行：

```bash
cmake -S . -B build
cmake --build build --config Release
```

编译完成后，项目根目录下会生成 `compiler`（Windows 下为 `compiler.exe`）。

## 运行方法

程序从标准输入读取 ToyC 源代码，并向标准输出写入分析结果。

### 词法分析

```bash
./compiler -token < input.c
```

输出词法单元序列；存在词法错误时输出错误诊断。

### 语法分析与语义分析

```bash
./compiler -ast < input.c
```

依次执行词法分析、语法分析和语义分析。检查通过时输出 `accept`；检查失败时输出 `reject` 及错误行号。错误行号从 0 开始计数。AST 用于内部分析，不直接打印。

### 测试示例

将以下代码保存为 `input.c`：

```c
int main() {
    int a = getint();
    putint(a + 1);
    return 0;
}
```

执行 `./compiler -ast < input.c`，预期输出：

```text
accept
```

错误示例：

```c
int main() {
    a = 1;
    return 0;
}
```

由于变量 `a` 未声明，预期输出：

```text
reject
1
```

## 文件说明

| 文件 | 功能 |
| --- | --- |
| `token.hpp` | 词法单元、源码位置及错误诊断的数据结构 |
| `lexer.hpp` | 词法分析接口 |
| `lexer.cpp` | 手写词法分析器实现 |
| `ast.hpp` | 表达式、语句、函数及程序的 AST 数据结构 |
| `parser.hpp` | 语法分析接口及分析结果定义 |
| `parser.cpp` | 递归下降语法分析与 AST 构建 |
| `semantic.hpp` | 语义分析接口 |
| `semantic.cpp` | 符号表、作用域、类型检查、常量求值及控制流分析 |
| `main.cpp` | 输入输出、命令行参数处理及分析流程调度 |
| `CMakeLists.txt` | CMake 构建配置 |

## 参考资料

- [ToyC 编译器课程实验讲义](https://lightsmilew.github.io/compiler-principles/docs/labs/part1-lexer)
- [compiler_system_apt 参考实现](https://github.com/WHU-XingyuQu/compiler_system_apt)
