/* cfg.h — 上下文无关文法 (CFG) */

#ifndef CFG_H
#define CFG_H

#include "common.h"

typedef struct {
    ProdEntry *prods; /* 按左部聚合后的产生式数组 */
    int prod_count;   /* 当前左部条目数 */
    int prod_cap;     /* prods 数组容量 */
    /* V/T 由 cfg_recompute_vt 根据产生式重算；算法模块通常只改 prods。 */
    StrVec V;        /* 非终结符 */
    StrVec T;        /* 终结符 */
    char *S;         /* 开始符号 */
} CFG;

void cfg_init(CFG *cfg);
void cfg_free(CFG *cfg);

/* 查找/添加产生式条目。cfg_add_prod 在 lhs 已存在时直接返回已有条目。 */
ProdEntry *cfg_find_prod(CFG *cfg, const char *lhs);
ProdEntry *cfg_add_prod(CFG *cfg, const char *lhs);

/* 把一个 RHS 加到某左部下，内部经 pe_add_rhs 去重。 */
void cfg_add_rhs_to(CFG *cfg, const char *lhs, const RHS *r);

/* 由当前产生式重算 V/T：左部都是非终结符，右部中不属于 V 的符号视为终结符。 */
void cfg_recompute_vt(CFG *cfg);

void cfg_print(const CFG *cfg, const char *title);

#endif
