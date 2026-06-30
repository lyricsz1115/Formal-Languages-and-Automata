/* pda.c — PDA 实现 */

#include "pda.h"

void pda_init(PDA *pda) {
    sv_init(&pda->Q);
    sv_init(&pda->Sigma);
    sv_init(&pda->Gamma);
    pda->trans = NULL;
    pda->trans_count = 0;
    pda->trans_cap = 0;
    pda->q0 = NULL;
    pda->z0 = NULL;
    sv_init(&pda->F);
}

void pda_free(PDA *pda) {
    /* PDA 中有多层动态内存：
       集合 Q/Sigma/Gamma/F、转移键、每个转移目标、以及 push_str。 */
    sv_free(&pda->Q);
    sv_free(&pda->Sigma);
    sv_free(&pda->Gamma);
    for (int i = 0; i < pda->trans_count; i++) {
        free(pda->trans[i].state);
        free(pda->trans[i].input);
        free(pda->trans[i].stack_top);
        for (int j = 0; j < pda->trans[i].target_count; j++) {
            free(pda->trans[i].targets[j].next_state);
            sv_free(&pda->trans[i].targets[j].push_str);
        }
        free(pda->trans[i].targets);
    }
    free(pda->trans);
    free(pda->q0);
    free(pda->z0);
    sv_free(&pda->F);
    pda_init(pda);
}

/* 使用 Gamma 符号表解析 push_str, 将符号列表存入 tg->push_str。
   采用最长匹配是为了正确解析 z0 这类多字符栈符号，例如 Bz0
   应被拆成 B、z0，而不是 B、z、0。 */
static void parse_push_str(PDATarget *tg, const char *push_str, StrVec *Gamma) {
    sv_init(&tg->push_str);
    if (!push_str || !*push_str) return;

    int slen = strlen(push_str);
    int pos = 0;
    while (pos < slen) {
        /* 尝试匹配最长的 Gamma 符号 */
        int best_len = 0;
        const char *best_sym = NULL;
        for (int g = 0; g < Gamma->count; g++) {
            int glen = strlen(Gamma->items[g]);
            if (pos + glen <= slen && strncmp(push_str + pos, Gamma->items[g], glen) == 0) {
                if (glen > best_len) {
                    best_len = glen;
                    best_sym = Gamma->items[g];
                }
            }
        }
        if (best_sym) {
            /* 找到合法栈符号，按整个符号压入，而不是按字符拆分。 */
            sv_push(&tg->push_str, best_sym);
            pos += best_len;
        } else {
            /* 回退到单字符 */
            char sym[2] = {push_str[pos], '\0'};
            sv_push(&tg->push_str, sym);
            pos++;
        }
    }
}

void pda_add_trans(PDA *pda, const char *state, const char *input,
                   const char *stack_top, const char *next_state,
                   const char *push_str) {
    /* 相同 (state, input, stack_top) 的转移合并到同一个表项中，
       targets 数组表示 PDA 的非确定性分支。 */
    PDATrans *t = pda_find_trans(pda, state, input, stack_top);
    if (!t) {
        /* 第一次遇到该转移键，先创建一个新的转移表项。 */
        if (pda->trans_count >= pda->trans_cap) {
            pda->trans_cap = pda->trans_cap ? pda->trans_cap * 2 : 8;
            pda->trans = realloc(pda->trans, pda->trans_cap * sizeof(PDATrans));
        }
        t = &pda->trans[pda->trans_count++];
        t->state     = strdup(state);
        t->input     = strdup(input);
        t->stack_top = strdup(stack_top);
        t->targets   = NULL;
        t->target_count = 0;
        t->target_cap   = 0;
    }
    if (t->target_count >= t->target_cap) {
        /* 同一个转移键可能有多个目标，targets 也需要动态扩容。 */
        t->target_cap = t->target_cap ? t->target_cap * 2 : 4;
        t->targets = realloc(t->targets, t->target_cap * sizeof(PDATarget));
    }
    PDATarget *tg = &t->targets[t->target_count++];
    tg->next_state = strdup(next_state);
    parse_push_str(tg, push_str, &pda->Gamma);
}

PDATrans *pda_find_trans(PDA *pda, const char *state,
                         const char *input, const char *stack_top) {
    for (int i = 0; i < pda->trans_count; i++) {
        PDATrans *t = &pda->trans[i];
        if (strcmp(t->state, state) == 0 &&
            strcmp(t->input, input) == 0 &&
            strcmp(t->stack_top, stack_top) == 0)
            return t;
    }
    return NULL;
}

void pda_print(const PDA *pda, const char *title) {
    print_subsection(title);
    printf("状态集 Q: {");
    for (int i = 0; i < pda->Q.count; i++)
        printf("%s%s", i ? ", " : "", pda->Q.items[i]);
    printf("}\n");
    printf("输入字母表 Σ: {");
    for (int i = 0; i < pda->Sigma.count; i++)
        printf("%s%s", i ? ", " : "", pda->Sigma.items[i]);
    printf("}\n");
    printf("栈字母表 Γ: {");
    for (int i = 0; i < pda->Gamma.count; i++)
        printf("%s%s", i ? ", " : "", pda->Gamma.items[i]);
    printf("}\n");
    printf("初态 q0: %s\n", pda->q0);
    printf("栈底符号 z0: %s\n", pda->z0);
    if (pda->F.count == 0)
        printf("接受方式: 空栈接受\n");
    else {
        printf("终态集 F: {");
        for (int i = 0; i < pda->F.count; i++)
            printf("%s%s", i ? ", " : "", pda->F.items[i]);
        printf("}\n");
    }
    printf("转移函数 δ:\n");
    for (int i = 0; i < pda->trans_count; i++) {
        PDATrans *t = &pda->trans[i];
        for (int j = 0; j < t->target_count; j++) {
            PDATarget *tg = &t->targets[j];
            const char *in = (strlen(t->input) == 0) ? "ε" : t->input;
            printf("    δ(%s, %s, %s) = (%s, ", t->state, in, t->stack_top, tg->next_state);
            if (tg->push_str.count == 0) printf("ε");
            else for (int k = 0; k < tg->push_str.count; k++)
                printf("%s", tg->push_str.items[k]);
            printf(")\n");
        }
    }
}
