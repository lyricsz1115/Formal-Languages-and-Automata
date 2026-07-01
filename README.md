# 上下文无关文法与下推自动机实验

本项目是“理论计算机科学基础 / 形式语言与自动机”课程实验的 C 语言实现，包含两个主要任务：

- 消除上下文无关文法中的 epsilon 产生式、单产生式和无用符号
- 将下推自动机构造为等价上下文无关文法，并调用文法变换算法化简

## 目录结构

```text
.
├── c_impl/                 # C 语言源码
│   ├── common.c/.h         # 通用数据结构与控制台输出
│   ├── cfg.c/.h            # CFG 数据结构与输出
│   ├── pda.c/.h            # PDA 数据结构与输出
│   ├── epsilon.c/.h        # 消除 epsilon 产生式
│   ├── unit.c/.h           # 消除单产生式
│   ├── useless.c/.h        # 消除无用符号
│   ├── transform.c/.h      # 三步变换流水线
│   ├── pda_to_cfg.c/.h     # PDA 到 CFG 的标准构造
│   ├── test_task1.c        # 作业任务一测试
│   ├── test_task2.c        # 作业任务二测试
│   ├── test_extra.c        # 额外边界测试
│   ├── main.c              # 程序入口
│   ├── io_utils.c/.h       # CFG/PDA 文本文件输入
│   └── Makefile
├── examples/               # CFG/PDA 示例输入文件
├── scripts/                # 自动化测试脚本
└── docs/                   # 实验说明与测试文档
```

## 快速开始

### 方式一：Windows PowerShell

进入源码目录：

```powershell
cd c_impl
```

使用 GCC / MinGW 编译：

```powershell
gcc -Wall -Wextra -std=c11 -g common.c cfg.c pda.c io_utils.c epsilon.c unit.c useless.c transform.c pda_to_cfg.c main.c test_task1.c test_task2.c test_extra.c -o cfgpda.exe
```

运行全部测试：

```powershell
.\cfgpda.exe all
```

也可以只运行其中一部分：

```powershell
.\cfgpda.exe task1
.\cfgpda.exe task2
.\cfgpda.exe extra
```

从文件读取输入：

```powershell
.\cfgpda.exe cfg-file ..\examples\cfg_task1.txt
.\cfgpda.exe pda-file ..\examples\pda_task2.txt
```

将运行结果保存到文件：

```powershell
.\cfgpda.exe cfg-file ..\examples\cfg_task1.txt cfg_output.txt
.\cfgpda.exe pda-file ..\examples\pda_task2.txt pda_output.txt
```

### 方式二：使用 Makefile

如果系统安装了 `make`，可以执行：

```bash
cd c_impl
make
./cfgpda all
```

### 自动化测试

Windows PowerShell 下可以一键编译并运行内置测试、文件输入测试：

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\run_tests.ps1
```

## 文本输入格式

### CFG 输入格式

CFG 文件示例见 `examples/cfg_task1.txt`：

```text
start=S
S -> a | b A | B | c c D
A -> a b B | epsilon
B -> a A
C -> d d C
D -> d d d
```

说明：

- `start=S` 表示开始符号。
- `->` 左边是产生式左部。
- `|` 表示多个候选右部。
- 右部符号用空格分隔。
- `epsilon`、`eps`、`ε`、`@`、`_` 都可以表示空串。

### PDA 输入格式

PDA 文件示例见 `examples/pda_task2.txt`：

```text
states=q0,q1
input=a,b
stack=B,z0
start=q0
bottom=z0

trans q0 b z0 -> q0 B z0
trans q0 b B  -> q0 B B
trans q0 a B  -> q1 epsilon
trans q1 a B  -> q1 epsilon
trans q1 epsilon B  -> q1 epsilon
trans q1 epsilon z0 -> q1 epsilon
```

说明：

- `states` 表示状态集。
- `input` 表示输入字母表。
- `stack` 表示栈字母表。
- `start` 表示初始状态。
- `bottom` 表示栈底符号。
- `trans 当前状态 输入符号 栈顶 -> 下一状态 压栈符号串` 表示一条 PDA 转移。

## 测试结果

当前内置测试覆盖：

- 作业给定 CFG 样例
- 作业给定 PDA 样例
- epsilon 产生式、单产生式、无用符号的独立模块测试
- PDA 到 CFG 构造的多种边界情况
- 从文件读取 CFG/PDA 的示例测试
- 经典语言示例：`a^n b^n`、回文语言 CFG

最近一次运行结果为：

```text
3 通过, 0 失败
```

## 说明

程序既内置了作业要求中的测试数据，也支持从文本文件读取 CFG/PDA。运行后会输出原始结构、每一步变换结果和最终文法。
