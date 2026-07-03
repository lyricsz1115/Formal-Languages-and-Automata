/* test_task1.c — 测试任务一: CFG 变换算法 */

#include "cfg.h"
#include "transform.h"

/* 条件不成立就打印原因并返回 1（失败），与 test_extra.c 的风格一致。 */
#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("  ✗ 失败: %s\n", msg); return 1; } \
} while(0)

static CFG build_test_grammar(void) {
    /* 作业要求中的任务一样例。该文法同时包含：
       A->epsilon、S->B 单产生式、C->ddC 非生成符号。
       因此能一次验证三步变换是否串联正确。

       S → a | bA | B | ccD
       A → abB | ε
       B → aA
       C → ddC
       D → ddd */
    CFG cfg;
    cfg_init(&cfg);
    cfg.S = strdup("S");

    /* 先显式创建所有左部，保证原文法的非终结符集合完整；
       即使某个符号后续被判定为无用，也能在初始输出中看到。 */
    cfg_add_prod(&cfg, "S");
    cfg_add_prod(&cfg, "A");
    cfg_add_prod(&cfg, "B");
    cfg_add_prod(&cfg, "C");
    cfg_add_prod(&cfg, "D");

    /* S 的四个候选右部：a、bA、B、ccD。 */
    RHS r1; rhs_init(&r1); rhs_push_sym(&r1, "a");
    cfg_add_rhs_to(&cfg, "S", &r1); rhs_free(&r1);

    RHS r2; rhs_init(&r2); rhs_push_sym(&r2, "b"); rhs_push_sym(&r2, "A");
    cfg_add_rhs_to(&cfg, "S", &r2); rhs_free(&r2);

    RHS r3; rhs_init(&r3); rhs_push_sym(&r3, "B");
    cfg_add_rhs_to(&cfg, "S", &r3); rhs_free(&r3);

    RHS r4; rhs_init(&r4);
    rhs_push_sym(&r4, "c"); rhs_push_sym(&r4, "c"); rhs_push_sym(&r4, "D");
    cfg_add_rhs_to(&cfg, "S", &r4); rhs_free(&r4);

    /* A 含有 epsilon 产生式，是第一步消除 epsilon 的测试点。 */
    RHS r5; rhs_init(&r5); rhs_push_sym(&r5, "a"); rhs_push_sym(&r5, "b");
    rhs_push_sym(&r5, "B");
    cfg_add_rhs_to(&cfg, "A", &r5); rhs_free(&r5);

    RHS r6; rhs_init(&r6); /* ε */
    cfg_add_rhs_to(&cfg, "A", &r6); rhs_free(&r6);

    /* B -> aA 会因为 A 可空而在 epsilon 消除后产生 B -> a。 */
    RHS r7; rhs_init(&r7); rhs_push_sym(&r7, "a"); rhs_push_sym(&r7, "A");
    cfg_add_rhs_to(&cfg, "B", &r7); rhs_free(&r7);

    /* C -> ddC 没有终止出口，是非生成符号，应被无用符号消除。 */
    RHS r8; rhs_init(&r8); rhs_push_sym(&r8, "d"); rhs_push_sym(&r8, "d");
    rhs_push_sym(&r8, "C");
    cfg_add_rhs_to(&cfg, "C", &r8); rhs_free(&r8);

    /* D -> ddd 是有用符号，用来验证 ccD 这条分支不会被误删。 */
    RHS r9; rhs_init(&r9); rhs_push_sym(&r9, "d"); rhs_push_sym(&r9, "d");
    rhs_push_sym(&r9, "d");
    cfg_add_rhs_to(&cfg, "D", &r9); rhs_free(&r9);

    cfg_recompute_vt(&cfg);
    return cfg;
}

/* 验证结构性质而非比较输出顺序：去重/遍历顺序变化时仍能稳定判定正确性。
   返回 0 表示全部通过，返回 1 表示有一项不满足。 */
static int verify(const CFG *cfg) {
    for (int i = 0; i < cfg->prod_count; i++)
        for (int j = 0; j < cfg->prods[i].rhs_count; j++)
            CHECK(!rhs_is_epsilon(&cfg->prods[i].rhs_list[j]), "应无 ε 产生式");

    for (int i = 0; i < cfg->prod_count; i++)
        for (int j = 0; j < cfg->prods[i].rhs_count; j++) {
            RHS *r = &cfg->prods[i].rhs_list[j];
            CHECK(!(r->count == 1 && sv_contains((StrVec *)&cfg->V, r->items[0])),
                  "应无单产生式");
        }

    CHECK(!sv_contains((StrVec *)&cfg->V, "C"), "无用符号 C 应被消除");

    printf("\n ✓ 所有验证通过: 最终文法不含 ε产生式、单产生式、无用符号\n");
    return 0;
}

int test_task1_main(void) {
    print_subsection("测试任务一: 上下文无关文法变换算法");

    CFG cfg = build_test_grammar();
    CFG result = transform_cfg(&cfg, true);

    print_subsection("变换完成 - 最终结果");
    cfg_print(&result, "最终 CFG");

    int rc = verify(&result);

    cfg_free(&cfg);
    cfg_free(&result);
    return rc;
}
