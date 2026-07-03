/* test_extra.c — 额外测试用例: 覆盖边界情况与模块单独测试 */

#include "cfg.h"
#include "pda.h"
#include "transform.h"
#include "pda_to_cfg.h"
#include "epsilon.h"
#include "unit.h"
#include "useless.h"
#include <string.h>

/* ================================================================
   辅助验证函数
   ================================================================ */

/* 检查整个文法中是否完全没有 epsilon 产生式。
   用于作业给定样例，因为样例语言不包含空串。 */
static bool has_no_epsilon(const CFG *cfg) {
    for (int i = 0; i < cfg->prod_count; i++)
        for (int j = 0; j < cfg->prods[i].rhs_count; j++)
            if (rhs_is_epsilon(&cfg->prods[i].rhs_list[j]))
                return false;
    return true;
}

/* 检查除开始符号外无 ε 产生式 (S' → ε 是允许的) */
static bool has_no_epsilon_except_S(const CFG *cfg) {
    for (int i = 0; i < cfg->prod_count; i++) {
        if (strcmp(cfg->prods[i].lhs, cfg->S) == 0) continue;
        for (int j = 0; j < cfg->prods[i].rhs_count; j++)
            if (rhs_is_epsilon(&cfg->prods[i].rhs_list[j]))
                return false;
    }
    return true;
}

/* 检查是否还存在 A -> B 这种右部长度为 1 且符号为非终结符的单产生式。 */
static bool has_no_unit(const CFG *cfg) {
    for (int i = 0; i < cfg->prod_count; i++)
        for (int j = 0; j < cfg->prods[i].rhs_count; j++) {
            RHS *r = &cfg->prods[i].rhs_list[j];
            if (r->count == 1 && sv_contains((StrVec *)&cfg->V, r->items[0]))
                return false;
        }
    return true;
}

static bool symbol_in_V(const CFG *cfg, const char *sym) {
    /* 测试中常用来判断某个无用/不可达非终结符是否已被删除。 */
    return sv_contains((StrVec *)&cfg->V, sym);
}

static int count_total_productions(const CFG *cfg) {
    /* 统计所有左部下面 RHS 的总数，用于展示 PDA 构造前后的规模变化。 */
    int total = 0;
    for (int i = 0; i < cfg->prod_count; i++)
        total += cfg->prods[i].rhs_count;
    return total;
}

#define CHECK(cond, msg) do { \
    if (!(cond)) { printf(" 失败: %s\n", msg); return 1; } \
} while(0)

/* 测试函数返回 0 表示成功，返回 1 表示失败；
   CHECK/PASS 宏让每个用例保持短小，失败时能直接打印原因。 */
#define PASS() do { printf(" 通过\n"); return 0; } while(0)

/* ================================================================
   任务一 测试用例 — CFG 变换
   ================================================================ */

/* T1-1: 实验要求的测试文法
   S → a | bA | B | ccD
   A → abB | ε
   B → aA
   C → ddC
   D → ddd
   验证: 无ε、无单产生式、无用符号C被消除 */
static int test_t1_required(void) {
    printf("\n  [T1-1] 实验要求文法 (综合测试)\n");

    CFG cfg;
    cfg_init(&cfg);
    cfg.S = strdup("S");
    cfg_add_prod(&cfg, "S");
    cfg_add_prod(&cfg, "A");
    cfg_add_prod(&cfg, "B");
    cfg_add_prod(&cfg, "C");
    cfg_add_prod(&cfg, "D");

    RHS r;
    /* ADD 宏用于快速添加普通产生式右部。
       注意：可变参数最后传入 NULL 作为哨兵，宏内部遇到 NULL 停止。 */
    #define ADD(lhs, ...) do { \
        rhs_init(&r); \
        const char *syms[] = {__VA_ARGS__, NULL}; \
        for (int _i = 0; syms[_i]; _i++) rhs_push_sym(&r, syms[_i]); \
        cfg_add_rhs_to(&cfg, lhs, &r); \
        rhs_free(&r); \
    } while(0)

    ADD("S", "a", NULL);
    ADD("S", "b", "A", NULL);
    ADD("S", "B", NULL);
    ADD("S", "c", "c", "D", NULL);
    ADD("A", "a", "b", "B", NULL);
    /* A → ε */  rhs_init(&r); cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);
    ADD("B", "a", "A", NULL);
    ADD("C", "d", "d", "C", NULL);
    ADD("D", "d", "d", "d", NULL);
    #undef ADD

    cfg_recompute_vt(&cfg);

    CFG result = transform_cfg(&cfg, false);
    cfg_print(&result, "T1-1 变换结果");

    CHECK(has_no_epsilon(&result), "应无 ε 产生式");
    CHECK(has_no_unit(&result), "应无单产生式");
    CHECK(!symbol_in_V(&result, "C"), "无用符号 C 应被消除");

    cfg_free(&cfg);
    cfg_free(&result);
    PASS();
}

