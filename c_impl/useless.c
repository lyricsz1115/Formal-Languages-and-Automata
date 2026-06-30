/* useless.c — 消除无用符号算法 */

#include "useless.h"

/* 找出所有生成符号。
   “生成”表示该符号可以推出纯终结符串。终结符天然生成，
   非终结符通过产生式右部全都生成来逐步加入集合。 */
static void find_generating(const CFG *cfg, StrVec *generating) {
    sv_init(generating);
    /* 所有终结符都是生成的 */
    sv_copy(generating, &cfg->T);
    /* generating 中同时存终结符和已确认可生成的非终结符，
       这样检查一个右部是否全可生成时只查一个集合。 */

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
                        /* 右部中存在不可生成符号，则该产生式不能证明左部可生成。 */
                        all_gen = false;
                        break;
                    }
                }
                if (all_gen) {
                    /* 找到一个完全可生成的右部，左部也可生成。 */
                    sv_push(generating, cfg->prods[i].lhs);
                    changed = true;
                    break;
                }
            }
        }
    } while (changed);
}

/* 找出从 S 可达的所有符号。
   只沿当前仍存在的产生式向右部扩展，最终未访问到的符号不可达。 */
static void find_reachable(const CFG *cfg, StrVec *reachable) {
    sv_init(reachable);
    sv_push(reachable, cfg->S);
    /* 从开始符号出发做类似图搜索的闭包扩展。 */

    bool changed;
    do {
        changed = false;
        for (int r_idx = 0; r_idx < reachable->count; r_idx++) {
            const char *sym = reachable->items[r_idx];
            ProdEntry *pe = cfg_find_prod((CFG *)cfg, sym);
            if (!pe) continue;
            for (int j = 0; j < pe->rhs_count; j++) {
                RHS *r = &pe->rhs_list[j];
                for (int k = 0; k < r->count; k++) {
                    if (!sv_contains(reachable, r->items[k])) {
                        /* 右部中出现的符号都可以从当前左部一步到达。 */
                        sv_push(reachable, r->items[k]);
                        changed = true;
                    }
                }
            }
        }
    } while (changed);
}

CFG eliminate_useless(const CFG *cfg) {
    /* 第1步: 消除非生成符号。
       必须先做这一步，否则不可达分析可能会把永远不能终止的符号也
       误当作“从 S 可达但有用”的符号保留下来。 */
    StrVec generating;
    find_generating(cfg, &generating);

    CFG after_gen;
    cfg_init(&after_gen);
    for (int i = 0; i < cfg->prod_count; i++) {
        if (!sv_contains(&generating, cfg->prods[i].lhs)) continue;
        /* 左部必须可生成，否则整个产生式一定无用。 */
        for (int j = 0; j < cfg->prods[i].rhs_count; j++) {
            RHS *r = &cfg->prods[i].rhs_list[j];
            bool all_gen = true;
            for (int k = 0; k < r->count; k++) {
                if (!sv_contains(&generating, r->items[k])) {
                    /* 右部包含非生成符号时，该产生式也无用。 */
                    all_gen = false;
                    break;
                }
            }
            if (all_gen) cfg_add_rhs_to(&after_gen, cfg->prods[i].lhs, r);
        }
    }
    after_gen.S = strdup(cfg->S);
    cfg_recompute_vt(&after_gen);

    /* 第2步: 在只含生成符号的文法上，再消除从开始符号不可达的部分。 */
    StrVec reachable;
    find_reachable(&after_gen, &reachable);

    CFG result;
    cfg_init(&result);
    for (int i = 0; i < after_gen.prod_count; i++) {
        if (!sv_contains(&reachable, after_gen.prods[i].lhs)) continue;
        /* 只复制从开始符号可达的左部及其产生式。 */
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
