/* unit.c — 消除单产生式算法 */

#include "unit.h"

/* 计算 unit 闭包：unit_pairs[i] 是所有满足 V[i] =>* B 且只经过单产生式的 B。
   初值 {V[i]} 自身，再不动点扩展 B->C 的单产生式。 */
static void compute_unit_pairs(const CFG *cfg, StrVec *unit_pairs) {
    int n = cfg->V.count;
    for (int i = 0; i < n; i++) {
        sv_init(&unit_pairs[i]);
        sv_push(&unit_pairs[i], cfg->V.items[i]);
    }

    bool changed;
    do {
        changed = false;
        for (int i = 0; i < n; i++) {
            for (int b_idx = 0; b_idx < unit_pairs[i].count; b_idx++) {
                const char *B = unit_pairs[i].items[b_idx];
                ProdEntry *pe = cfg_find_prod((CFG *)cfg, B);
                if (!pe) continue;
                for (int j = 0; j < pe->rhs_count; j++) {
                    RHS *r = &pe->rhs_list[j];
                    /* 单产生式：右部长度 1 且是非终结符 */
                    if (r->count == 1 && sv_contains((StrVec *)&cfg->V, r->items[0])) {
                        if (!sv_contains(&unit_pairs[i], r->items[0])) {
                            sv_push(&unit_pairs[i], r->items[0]);
                            changed = true;
                        }
                    }
                }
            }
        }
    } while (changed);
}

CFG eliminate_unit(const CFG *cfg) {
    CFG result;
    cfg_init(&result);

    int n = cfg->V.count;
    StrVec *unit_pairs = malloc(n * sizeof(StrVec));
    compute_unit_pairs(cfg, unit_pairs);

    /* 把每个 A 的 unit 闭包中各 B 的"非单产生式"复制给 A，
       等价于把 A =>* B => α 直接压成 A => α。 */
    for (int i = 0; i < n; i++) {
        const char *A = cfg->V.items[i];
        for (int b_idx = 0; b_idx < unit_pairs[i].count; b_idx++) {
            const char *B = unit_pairs[i].items[b_idx];
            ProdEntry *pe = cfg_find_prod((CFG *)cfg, B);
            if (!pe) continue;
            for (int j = 0; j < pe->rhs_count; j++) {
                RHS *r = &pe->rhs_list[j];
                if (r->count == 1 && sv_contains((StrVec *)&cfg->V, r->items[0]))
                    continue;  /* 跳过单产生式本身 */
                cfg_add_rhs_to(&result, A, r);
            }
        }
    }

    /* 没有任何非单产生式的非终结符也先保留，交给无用符号消除清理。 */
    for (int i = 0; i < cfg->V.count; i++)
        if (!cfg_find_prod(&result, cfg->V.items[i]))
            cfg_add_prod(&result, cfg->V.items[i]);

    result.S = strdup(cfg->S);
    cfg_recompute_vt(&result);

    for (int i = 0; i < n; i++) sv_free(&unit_pairs[i]);
    free(unit_pairs);
    return result;
}