/* T1-2: 只有 ε 产生式 + S 可空
   S → aA | ε
   A → b | ε
   期望: S' → S | ε, S → aA | a, A → b */
static int test_t1_epsilon_only(void) {
    printf("\n  [T1-2] S 可空的 ε 产生式文法\n");

    CFG cfg;
    cfg_init(&cfg);
    cfg.S = strdup("S");
    cfg_add_prod(&cfg, "S");
    cfg_add_prod(&cfg, "A");

    RHS r;
    rhs_init(&r); rhs_push_sym(&r, "a"); rhs_push_sym(&r, "A");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); /* S → ε */
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "b");
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);

    rhs_init(&r); /* A → ε */
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);

    cfg_recompute_vt(&cfg);

    CFG result = transform_cfg(&cfg, false);
    cfg_print(&result, "T1-2 变换结果");

    CHECK(has_no_epsilon_except_S(&result), "除 S' 外应无 ε 产生式");
    bool has_new_S = (strcmp(result.S, "S") != 0);
    CHECK(has_new_S, "S 可空时应引入新开始符号 S'");

    cfg_free(&cfg);
    cfg_free(&result);
    PASS();
}

/* T1-3: 单产生式链
   S → A
   A → B
   B → C
   C → c | d
   期望: S → c | d, 因为 A, B, C 从 S 不可达(经消除后) */
static int test_t1_unit_chain(void) {
    printf("\n  [T1-3] 单产生式链 (S→A→B→C→c|d)\n");

    CFG cfg;
    cfg_init(&cfg);
    cfg.S = strdup("S");
    cfg_add_prod(&cfg, "S");
    cfg_add_prod(&cfg, "A");
    cfg_add_prod(&cfg, "B");
    cfg_add_prod(&cfg, "C");

    RHS r;
    rhs_init(&r); rhs_push_sym(&r, "A");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "B");
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "C");
    cfg_add_rhs_to(&cfg, "B", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "c");
    cfg_add_rhs_to(&cfg, "C", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "d");
    cfg_add_rhs_to(&cfg, "C", &r); rhs_free(&r);

    cfg_recompute_vt(&cfg);

    CFG result = transform_cfg(&cfg, false);
    cfg_print(&result, "T1-3 变换结果");

    CHECK(has_no_unit(&result), "应无单产生式");
    CHECK(symbol_in_V(&result, "S"), "S 应在 V 中");

    cfg_free(&cfg);
    cfg_free(&result);
    PASS();
}

/* T1-4: 非生成符号 (non-generating)
   S → aS | A | b
   A → aA       ← 永不终止
   B → bB       ← 永不终止
   期望: A, B 被消除, S → aS | b */
static int test_t1_non_generating(void) {
    printf("\n  [T1-4] 非生成符号消除\n");

    CFG cfg;
    cfg_init(&cfg);
    cfg.S = strdup("S");
    cfg_add_prod(&cfg, "S");
    cfg_add_prod(&cfg, "A");
    cfg_add_prod(&cfg, "B");

    RHS r;
    rhs_init(&r); rhs_push_sym(&r, "a"); rhs_push_sym(&r, "S");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "A");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "b");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "a"); rhs_push_sym(&r, "A");
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "b"); rhs_push_sym(&r, "B");
    cfg_add_rhs_to(&cfg, "B", &r); rhs_free(&r);

    cfg_recompute_vt(&cfg);

    CFG result = transform_cfg(&cfg, false);
    cfg_print(&result, "T1-4 变换结果");

    CHECK(!symbol_in_V(&result, "A"), "非生成符号 A 应被消除");
    CHECK(!symbol_in_V(&result, "B"), "非生成符号 B 应被消除");
    CHECK(symbol_in_V(&result, "S"), "S 应保留");

    cfg_free(&cfg);
    cfg_free(&result);
    PASS();
}

