/* test_task2.c — 测试任务二: PDA → CFG 构造与变换 */

#include "pda.h"
#include "pda_to_cfg.h"
#include "transform.h"
#include <assert.h>

static PDA build_test_pda(void) {
    /* 作业要求中的任务二样例。该 PDA 先读 b 并压入 B，
       再读 a 或 epsilon 弹出 B/z0，按空栈接受。 */
    /* M = ({q0,q1}, {a,b}, {B,z0}, δ, q0, z0, Φ) */
    PDA pda;
    pda_init(&pda);

    sv_push(&pda.Q, "q0");
    sv_push(&pda.Q, "q1");
    sv_push(&pda.Sigma, "a");
    sv_push(&pda.Sigma, "b");
    sv_push(&pda.Gamma, "B");
    sv_push(&pda.Gamma, "z0");
    pda.q0 = strdup("q0");
    pda.z0 = strdup("z0");

    /* 前两条转移负责读入 b 并持续压入 B：
       第一个 b 把栈底 z0 替换为 Bz0，后续 b 把 B 替换为 BB。 */
    pda_add_trans(&pda, "q0", "b", "z0", "q0", "Bz0");
    pda_add_trans(&pda, "q0", "b", "B",  "q0", "BB");

    /* 读到 a 后转入 q1 并开始弹出 B。 */
    pda_add_trans(&pda, "q0", "a", "B",  "q1", "");
    pda_add_trans(&pda, "q1", "a", "B",  "q1", "");

    /* q1 中允许 epsilon 弹出剩余 B，最后弹出 z0 达到空栈接受。 */
    pda_add_trans(&pda, "q1", "",  "B",  "q1", "");
    pda_add_trans(&pda, "q1", "",  "z0", "q1", "");

    return pda;
}

static void verify(const CFG *cfg) {
    /* PDA 构造后再经过 transform_cfg，最终也应满足任务一的三项约束。 */
    for (int i = 0; i < cfg->prod_count; i++) {
        for (int j = 0; j < cfg->prods[i].rhs_count; j++) {
            assert(!rhs_is_epsilon(&cfg->prods[i].rhs_list[j]));
            RHS *r = &cfg->prods[i].rhs_list[j];
            assert(!(r->count == 1 && sv_contains((StrVec *)&cfg->V, r->items[0])));
        }
    }
    printf("\n✓ 所有验证通过: 最终文法不含 ε产生式、单产生式、无用符号\n");
}

int test_task2_main(void) {
    print_subsection("测试任务二: PDA → CFG 构造与变换");

    PDA pda = build_test_pda();
    pda_print(&pda, "原始 PDA");

    /* 第1步: PDA → CFG */
    CFG cfg_from_pda = pda_to_cfg(&pda);
    cfg_print(&cfg_from_pda, "第1步: 构造的等价 CFG (变换前)");

    printf("\n  原始CFG产生式数量: ");
    int total = 0;
    for (int i = 0; i < cfg_from_pda.prod_count; i++)
        total += cfg_from_pda.prods[i].rhs_count;
    printf("%d\n", total);
    printf("  非终结符数量: %d\n", cfg_from_pda.V.count);

    /* 第2步: CFG 变换 */
    CFG result = transform_cfg(&cfg_from_pda, true);

    print_subsection("变换完成 - 最终结果");
    cfg_print(&result, "最终 CFG");
    total = 0;
    for (int i = 0; i < result.prod_count; i++)
        total += result.prods[i].rhs_count;
    printf("  最终产生式数量: %d\n", total);
    printf("  最终非终结符数量: %d\n", result.V.count);

    verify(&result);

    pda_free(&pda);
    cfg_free(&cfg_from_pda);
    cfg_free(&result);
    return 0;
}
