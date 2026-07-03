/* epsilon.c — 消除ε产生式算法 */

#include "epsilon.h"
#include <stdlib.h>

/* 求所有可空非终结符：先收集直接推出 ε 的左部，再迭代
   若某产生式右部符号全部可空，则其左部也可空。 */
static void find_nullable(const CFG *cfg, StrVec *nullable) {
    sv_init(nullable);
    bool changed;

    for (int i = 0; i < cfg->prod_count; i++) {
        for (int j = 0; j < cfg->prods[i].rhs_count; j++) {
            if (rhs_is_epsilon(&cfg->prods[i].rhs_list[j])) {
                sv_push_unique(nullable, cfg->prods[i].lhs);
                break;
            }
        }
    }

    do {
        changed = false;
        for (int i = 0; i < cfg->prod_count; i++) {
            if (sv_contains(nullable, cfg->prods[i].lhs)) continue;
            for (int j = 0; j < cfg->prods[i].rhs_count; j++) {
                RHS *r = &cfg->prods[i].rhs_list[j];
                if (r->count == 0) continue;
                bool all_nullable = true;
                for (int k = 0; k < r->count; k++) {
                    if (!sv_contains(nullable, r->items[k])) {
                        all_nullable = false;
                        break;
                    }
                }
                if (all_nullable) {
                    sv_push_unique(nullable, cfg->prods[i].lhs);
                    changed = true;
                    break;
                }
            }
        }
    } while (changed);
}

CFG eliminate_epsilon(const CFG *cfg) {
    CFG result;
    cfg_init(&result);

    StrVec nullable;
    find_nullable(cfg, &nullable);

    /* 对每个产生式枚举可空位置的"保留/删除"组合。
       如 A->BCD 且 B、D 可空，生成 A->BCD | CD | BC | C。 */
    for (int i = 0; i < cfg->prod_count; i++) {
        ProdEntry *pe = &cfg->prods[i];
        for (int j = 0; j < pe->rhs_count; j++) {
            RHS *r = &pe->rhs_list[j];
            if (rhs_is_epsilon(r)) continue;

            int nullable_pos[64];
            int k = 0;
            for (int m = 0; m < r->count; m++) {
                if (sv_contains(&nullable, r->items[m]))
                    nullable_pos[k++] = m;
            }

            /* 用 bit mask 枚举可空位置的子集，为 1 的位置删除。 */
            int total = 1 << k;
            for (int mask = 0; mask < total; mask++) {
                RHS new_rhs;
                rhs_init(&new_rhs);
                for (int m = 0; m < r->count; m++) {
                    bool skip = false;
                    for (int b = 0; b < k; b++) {
                        if (nullable_pos[b] == m && (mask & (1 << b))) {
                            skip = true;
                            break;
                        }
                    }
                    if (!skip) rhs_push_sym(&new_rhs, r->items[m]);
                }
                /* 不保留新产生的 ε；空串由下面的新开始符号统一处理。 */
                if (new_rhs.count > 0)
                    cfg_add_rhs_to(&result, pe->lhs, &new_rhs);
                rhs_free(&new_rhs);
            }
        }
    }

    /* 保留只含 ε 产生式、暂时没有右部的非终结符，留给无用符号消除阶段决定。 */
    for (int i = 0; i < cfg->prod_count; i++) {
        if (!cfg_find_prod(&result, cfg->prods[i].lhs))
            cfg_add_prod(&result, cfg->prods[i].lhs);
    }

    /* 开始符号可空时引入新开始符号 S' → S | ε，单独保留语言中的空串。 */
    if (sv_contains(&nullable, cfg->S)) {
        char new_S[256];
        snprintf(new_S, sizeof(new_S), "%s'", cfg->S);
        while (cfg_find_prod(&result, new_S)) {
            /* 撞名就继续追加撇号。 */
            int len = strlen(new_S);
            if (len + 2 < (int)sizeof(new_S)) {
                new_S[len] = '\'';
                new_S[len + 1] = '\0';
            }
        }
        result.S = strdup(new_S);
        RHS r1, r2;
        rhs_init(&r1); rhs_push_sym(&r1, cfg->S);
        rhs_init(&r2); /* ε */
        cfg_add_rhs_to(&result, new_S, &r1);
        cfg_add_rhs_to(&result, new_S, &r2);
        rhs_free(&r1); rhs_free(&r2);
    } else {
        result.S = strdup(cfg->S);
    }

    cfg_recompute_vt(&result);
    sv_free(&nullable);
    return result;
}