/* T1-5: 不可达符号 (unreachable)
   S → aS | b
   A → aA | a   ← 从 S 不可达
   期望: A 被消除 */
static int test_t1_unreachable(void) {
    printf("\n  [T1-5] 不可达符号消除\n");

    CFG cfg;
    cfg_init(&cfg);
    cfg.S = strdup("S");
    cfg_add_prod(&cfg, "S");
    cfg_add_prod(&cfg, "A");

    RHS r;
    rhs_init(&r); rhs_push_sym(&r, "a"); rhs_push_sym(&r, "S");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "b");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "a"); rhs_push_sym(&r, "A");
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "a");
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);

    cfg_recompute_vt(&cfg);

    CFG result = transform_cfg(&cfg, false);
    cfg_print(&result, "T1-5 变换结果");

    CHECK(!symbol_in_V(&result, "A"), "不可达符号 A 应被消除");
    CHECK(symbol_in_V(&result, "S"), "S 应保留");

    cfg_free(&cfg);
    cfg_free(&result);
    PASS();
}

/* T1-6: 所有符号都可空
   S → A | B
   A → ε
   B → ε
   期望: 变换后 S' → S | ε, S → (无有用产生式, S本身无用...)
   实际上 S', S 都在。S 经过 epsilon 消除后 A→ε,B→ε 都被去除,
   S→A|B 变成 S→ (A和B没有任何非ε产生式,所以S没有产生式了)
   但 A和B被保留(空产生式集合),最终 useless 会把它们全消除。
   只留 S' → ε */
static int test_t1_all_nullable(void) {
    printf("\n  [T1-6] 所有非终结符可空\n");

    CFG cfg;
    cfg_init(&cfg);
    cfg.S = strdup("S");
    cfg_add_prod(&cfg, "S");
    cfg_add_prod(&cfg, "A");
    cfg_add_prod(&cfg, "B");

    RHS r;
    rhs_init(&r); rhs_push_sym(&r, "A");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "B");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); /* A → ε */
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);

    rhs_init(&r); /* B → ε */
    cfg_add_rhs_to(&cfg, "B", &r); rhs_free(&r);

    cfg_recompute_vt(&cfg);

    CFG result = transform_cfg(&cfg, false);
    cfg_print(&result, "T1-6 变换结果");

    CHECK(has_no_epsilon(&result), "应无 ε 产生式");
    /* 应引入新开始符号 */
    bool has_new_S = (strcmp(result.S, "S") != 0);
    CHECK(has_new_S, "应引入新开始符号 S'");

    cfg_free(&cfg);
    cfg_free(&result);
    PASS();
}

/* T1-7: 混合场景 — 同时有 ε、单产生式、无用符号
   S → A | bB
   A → B | ε
   B → C
   C → c
   D → dD      ← 非生成
   E → eE | e   ← 生成但不可达
   期望: D 消除(非生成), E 消除(不可达),
   S → c | bB (经过 ε→单产生式→无用符号) */
