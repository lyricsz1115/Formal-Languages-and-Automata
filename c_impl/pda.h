/* pda.h — 下推自动机 (PDA) */

#ifndef PDA_H
#define PDA_H

#include "common.h"

/* 转移目标: (next_state, push_string)
   PDA 的一个转移键可能对应多个目标，表示非确定性。
   例如 δ(q, a, X) = {(p, Y), (r, ε)} 会保存两个 PDATarget。 */
typedef struct {
    char  *next_state; /* 转移后的状态 */
    StrVec push_str;   /* 压回栈的符号串；count==0 表示 epsilon，即只弹出不压入 */
} PDATarget;

/* 转移表的键: (state, input, stack_top)
   state: 当前状态
   input: 当前读取的输入符号，空字符串 "" 表示 epsilon 输入
   stack_top: 当前栈顶符号 */
typedef struct {
    char *state;          /* 当前状态 */
    char *input;          /* 输入符号，"" 表示 epsilon 转移 */
    char *stack_top;      /* 栈顶符号 */
    PDATarget *targets;   /* 该键对应的所有可能目标 */
    int target_count;     /* 目标数量 */
    int target_cap;       /* targets 数组容量 */
} PDATrans;

typedef struct {
    StrVec Q;         /* 状态集 */
    StrVec Sigma;     /* 输入字母表 */
    StrVec Gamma;     /* 栈字母表 */
    PDATrans *trans;  /* 转移表 */
    int trans_count;
    int trans_cap;
    char *q0;         /* 初态 */
    char *z0;         /* 栈底符号 */
    StrVec F;         /* 终态集；本实验 F 为空，表示按空栈接受 */
} PDA;

void pda_init(PDA *pda);
void pda_free(PDA *pda);
void pda_add_trans(PDA *pda, const char *state, const char *input,
                   const char *stack_top, const char *next_state,
                   const char *push_str);
void pda_print(const PDA *pda, const char *title);

/* 获取指定转移的所有目标, 返回匹配的 PDATrans* 或 NULL */
PDATrans *pda_find_trans(PDA *pda, const char *state,
                         const char *input, const char *stack_top);

#endif
