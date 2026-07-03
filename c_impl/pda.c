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

void pda_add_trans(PDA *pda, const char *state, const char *input,
                   const char *stack_top, const char *next_state,
                   const char **push_syms, int push_count) {
    /* 相同 (state, input, stack_top) 的转移合并到一个表项，
       targets 数组表示非确定性分支。 */
    PDATrans *t = pda_find_trans(pda, state, input, stack_top);
    if (!t) {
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
        t->target_cap = t->target_cap ? t->target_cap * 2 : 4;
        t->targets = realloc(t->targets, t->target_cap * sizeof(PDATarget));
    }
    PDATarget *tg = &t->targets[t->target_count++];
    tg->next_state = strdup(next_state);
    sv_init(&tg->push_str);
    for (int i = 0; i < push_count; i++)
        sv_push(&tg->push_str, push_syms[i]);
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
