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

/* Windows 控制台按本地代码页解析 printf 字节流会让中文/数学符号乱码，
   这里统一改走 console_printf。common.c 自己定义 COMMON_NO_PRINTF_REDIRECT
   以免实现时递归。 */
#if defined(_WIN32) && !defined(COMMON_NO_PRINTF_REDIRECT)
#define printf console_printf
#endif

/* 动态字符串数组。项目里到处要维护符号集合 (V、T、Q、Γ 等)，统一用它表示。
   sv_push 允许重复，需要集合语义时用 sv_push_unique。 */
typedef struct {
    char **items;    /* 每个元素由 StrVec 自己 strdup 持有 */
    int count;
    int cap;
} StrVec;

void  sv_init(StrVec *v);
void  sv_push(StrVec *v, const char *s);
void  sv_push_unique(StrVec *v, const char *s);
bool  sv_contains(StrVec *v, const char *s);
void  sv_clear(StrVec *v);
void  sv_free(StrVec *v);
void  sv_copy(StrVec *dst, const StrVec *src);

/* 产生式右部就是一串文法符号，直接复用 StrVec；count==0 表示 ε。
   每个 item 是一个符号，如 "a"、"A"、"[q0,B,q1]"。 */
typedef StrVec RHS;

void rhs_init(RHS *r);
void rhs_push_sym(RHS *r, const char *sym);
RHS  rhs_copy(const RHS *r);
void rhs_free(RHS *r);
bool rhs_equal(const RHS *a, const RHS *b);
bool rhs_is_epsilon(const RHS *r);

/* 按左部聚合的产生式条目。S -> a | bA | B 存为一个 ProdEntry，
   lhs="S"，rhs_list=["a"],["b","A"],["B"]。 */
typedef struct {
    char *lhs;
    RHS  *rhs_list;
    int   rhs_count;
    int   rhs_cap;
} ProdEntry;

void pe_init(ProdEntry *pe, const char *lhs);
void pe_add_rhs(ProdEntry *pe, const RHS *r);
void pe_free(ProdEntry *pe);
void pe_print(ProdEntry *pe);

#endif
