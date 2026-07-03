/* useless.c — 消除无用符号算法 */

#include "useless.h"

/* 求生成符号集：能推出纯终结符串的符号。终结符天然生成，
   非终结符若有某个右部全部生成则它也生成，不动点迭代到收敛。 */
static void find_generating(const CFG *cfg, StrVec *generating) {
    sv_init(generating);
    sv_copy(generating, &cfg->T);  /* 终结符和已确认生成的非终结符共用一个集合 */

    bool changed;
    do {
        changed = false;
        for (int i = 0; i < cfg->prod_count; i++) {
            if (sv_contains(generating, cfg->prods[i].lhs)) continue;
            for (int j = 0; j < cfg->prods[i].rhs_count; j++) {
                RHS *r = &cfg->prods[i].rhs_list[j];
                if (r->count == 0) continue;
                bool all_gen = true;
                for (int k = 0; k < r->count; k++) {
                    if (!sv_contains(generating, r->items[k])) {
                        all_gen = false;
                        break;
                    }
                }
                if (all_gen) {
                    sv_push(generating, cfg->prods[i].lhs);
                    changed = true;
                    break;
                }
            }
        }
    } while (changed);
}

/* 从 S 出发做闭包扩展，求可达符号集。
   reachable 同时充当工作表：新加入的符号会被后续迭代继续展开，
   所以一趟遍历就能到达闭包，不需要反复扫描。 */
static void find_reachable(const CFG *cfg, StrVec *reachable) {
    sv_init(reachable);
    sv_push(reachable, cfg->S);

    for (int r_idx = 0; r_idx < reachable->count; r_idx++) {
        const char *sym = reachable->items[r_idx];
        ProdEntry *pe = cfg_find_prod((CFG *)cfg, sym);
        if (!pe) continue;
        for (int j = 0; j < pe->rhs_count; j++) {
            RHS *r = &pe->rhs_list[j];
            for (int k = 0; k < r->count; k++)
                sv_push_unique(reachable, r->items[k]);
        }
    }
}

CFG eliminate_useless(const CFG *cfg) {
    /* 必须先消非生成符号再消不可达，否则不可达分析会保留下永不终止的符号。 */
    StrVec generating;
    find_generating(cfg, &generating);

    CFG after_gen;
    cfg_init(&after_gen);
    for (int i = 0; i < cfg->prod_count; i++) {
        if (!sv_contains(&generating, cfg->prods[i].lhs)) continue;
        for (int j = 0; j < cfg->prods[i].rhs_count; j++) {
            RHS *r = &cfg->prods[i].rhs_list[j];
            bool all_gen = true;
            for (int k = 0; k < r->count; k++) {
                if (!sv_contains(&generating, r->items[k])) {
                    all_gen = false;
                    break;
                }
            }
            if (all_gen) cfg_add_rhs_to(&after_gen, cfg->prods[i].lhs, r);
        }
    }
    after_gen.S = strdup(cfg->S);
    cfg_recompute_vt(&after_gen);

    /* 在只剩生成符号的文法上，再删掉从 S 不可达的部分。 */
    StrVec reachable;
    find_reachable(&after_gen, &reachable);

    CFG result;
    cfg_init(&result);
    for (int i = 0; i < after_gen.prod_count; i++) {
        if (!sv_contains(&reachable, after_gen.prods[i].lhs)) continue;
        ProdEntry *pe = cfg_add_prod(&result, after_gen.prods[i].lhs);
        for (int j = 0; j < after_gen.prods[i].rhs_count; j++)
            pe_add_rhs(pe, &after_gen.prods[i].rhs_list[j]);
    }
    result.S = strdup(cfg->S);
    cfg_recompute_vt(&result);

    sv_free(&generating);
    sv_free(&reachable);
    cfg_free(&after_gen);
    return result;
}
