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
│   └── Makefile
└── docs/                   # 实验说明与测试文档
```

## 编译与运行

进入源码目录：

```bash
cd c_impl
```

使用 Makefile 编译：

```bash
make
```

如果没有 `make`，也可以直接用 GCC 编译：

```bash
gcc -Wall -Wextra -std=c11 -g common.c cfg.c pda.c epsilon.c unit.c useless.c transform.c pda_to_cfg.c main.c test_task1.c test_task2.c test_extra.c -o cfgpda
```

运行全部测试：

```bash
./cfgpda all
```

也可以分别运行：

```bash
./cfgpda task1
./cfgpda task2
./cfgpda extra
```

在 Windows PowerShell 中，如果使用 MinGW/GCC 编译，生成文件通常为 `cfgpda.exe`，运行方式为：

```powershell
.\cfgpda.exe all
```

## 测试结果

当前内置测试覆盖：

- 作业给定 CFG 样例
- 作业给定 PDA 样例
- epsilon 产生式、单产生式、无用符号的独立模块测试
- PDA 到 CFG 构造的多种边界情况

整理前最后一次运行结果为：

```text
3 通过, 0 失败
```

## 说明

程序内置了作业要求中的测试数据，运行后会输出原始结构、每一步变换结果和最终文法。当前版本不包含命令行手动输入任意 CFG/PDA 的解析功能。