static int test_t1_mixed(void) {
    printf("\n  [T1-7] 混合场景 (ε+单产生式+无用符号)\n");

    CFG cfg;
    cfg_init(&cfg);
    cfg.S = strdup("S");
    cfg_add_prod(&cfg, "S");
    cfg_add_prod(&cfg, "A");
    cfg_add_prod(&cfg, "B");
    cfg_add_prod(&cfg, "C");
    cfg_add_prod(&cfg, "D");
    cfg_add_prod(&cfg, "E");

    RHS r;
    rhs_init(&r); rhs_push_sym(&r, "A");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "b"); rhs_push_sym(&r, "B");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "B");
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);

    rhs_init(&r); /* A → ε */
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "C");
    cfg_add_rhs_to(&cfg, "B", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "c");
    cfg_add_rhs_to(&cfg, "C", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "d"); rhs_push_sym(&r, "D");
    cfg_add_rhs_to(&cfg, "D", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "e"); rhs_push_sym(&r, "E");
    cfg_add_rhs_to(&cfg, "E", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "e");
    cfg_add_rhs_to(&cfg, "E", &r); rhs_free(&r);

    cfg_recompute_vt(&cfg);

    CFG result = transform_cfg(&cfg, false);
    cfg_print(&result, "T1-7 变换结果");

    CHECK(has_no_epsilon_except_S(&result), "除 S' 外应无 ε 产生式");
    CHECK(has_no_unit(&result), "应无单产生式");
    CHECK(!symbol_in_V(&result, "D"), "非生成符号 D 应被消除");
    CHECK(!symbol_in_V(&result, "E"), "不可达符号 E 应被消除");

    cfg_free(&cfg);
    cfg_free(&result);
    PASS();
}

/* ================================================================
   任务二 测试用例 — PDA → CFG 构造与变换
   ================================================================ */

/* T2-1: 实验要求的 PDA (识别 {bⁿaᵐ | n≥1, m≥1})
   M = ({q0,q1}, {a,b}, {B,z0}, δ, q0, z0, Φ)
   期望: 等价 CFG 变换后无 ε、无单产生式、无无用符号 */
static int test_t2_required(void) {
    printf("\n  [T2-1] 实验要求 PDA (bⁿaᵐ, n≥1,m≥1)\n");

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

    pda_add_trans(&pda, "q0", "b", "z0", "q0", (const char*[]){"B", "z0"}, 2);
    pda_add_trans(&pda, "q0", "b", "B",  "q0", (const char*[]){"B", "B"}, 2);
    pda_add_trans(&pda, "q0", "a", "B",  "q1", NULL, 0);
    pda_add_trans(&pda, "q1", "a", "B",  "q1", NULL, 0);
    pda_add_trans(&pda, "q1", "",  "B",  "q1", NULL, 0);
    pda_add_trans(&pda, "q1", "",  "z0", "q1", NULL, 0);

    CFG cfg_from_pda = pda_to_cfg(&pda);
    CFG result = transform_cfg(&cfg_from_pda, false);
    cfg_print(&result, "T2-1 变换结果");

    CHECK(has_no_epsilon(&result), "应无 ε 产生式");
    CHECK(has_no_unit(&result), "应无单产生式");
    CHECK(count_total_productions(&result) > 0, "应有产生式");

    pda_free(&pda);
    cfg_free(&cfg_from_pda);
    cfg_free(&result);
    PASS();
}

/* T2-2: 简单 PDA — 识别 a⁺ (至少一个 a, 空栈接受)
   Q = {q0, q1}
   Σ = {a}
   Γ = {A, z0}
   δ(q0, a, z0) = (q0, Az0)   // 读 a, 压 A
   δ(q0, a, A)  = (q0, AA)    // 读 a, 压 A
   δ(q0, ε, A)  = (q1, ε)     // 非确定切换到弹出
   δ(q1, ε, A)  = (q1, ε)     // 弹出所有 A
   δ(q1, ε, z0) = (q1, ε)     // 弹出 z0, 栈空接受 */
static int test_t2_simple_aplus(void) {
    printf("\n  [T2-2] 简单 PDA (识别 a⁺)\n");

    PDA pda;
    pda_init(&pda);
    sv_push(&pda.Q, "q0");
    sv_push(&pda.Q, "q1");
    sv_push(&pda.Sigma, "a");
    sv_push(&pda.Gamma, "A");
    sv_push(&pda.Gamma, "z0");
    pda.q0 = strdup("q0");
    pda.z0 = strdup("z0");

    pda_add_trans(&pda, "q0", "a", "z0", "q0", (const char*[]){"A", "z0"}, 2);
    pda_add_trans(&pda, "q0", "a", "A",  "q0", (const char*[]){"A", "A"}, 2);
    pda_add_trans(&pda, "q0", "",  "A",  "q1", NULL, 0);
    pda_add_trans(&pda, "q1", "",  "A",  "q1", NULL, 0);
    pda_add_trans(&pda, "q1", "",  "z0", "q1", NULL, 0);

    pda_print(&pda, "T2-2 原始 PDA");

    CFG cfg_from_pda = pda_to_cfg(&pda);
    printf("\n  构造的 CFG 产生式数: %d\n", count_total_productions(&cfg_from_pda));

    CFG result = transform_cfg(&cfg_from_pda, false);
    cfg_print(&result, "T2-2 变换结果");

    CHECK(has_no_epsilon(&result), "应无 ε 产生式");
    CHECK(has_no_unit(&result), "应无单产生式");

    pda_free(&pda);
    cfg_free(&cfg_from_pda);
    cfg_free(&result);
    PASS();
}

