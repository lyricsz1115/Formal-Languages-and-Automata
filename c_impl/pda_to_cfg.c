/* pda_to_cfg.c — 由 PDA 构造等价 CFG */

#include "pda_to_cfg.h"
#include <stdio.h>

/* 生成非终结符 [q,X,p]：从状态 q、栈顶 X 出发，弹出 X 后到达状态 p。
   用逗号分隔三部分，避免 q/X/p 拼接后产生阅读歧义。 */
static char *make_nt(const char *q, const char *X, const char *p) {
    char *buf = malloc(strlen(q) + strlen(X) + strlen(p) + 6);  /* [ , , ] 和 \0 */
    sprintf(buf, "[%s,%s,%s]", q, X, p);
    return buf;
}

/* 枚举 Q^k 的所有状态序列，用于 push k>=2 时猜测每个栈符号被弹出的中间状态。 */
static void product_states(StrVec *Q, int k, char ****results, int *result_count) {
    int nq = Q->count;
    int total = 1;
    for (int i = 0; i < k; i++) total *= nq;

    *results = malloc(total * sizeof(char **));
    *result_count = total;

    for (int idx = 0; idx < total; idx++) {
        (*results)[idx] = malloc(k * sizeof(char *));
        int tmp = idx;
        for (int i = 0; i < k; i++) {
            /* 把 idx 当成 nq 进制数，逐位取状态下标。 */
            (*results)[idx][i] = Q->items[tmp % nq];
            tmp /= nq;
        }
    }
}

CFG pda_to_cfg(const PDA *pda) {
    CFG cfg;
    cfg_init(&cfg);

    int nq = pda->Q.count;
    int ng = pda->Gamma.count;

    /* 起始规则：空栈接受可在任意状态 p 弹出 z0，故 S -> [q0 z0 p] (枚举所有 p)。 */
    for (int pi = 0; pi < nq; pi++) {
        char *nt = make_nt(pda->q0, pda->z0, pda->Q.items[pi]);
        RHS r;
        rhs_init(&r);
        rhs_push_sym(&r, nt);
        cfg_add_rhs_to(&cfg, "S", &r);
        rhs_free(&r);
        free(nt);
    }

    /* 预建所有 [q X p] 条目，让构造阶段完整呈现标准形式(无用的后续会删)。 */
    for (int qi = 0; qi < nq; qi++) {
        for (int gi = 0; gi < ng; gi++) {
            for (int pi = 0; pi < nq; pi++) {
                char *nt = make_nt(pda->Q.items[qi], pda->Gamma.items[gi],
                                   pda->Q.items[pi]);
                cfg_add_prod(&cfg, nt);
                free(nt);
            }
        }
    }

    for (int ti = 0; ti < pda->trans_count; ti++) {
        PDATrans *t = &pda->trans[ti];
        for (int tgi = 0; tgi < t->target_count; tgi++) {
            PDATarget *tg = &t->targets[tgi];
            const char *a = t->input;  /* "" 表示 ε */

            if (tg->push_str.count == 0) {
                /* pop: δ(q,a,X)=(r,ε)  =>  [qXr] -> a (a 为空则为 ε)。 */
                char *nt = make_nt(t->state, t->stack_top, tg->next_state);
                RHS r;
                rhs_init(&r);
                if (strlen(a) > 0) rhs_push_sym(&r, a);
                cfg_add_rhs_to(&cfg, nt, &r);
                rhs_free(&r);
                free(nt);
            } else if (tg->push_str.count == 1) {
                /* push 1: δ(q,a,X)=(r,Y)  =>  [qXp] -> a [rYp]，枚举所有 p。 */
                for (int pi = 0; pi < nq; pi++) {
                    char *nt    = make_nt(t->state, t->stack_top, pda->Q.items[pi]);
                    char *nt2   = make_nt(tg->next_state, tg->push_str.items[0],
                                          pda->Q.items[pi]);
                    RHS r;
                    rhs_init(&r);
                    if (strlen(a) > 0) rhs_push_sym(&r, a);
                    rhs_push_sym(&r, nt2);
                    cfg_add_rhs_to(&cfg, nt, &r);
                    rhs_free(&r);
                    free(nt);
                    free(nt2);
                }
            } else {
                /* push k>=2: δ(q,a,X)=(r,Y1..Yk)，枚举中间状态 p1..pk，生成
                   [qXpk] -> a [rY1p1][p1Y2p2]...[p(k-1)Ykpk]。 */
                int k = tg->push_str.count;
                char ***state_seqs;
                int seq_count;
                product_states((StrVec *)&pda->Q, k, &state_seqs, &seq_count);

                for (int si = 0; si < seq_count; si++) {
                    RHS r;
                    rhs_init(&r);
                    if (strlen(a) > 0) rhs_push_sym(&r, a);

                    const char *prev_state = tg->next_state;
                    for (int i = 0; i < k; i++) {
                        const char *next_state = state_seqs[si][i];
                        char *nt_sub = make_nt(prev_state, tg->push_str.items[i],
                                               next_state);
                        rhs_push_sym(&r, nt_sub);
                        free(nt_sub);
                        prev_state = next_state;
                    }

                    /* prev_state 已是最后一个中间状态 pk，左部即 [q X pk]。 */
                    char *nt = make_nt(t->state, t->stack_top, prev_state);
                    cfg_add_rhs_to(&cfg, nt, &r);
                    rhs_free(&r);
                    free(nt);
                }

                for (int si = 0; si < seq_count; si++)
                    free(state_seqs[si]);
                free(state_seqs);
            }
        }
    }

    cfg.S = strdup("S");
    cfg_recompute_vt(&cfg);  /* 交给 transform_cfg 做 ε/unit/useless 化简 */
    return cfg;
}
