/* unit.c — 消除单产生式算法 */

#include "unit.h"

/* 计算所有 unit pairs。
   unit_pairs[i] 存储与 cfg->V.items[i] 对应的 unit 闭包集合：
   若 A=>*B 且推导过程中只使用单产生式，则 B 在 A 的闭包中。 */
static void compute_unit_pairs(const CFG *cfg, StrVec *unit_pairs) {
    int n = cfg->V.count;
    /* 初始化: {A} */
    for (int i = 0; i < n; i++) {
        sv_init(&unit_pairs[i]);
        /* 每个非终结符都能通过 0 步单产生式到达自己。 */
        sv_push(&unit_pairs[i], cfg->V.items[i]);
    }

    bool changed;
    do {
        changed = false;
        for (int i = 0; i < n; i++) {
            /* 遍历 unit_pairs[i] 的每个 B */
            for (int b_idx = 0; b_idx < unit_pairs[i].count; b_idx++) {
                const char *B = unit_pairs[i].items[b_idx];
                ProdEntry *pe = cfg_find_prod((CFG *)cfg, B);
                if (!pe) continue;
                for (int j = 0; j < pe->rhs_count; j++) {
                    RHS *r = &pe->rhs_list[j];
                    /* 单产生式: 长度为1且为非终结符 */
                    if (r->count == 1 && sv_contains((StrVec *)&cfg->V, r->items[0])) {
                        if (!sv_contains(&unit_pairs[i], r->items[0])) {
                            /* 若 A 已能到达 B，且 B -> C 是单产生式，
                               则 A 也能通过单产生式链到达 C。 */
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
    /* 计算完成后，unit_pairs[i] 就是 cfg->V.items[i] 的所有“可单步链到达”的非终结符。 */

    /* 对每个 A，把其 unit 闭包中所有 B 的“非单产生式”复制给 A。
       这样 A=>*B=>alpha 被直接替换成 A=>alpha。 */
    for (int i = 0; i < n; i++) {
        const char *A = cfg->V.items[i];
        for (int b_idx = 0; b_idx < unit_pairs[i].count; b_idx++) {
            const char *B = unit_pairs[i].items[b_idx];
            ProdEntry *pe = cfg_find_prod((CFG *)cfg, B);
            if (!pe) continue;
            /* A 能通过单产生式链到达 B，所以 B 的所有非单产生式都可以成为 A 的产生式。 */
            for (int j = 0; j < pe->rhs_count; j++) {
                RHS *r = &pe->rhs_list[j];
                /* 跳过单产生式本身，只保留真正产生终结符/长右部的规则。 */
                if (r->count == 1 && sv_contains((StrVec *)&cfg->V, r->items[0]))
                    continue;
                cfg_add_rhs_to(&result, A, r);
            }
        }
    }

    /* 保留无产生式的原始非终结符 */
    for (int i = 0; i < cfg->V.count; i++)
        if (!cfg_find_prod(&result, cfg->V.items[i]))
            /* 如果某个非终结符最终没有非单产生式，也先保留条目；
               后面的无用符号消除会清理不可达/非生成符号。 */
            cfg_add_prod(&result, cfg->V.items[i]);

    result.S = strdup(cfg->S);
    cfg_recompute_vt(&result);

    for (int i = 0; i < n; i++) sv_free(&unit_pairs[i]);
    free(unit_pairs);
    return result;
}