/* T2-3: PDA 有一个 push 3 个符号的转移 (测试 k>=2 的笛卡尔积)
   Q = {q0, q1}
   Σ = {a}
   Γ = {A, B, z0}
   δ(q0, a, z0) = (q0, ABz0)  // push 3 个符号!
   δ(q0, ε, z0) = (q1, ε)     // 直接弹出接受
   期望: 构造正确，变换正确 */
static int test_t2_push3(void) {
    printf("\n  [T2-3] push 3 个符号 (k>=2 笛卡尔积)\n");

    PDA pda;
    pda_init(&pda);
    sv_push(&pda.Q, "q0");
    sv_push(&pda.Q, "q1");
    sv_push(&pda.Sigma, "a");
    sv_push(&pda.Gamma, "A");
    sv_push(&pda.Gamma, "B");
    sv_push(&pda.Gamma, "z0");
    pda.q0 = strdup("q0");
    pda.z0 = strdup("z0");

    pda_add_trans(&pda, "q0", "a", "z0", "q0", (const char*[]){"A", "B", "z0"}, 3);
    pda_add_trans(&pda, "q0", "",  "z0", "q1", NULL, 0);

    pda_print(&pda, "T2-3 原始 PDA");

    CFG cfg_from_pda = pda_to_cfg(&pda);
    printf("\n  构造的 CFG 产生式数: %d\n", count_total_productions(&cfg_from_pda));

    CFG result = transform_cfg(&cfg_from_pda, false);
    cfg_print(&result, "T2-3 变换结果");

    CHECK(has_no_epsilon(&result), "应无 ε 产生式");
    CHECK(has_no_unit(&result), "应无单产生式");

    pda_free(&pda);
    cfg_free(&cfg_from_pda);
    cfg_free(&result);
    PASS();
}

/* T2-4: 两个状态的 PDA (更复杂)
   Q = {q0, q1}  (只有 2 个状态, 但转移多)
   识别 aⁿbⁿ (n≥1) 的 PDA
   δ(q0, a, z0) = (q0, Az0)
   δ(q0, a, A)  = (q0, AA)
   δ(q0, b, A)  = (q1, ε)
   δ(q1, b, A)  = (q1, ε)
   δ(q1, ε, z0) = (q1, ε)   // 弹出 z0 接受 */
static int test_t2_anbn(void) {
    printf("\n  [T2-4] 识别 aⁿbⁿ 的 PDA (n≥1)\n");

    PDA pda;
    pda_init(&pda);
    sv_push(&pda.Q, "q0");
    sv_push(&pda.Q, "q1");
    sv_push(&pda.Sigma, "a");
    sv_push(&pda.Sigma, "b");
    sv_push(&pda.Gamma, "A");
    sv_push(&pda.Gamma, "z0");
    pda.q0 = strdup("q0");
    pda.z0 = strdup("z0");

    pda_add_trans(&pda, "q0", "a", "z0", "q0", (const char*[]){"A", "z0"}, 2);
    pda_add_trans(&pda, "q0", "a", "A",  "q0", (const char*[]){"A", "A"}, 2);
    pda_add_trans(&pda, "q0", "b", "A",  "q1", NULL, 0);
    pda_add_trans(&pda, "q1", "b", "A",  "q1", NULL, 0);
    pda_add_trans(&pda, "q1", "",  "z0", "q1", NULL, 0);

    pda_print(&pda, "T2-4 原始 PDA (aⁿbⁿ)");

    CFG cfg_from_pda = pda_to_cfg(&pda);
    printf("\n  构造的 CFG 产生式数: %d\n", count_total_productions(&cfg_from_pda));
    printf("  非终结符数: %d\n", cfg_from_pda.V.count);

    CFG result = transform_cfg(&cfg_from_pda, false);
    cfg_print(&result, "T2-4 变换结果");

    CHECK(has_no_epsilon(&result), "应无 ε 产生式");
    CHECK(has_no_unit(&result), "应无单产生式");
    CHECK(count_total_productions(&result) > 0, "应有产生式");

    pda_free(&pda);
    cfg_free(&cfg_from_pda);
    cfg_free(&result);
    PASS();
}

