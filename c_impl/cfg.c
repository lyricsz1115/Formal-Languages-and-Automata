/* cfg.c — CFG 实现 */

#include "cfg.h"

void cfg_init(CFG *cfg) {
    cfg->prods = NULL;
    cfg->prod_count = 0;
    cfg->prod_cap = 0;
    sv_init(&cfg->V);
    sv_init(&cfg->T);
    cfg->S = NULL;
}

void cfg_free(CFG *cfg) {
    /* CFG 拥有所有产生式、V/T 集合和开始符号字符串，
       因此释放时需要逐层清理。 */
    for (int i = 0; i < cfg->prod_count; i++)
        pe_free(&cfg->prods[i]);
    free(cfg->prods);
    sv_free(&cfg->V);
    sv_free(&cfg->T);
    free(cfg->S);
    cfg_init(cfg);
}

CFG cfg_copy(const CFG *src) {
    /* 深拷贝 CFG，算法流水线中每一步返回新文法，
       避免直接修改输入文法导致调试时看不到中间状态。 */
    CFG dst;
    cfg_init(&dst);
    dst.S = strdup(src->S);
    sv_copy(&dst.V, &src->V);
    sv_copy(&dst.T, &src->T);
    for (int i = 0; i < src->prod_count; i++) {
        ProdEntry *pe = cfg_add_prod(&dst, src->prods[i].lhs);
        for (int j = 0; j < src->prods[i].rhs_count; j++)
            pe_add_rhs(pe, &src->prods[i].rhs_list[j]);
    }
    return dst;
}

ProdEntry *cfg_find_prod(CFG *cfg, const char *lhs) {
    for (int i = 0; i < cfg->prod_count; i++)
        if (strcmp(cfg->prods[i].lhs, lhs) == 0)
            return &cfg->prods[i];
    return NULL;
}

ProdEntry *cfg_add_prod(CFG *cfg, const char *lhs) {
    ProdEntry *pe = cfg_find_prod(cfg, lhs);
    if (pe) return pe;
    /* 左部不存在时才追加新条目。 */
    if (cfg->prod_count >= cfg->prod_cap) {
        cfg->prod_cap = cfg->prod_cap ? cfg->prod_cap * 2 : 8;
        cfg->prods = realloc(cfg->prods, cfg->prod_cap * sizeof(ProdEntry));
    }
    pe = &cfg->prods[cfg->prod_count++];
    pe_init(pe, lhs);
    return pe;
}

void cfg_add_rhs_to(CFG *cfg, const char *lhs, const RHS *r) {
    ProdEntry *pe = cfg_add_prod(cfg, lhs);
    pe_add_rhs(pe, r);
}

void cfg_recompute_vt(CFG *cfg) {
    /* V/T 不手动维护，算法修改产生式后统一从当前产生式集合重算，
       可以减少变换步骤之间状态不同步的问题。 */
    sv_clear(&cfg->V);
    sv_clear(&cfg->T);
    /* V = 所有左部 */
    for (int i = 0; i < cfg->prod_count; i++)
        sv_push_unique(&cfg->V, cfg->prods[i].lhs);
    /* T = 所有右部中不在 V 中的符号 */
    for (int i = 0; i < cfg->prod_count; i++) {
        for (int j = 0; j < cfg->prods[i].rhs_count; j++) {
            RHS *r = &cfg->prods[i].rhs_list[j];
            for (int k = 0; k < r->count; k++)
                if (!sv_contains(&cfg->V, r->items[k]))
                    sv_push_unique(&cfg->T, r->items[k]);
        }
    }
}

CFG cfg_from_existing(const CFG *src) {
    /* 仅保留已存在于 V 中的产生式条目的 CFG 拷贝 */
    CFG dst;
    cfg_init(&dst);
    dst.S = strdup(src->S);
    sv_copy(&dst.V, &src->V);
    sv_copy(&dst.T, &src->T);
    for (int i = 0; i < src->prod_count; i++) {
        if (!sv_contains(&dst.V, src->prods[i].lhs)) continue;
        ProdEntry *pe = cfg_add_prod(&dst, src->prods[i].lhs);
        for (int j = 0; j < src->prods[i].rhs_count; j++)
            pe_add_rhs(pe, &src->prods[i].rhs_list[j]);
    }
    return dst;
}

void cfg_print(const CFG *cfg, const char *title) {
    print_subsection(title);
    printf("非终结符 V: {");
    for (int i = 0; i < cfg->V.count; i++)
        printf("%s%s", i ? ", " : "", cfg->V.items[i]);
    printf("}\n");
    printf("终结符   T: {");
    for (int i = 0; i < cfg->T.count; i++)
        printf("%s%s", i ? ", " : "", cfg->T.items[i]);
    printf("}\n");
    printf("开始符号 S: %s\n", cfg->S);
    printf("产生式:\n");
    /* 开始符号优先打印，后续结果和课本中的文法展示顺序更一致。 */
    ProdEntry *s_pe = cfg_find_prod((CFG *)cfg, cfg->S);
    if (s_pe) pe_print(s_pe);
    for (int i = 0; i < cfg->prod_count; i++) {
        if (strcmp(cfg->prods[i].lhs, cfg->S) == 0) continue;
        pe_print(&cfg->prods[i]);
    }
}
