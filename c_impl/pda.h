/* pda.h — 下推自动机 (PDA) */

#ifndef PDA_H
#define PDA_H

#include "common.h"

/* 一个转移键可对应多个目标，表示非确定性，例如 δ(q,a,X)={(p,Y),(r,ε)}。 */
typedef struct {
    char  *next_state;
    StrVec push_str;   /* 压回栈的符号串，count==0 表示 ε (只弹不压) */
} PDATarget;

typedef struct {
    char *state;
    char *input;          /* "" 表示 ε 转移 */
    char *stack_top;
    PDATarget *targets;
    int target_count;
    int target_cap;
} PDATrans;

typedef struct {
    StrVec Q;
    StrVec Sigma;
    StrVec Gamma;
    PDATrans *trans;
    int trans_count;
    int trans_cap;
    char *q0;
    char *z0;
    StrVec F;         /* 终态集；本实验 F 为空，按空栈接受 */
} PDA;

void pda_init(PDA *pda);
void pda_free(PDA *pda);

/* 添加一条转移。push 符号已分好词，用 push_syms/push_count 传入，
   push_count==0 表示压入 ε。调用者负责过滤掉 ε 记号。 */
void pda_add_trans(PDA *pda, const char *state, const char *input,
                   const char *stack_top, const char *next_state,
                   const char **push_syms, int push_count);

void pda_print(const PDA *pda, const char *title);

PDATrans *pda_find_trans(PDA *pda, const char *state,
                         const char *input, const char *stack_top);

#endif