/* ================================================================
   模块单独测试
   ================================================================ */

/* T-M1: 仅消除 ε 产生式 (不经过 unit 和 useless)
   输入: S → aA | B
        A → b | ε
        B → cA
   期望: S → aA | a | B, A → b, B → cA | c
   (A 可空, B 不可空但包含 A, S 不可空) */
static int test_module_epsilon(void) {
    printf("\n  [T-M1] 模块测试: 仅消除 ε 产生式\n");

    CFG cfg;
    cfg_init(&cfg);
    cfg.S = strdup("S");
    cfg_add_prod(&cfg, "S");
    cfg_add_prod(&cfg, "A");
    cfg_add_prod(&cfg, "B");

    RHS r;
    rhs_init(&r); rhs_push_sym(&r, "a"); rhs_push_sym(&r, "A");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "B");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "b");
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);

    rhs_init(&r); /* A → ε */
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "c"); rhs_push_sym(&r, "A");
    cfg_add_rhs_to(&cfg, "B", &r); rhs_free(&r);

    cfg_recompute_vt(&cfg);
    cfg_print(&cfg, "T-M1 原始文法");

    CFG result = eliminate_epsilon(&cfg);
    cfg_print(&result, "T-M1 消除 ε 后");

    /* 验证 A → ε 已消除 */
    ProdEntry *peA = cfg_find_prod(&result, "A");
    CHECK(peA != NULL, "A 应存在于产生式中");
    bool has_eps = false;
    for (int j = 0; j < peA->rhs_count; j++)
        if (rhs_is_epsilon(&peA->rhs_list[j])) has_eps = true;
    CHECK(!has_eps, "A 不应再有 ε 产生式");

    /* 验证 S → a 被生成 (因为 A 可空) */
    ProdEntry *peS = cfg_find_prod(&result, "S");
    CHECK(peS != NULL, "S 应存在于产生式中");
    bool has_a_only = false, has_aA = false;
    for (int j = 0; j < peS->rhs_count; j++) {
        RHS *rhs = &peS->rhs_list[j];
        if (rhs->count == 1 && strcmp(rhs->items[0], "a") == 0) has_a_only = true;
        if (rhs->count == 2 && strcmp(rhs->items[0], "a") == 0
            && strcmp(rhs->items[1], "A") == 0) has_aA = true;
    }
    CHECK(has_aA, "S → aA 应保留");
    CHECK(has_a_only, "S → a 应变体 (A可空)");

    cfg_free(&cfg);
    cfg_free(&result);
    PASS();
}

/* T-M2: 仅消除单产生式
   输入: S → A | b
        A → B | a
        B → C
        C → c
   期望: S → b | a | c, A → a | c, B → c, C → c */
