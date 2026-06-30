/* common.h — 通用工具: 动态字符串数组, RHS, 产生式 */

#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

int console_printf(const char *fmt, ...);
void print_section(const char *title);
void print_subsection(const char *title);

/* Windows 下把 printf 统一映射到 console_printf，解决控制台中文乱码。
   common.c 自身会定义 COMMON_NO_PRINTF_REDIRECT，避免实现函数时递归调用。 */
#if defined(_WIN32) && !defined(COMMON_NO_PRINTF_REDIRECT)
#define printf console_printf
#endif

/* ===== 动态字符串数组 (StrVec) =====
   C 语言没有内置的变长字符串数组，本项目大量需要维护“符号集合”，
   例如非终结符集合 V、终结符集合 T、状态集合 Q、栈符号集合 Gamma。
   因此统一使用 StrVec 表示：
   - items: 实际字符串数组
   - count: 当前已有元素个数
   - cap: 当前已分配容量

   注意：StrVec 不强制“集合语义”，普通 sv_push 允许重复；
   需要集合效果时使用 sv_push_unique。 */
typedef struct {
    char **items;    /* 字符串指针数组，每个元素由 StrVec 自己 strdup 保存 */
    int count;       /* 当前元素数量 */
    int cap;         /* 当前容量，不够时自动扩容 */
} StrVec;

/* 初始化/释放/清空 */
void  sv_init(StrVec *v);
void  sv_push(StrVec *v, const char *s);
void  sv_push_unique(StrVec *v, const char *s);
bool  sv_contains(StrVec *v, const char *s);
int   sv_find(StrVec *v, const char *s);
void  sv_remove_at(StrVec *v, int idx);
void  sv_clear(StrVec *v);
void  sv_free(StrVec *v);
void  sv_copy(StrVec *dst, const StrVec *src);
void  sv_assign(StrVec *dst, const StrVec *src);

/* ===== RHS (产生式右部) =====
   一个产生式右部本质就是一串文法符号，所以直接复用 StrVec。
   例：
     S -> bA     表示为 ["b", "A"]
     A -> epsilon 表示为 count == 0 的空 RHS
   这样 epsilon 不需要额外字符串，判断也更简单。 */
/* RHS 就是一个 StrVec, count==0 表示 epsilon。每个 item 是一个文法符号，
   可以是终结符，也可以是非终结符，如 "a"、"A"、"[q0Bq1]"。 */
typedef StrVec RHS;

void rhs_init(RHS *r);
void rhs_push_sym(RHS *r, const char *sym);
RHS  rhs_copy(const RHS *r);
void rhs_free(RHS *r);
bool rhs_equal(const RHS *a, const RHS *b);  /* 用于去重 */
bool rhs_is_epsilon(const RHS *r);            /* count==0 */

/* ===== 产生式条目 (一个左部对应多个右部) =====
   按“左部聚合”保存产生式。比如：
     S -> a | bA | B
   会保存为一个 ProdEntry：
     lhs = "S"
     rhs_list = ["a"], ["b","A"], ["B"]
   这样打印和去重都比较方便。 */
typedef struct {
    char *lhs;        /* 产生式左部，必须是非终结符 */
    RHS  *rhs_list;   /* 该左部对应的所有右部 */
    int   rhs_count;  /* 右部数量 */
    int   rhs_cap;    /* rhs_list 容量 */
} ProdEntry;

void pe_init(ProdEntry *pe, const char *lhs);
void pe_add_rhs(ProdEntry *pe, const RHS *r);
void pe_free(ProdEntry *pe);
void pe_print(ProdEntry *pe);

#endif
