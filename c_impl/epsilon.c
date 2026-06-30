/* epsilon.c — 消除ε产生式算法 */

#include "epsilon.h"
#include <stdlib.h>

/* 找出所有可空的非终结符。
   先收集直接推出 epsilon 的左部，再用不动点迭代处理 A=>BC、
   B/C 都可空时 A 也可空的间接情况。 */
static void find_nullable(const CFG *cfg, StrVec *nullable) {
    sv_init(nullable);
    bool changed;

    /* 直接有 ε 产生式的 */
    for (int i = 0; i < cfg->prod_count; i++) {
        for (int j = 0; j < cfg->prods[i].rhs_count; j++) {
            if (rhs_is_epsilon(&cfg->prods[i].rhs_list[j])) {
                /* A -> epsilon，说明 A 可以直接变空。 */
                sv_push_unique(nullable, cfg->prods[i].lhs);
                break;
            }
        }
    }

    /* 迭代直到不动点 */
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
                        /* 只要右部有一个符号不能变空，该右部就不能整体变空。 */
                        all_nullable = false;
                        break;
                    }
                }
                if (all_nullable) {
                    /* 找到 A -> X1 X2 ... Xn 且每个 Xi 都可空，
                       因此 A 也加入 nullable。 */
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
    /* nullable 保存所有可空非终结符，是后续生成变体的依据。 */

    /* 对每个产生式生成变体：如果右部某些位置是可空非终结符，
       枚举“保留/删除”这些位置的所有组合。例如 A->BCD 且 B、D
       可空时，需要生成 A->BCD、A->CD、A->BC、A->C。 */
    for (int i = 0; i < cfg->prod_count; i++) {
        ProdEntry *pe = &cfg->prods[i];
        for (int j = 0; j < pe->rhs_count; j++) {
            RHS *r = &pe->rhs_list[j];
            if (rhs_is_epsilon(r)) continue;  /* 跳过 ε */

            /* 收集可空位置 */
            int nullable_pos[64];
            int k = 0;
            for (int m = 0; m < r->count; m++) {
                if (sv_contains(&nullable, r->items[m]))
                    /* 只记录右部中“可删除”的位置，终结符和不可空非终结符不能删。 */
                    nullable_pos[k++] = m;
            }

            /* 用 bit mask 枚举可空位置的子集，mask 中为 1 的位置被删除。 */
            int total = 1 << k;
            for (int mask = 0; mask < total; mask++) {
                RHS new_rhs;
                rhs_init(&new_rhs);
                for (int m = 0; m < r->count; m++) {
                    bool skip = false;
                    for (int b = 0; b < k; b++) {
                        if (nullable_pos[b] == m && (mask & (1 << b))) {
                            /* mask 的第 b 位为 1，表示删除 nullable_pos[b] 位置的符号。 */
                            skip = true;
                            break;
                        }
                    }
                    if (!skip) rhs_push_sym(&new_rhs, r->items[m]);
                }
                /* 普通 epsilon 规则不保留；若开始符号本身可空，后面
                   会用新开始符号单独保留语言中的空串。 */
                if (new_rhs.count > 0)
                    cfg_add_rhs_to(&result, pe->lhs, &new_rhs);
                rhs_free(&new_rhs);
            }
        }
    }

    /* 保留无产生式的原始非终结符 */
    for (int i = 0; i < cfg->prod_count; i++) {
        if (!cfg_find_prod(&result, cfg->prods[i].lhs))
            /* 有些非终结符可能只包含 epsilon 产生式，删除后暂时没有 RHS；
               先保留左部，后续无用符号消除阶段再决定是否删掉。 */
            cfg_add_prod(&result, cfg->prods[i].lhs);
    }

    /* 如果开始符号可空, 添加新开始符号。
       这一步保留原语言中的 epsilon，同时避免原开始符号出现在右部时
       产生循环上的歧义；这是消除 epsilon 产生式的标准特殊处理。 */
    if (sv_contains(&nullable, cfg->S)) {
        char new_S[256];
        snprintf(new_S, sizeof(new_S), "%s'", cfg->S);
        while (cfg_find_prod(&result, new_S)) {
            /* 避免新开始符号名和已有非终结符冲突，冲突就继续追加撇号。 */
            int len = strlen(new_S);
            if (len + 2 < (int)sizeof(new_S)) {
                new_S[len] = '\'';
                new_S[len + 1] = '\0';
            }
        }
        result.S = strdup(new_S);
        /* S' → S | ε */
        RHS r1, r2;
        rhs_init(&r1); rhs_push_sym(&r1, cfg->S);
        rhs_init(&r2); /* ε */
        /* S' -> S 保留原开始符号能推出的所有非空串；
           S' -> epsilon 单独保留原语言中的空串。 */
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