static int test_module_unit(void) {
    printf("\n  [T-M2] 模块测试: 仅消除单产生式\n");

    CFG cfg;
    cfg_init(&cfg);
    cfg.S = strdup("S");
    cfg_add_prod(&cfg, "S");
    cfg_add_prod(&cfg, "A");
    cfg_add_prod(&cfg, "B");
    cfg_add_prod(&cfg, "C");

    RHS r;
    rhs_init(&r); rhs_push_sym(&r, "A");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);
    rhs_init(&r); rhs_push_sym(&r, "b");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "B");
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);
    rhs_init(&r); rhs_push_sym(&r, "a");
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "C");
    cfg_add_rhs_to(&cfg, "B", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "c");
    cfg_add_rhs_to(&cfg, "C", &r); rhs_free(&r);

    cfg_recompute_vt(&cfg);
    cfg_print(&cfg, "T-M2 原始文法");

    CFG result = eliminate_unit(&cfg);
    cfg_print(&result, "T-M2 消除单产生式后");

    CHECK(has_no_unit(&result), "应无单产生式");
    /* S 应能推出 c (通过 S→A→B→C→c) */
    ProdEntry *peS = cfg_find_prod(&result, "S");
    CHECK(peS != NULL, "S 应存在");
    bool has_c = false;
    for (int j = 0; j < peS->rhs_count; j++)
        if (peS->rhs_list[j].count == 1
            && strcmp(peS->rhs_list[j].items[0], "c") == 0) has_c = true;
    CHECK(has_c, "S 应包含 → c");

    cfg_free(&cfg);
    cfg_free(&result);
    PASS();
}

/* T-M3: 仅消除无用符号
   输入: S → aS | b
        A → aA       ← 非生成
        B → bB | b   ← 生成但不可达
   期望: A, B 消除, S → aS | b */
static int test_module_useless(void) {
    printf("\n  [T-M3] 模块测试: 仅消除无用符号\n");

    CFG cfg;
    cfg_init(&cfg);
    cfg.S = strdup("S");
    cfg_add_prod(&cfg, "S");
    cfg_add_prod(&cfg, "A");
    cfg_add_prod(&cfg, "B");

    RHS r;
    rhs_init(&r); rhs_push_sym(&r, "a"); rhs_push_sym(&r, "S");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);
    rhs_init(&r); rhs_push_sym(&r, "b");
    cfg_add_rhs_to(&cfg, "S", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "a"); rhs_push_sym(&r, "A");
    cfg_add_rhs_to(&cfg, "A", &r); rhs_free(&r);

    rhs_init(&r); rhs_push_sym(&r, "b"); rhs_push_sym(&r, "B");
    cfg_add_rhs_to(&cfg, "B", &r); rhs_free(&r);
    rhs_init(&r); rhs_push_sym(&r, "b");
    cfg_add_rhs_to(&cfg, "B", &r); rhs_free(&r);

    cfg_recompute_vt(&cfg);
    cfg_print(&cfg, "T-M3 原始文法");

    CFG result = eliminate_useless(&cfg);
    cfg_print(&result, "T-M3 消除无用符号后");

    CHECK(!symbol_in_V(&result, "A"), "非生成符号 A 应被消除");
    CHECK(!symbol_in_V(&result, "B"), "不可达符号 B 应被消除");
    CHECK(symbol_in_V(&result, "S"), "S 应保留");

    cfg_free(&cfg);
    cfg_free(&result);
    PASS();
}

/* ================================================================
   测试入口
   ================================================================ */

int test_extra_main(void) {
    print_subsection("额外测试用例 - 边界情况与模块测试");

    int passed = 0, failed = 0;

    print_subsection("任务一: CFG 变换");

    /* 统一运行测试函数并累计通过/失败数量。
       每个测试函数内部负责构造输入、运行算法和释放内存。 */
    #define RUN_TEST(fn) do { \
        int r = fn(); \
        if (r == 0) passed++; else failed++; \
    } while(0)

    RUN_TEST(test_t1_required);
    RUN_TEST(test_t1_epsilon_only);
    RUN_TEST(test_t1_unit_chain);
    RUN_TEST(test_t1_non_generating);
    RUN_TEST(test_t1_unreachable);
    RUN_TEST(test_t1_all_nullable);
    RUN_TEST(test_t1_mixed);

    print_subsection("任务二: PDA → CFG");

    RUN_TEST(test_t2_required);
    RUN_TEST(test_t2_simple_aplus);
    RUN_TEST(test_t2_push3);
    RUN_TEST(test_t2_anbn);

    print_subsection("模块单独测试");

    RUN_TEST(test_module_epsilon);
    RUN_TEST(test_module_unit);
    RUN_TEST(test_module_useless);

    #undef RUN_TEST

    print_subsection("额外测试结果");
    printf("%d 通过, %d 失败\n", passed, failed);

    return failed > 0 ? 1 : 0;
}
