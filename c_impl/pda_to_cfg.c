/* pda_to_cfg.c — 由 PDA 构造等价 CFG */

#include "pda_to_cfg.h"
#include <stdio.h>

/* 生成 [qXp] 格式的非终结符。
   语义：从状态 q 出发，栈顶为 X，经过若干输入后弹出 X 并到达状态 p。 */
static char *make_nt(const char *q, const char *X, const char *p) {
    /* 方括号、三个符号和字符串结尾符共需要额外 4 个字符空间：
       '[' + ']' + '\0'，中间直接拼接 q/X/p。 */
    char *buf = malloc(strlen(q) + strlen(X) + strlen(p) + 4);
    sprintf(buf, "[%s%s%s]", q, X, p);
    return buf;
}

/* 生成所有状态的笛卡尔积序列 (用于 push k>=2 的情况)。
   当一次转移把 X 替换为 Y1...Yk 时，需要猜测 k 个栈符号分别在哪些
   中间状态被弹出，因此要枚举 Q^k 的所有状态序列。 */
static void product_states(StrVec *Q, int k, char ****results, int *result_count) {
    int nq = Q->count;
    int total = 1;
    /* 总组合数为 |Q|^k。作业样例状态数较少，直接枚举即可。 */
    for (int i = 0; i < k; i++) total *= nq;

    *results = malloc(total * sizeof(char **));
    *result_count = total;

    for (int idx = 0; idx < total; idx++) {
        (*results)[idx] = malloc(k * sizeof(char *));
        int tmp = idx;
        for (int i = 0; i < k; i++) {
            /* 把 idx 当成 nq 进制数，依次取每一位作为状态下标。 */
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

    /* 起始规则：空栈接受的 PDA 可以在任意状态 p 弹出栈底符号 z0，
       因此 S 需要连接到所有 [q0 z0 p]。无用状态会在后续 CFG 化简中删掉。 */
    for (int pi = 0; pi < nq; pi++) {
        char *nt = make_nt(pda->q0, pda->z0, pda->Q.items[pi]);
        RHS r;
        rhs_init(&r);
        rhs_push_sym(&r, nt);
        cfg_add_rhs_to(&cfg, "S", &r);
        rhs_free(&r);
        free(nt);
    }

    /* 为所有 [q X p] 预创建产生式条目。
       即使某些非终结符最后没有右部，也能在构造阶段完整呈现标准形式。 */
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

    /* 处理所有转移 */
    for (int ti = 0; ti < pda->trans_count; ti++) {
        PDATrans *t = &pda->trans[ti];
        for (int tgi = 0; tgi < t->target_count; tgi++) {
            PDATarget *tg = &t->targets[tgi];
            const char *a = t->input;  /* 输入符号 ("" = ε) */

            if (tg->push_str.count == 0) {
                /* pop: δ(q, a, X)=(r, ε)
                   读入 a 后直接弹出 X，所以 [qXr] -> a；若 a 为空则为 epsilon。 */
                char *nt = make_nt(t->state, t->stack_top, tg->next_state);
                RHS r;
                rhs_init(&r);
                /* 输入符号非空时，CFG 右部先放这个终结符；
                   epsilon 输入时右部保持空，表示 epsilon 产生式。 */
                if (strlen(a) > 0) rhs_push_sym(&r, a);
                /* else: ε (r.count==0) */
                cfg_add_rhs_to(&cfg, nt, &r);
                rhs_free(&r);
                free(nt);
            } else if (tg->push_str.count == 1) {
                /* push 1: δ(q, a, X)=(r, Y)
                   若 Y 最终在状态 p 被弹出，则 [qXp] -> a [rYp]。 */
                for (int pi = 0; pi < nq; pi++) {
                    /* p 是“压入的 Y 被最终弹出后到达的状态”，需要枚举所有可能状态。 */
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
                /* push k>=2: δ(q, a, X)=(r, Y1...Yk)
                   枚举中间状态 p1...pk，生成：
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
                        /* 第 i 个被压入的栈符号，从 prev_state 开始处理，
                           在 next_state 时完成弹出。 */
                        char *nt_sub = make_nt(prev_state, tg->push_str.items[i],
                                               next_state);
                        rhs_push_sym(&r, nt_sub);
                        free(nt_sub);
                        prev_state = next_state;
                    }

                    char *nt = make_nt(t->state, t->stack_top, prev_state);
                    /* prev_state 此时等于最后一个中间状态 pk，
                       因此左部是 [q X pk]。 */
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
    /* 构造阶段会产生很多暂时无用的 [qXp]，这里先重算 V/T，
       再交给 transform_cfg 做 epsilon/unit/useless 化简。 */
    cfg_recompute_vt(&cfg);
    return cfg;
}
