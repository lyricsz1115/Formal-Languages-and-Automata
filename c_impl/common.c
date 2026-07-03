/* common.c — StrVec / RHS / ProdEntry 实现 */

#define COMMON_NO_PRINTF_REDIRECT
#include "common.h"
#include <stdarg.h>
#include <wchar.h>

#ifdef _WIN32
#include <windows.h>
#endif

/* Windows 控制台按本地代码页解析 printf 字节流会导致中文乱码。
   这里先格式化成 UTF-8，若 stdout 是控制台就转宽字符走 WriteConsoleW，
   否则(重定向到文件/管道时)直接写 UTF-8 字节。 */
int console_printf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int needed = vsnprintf(NULL, 0, fmt, ap);  /* 先量长度 */
    va_end(ap);

    if (needed < 0) return needed;

    char stack_buf[4096];
    char *buf = stack_buf;
    if (needed + 1 > (int)sizeof(stack_buf)) {
        buf = malloc((size_t)needed + 1);
        if (!buf) return -1;
    }

    va_start(ap, fmt);
    vsnprintf(buf, (size_t)needed + 1, fmt, ap);
    va_end(ap);

#ifdef _WIN32
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    /* GetConsoleMode 成功 => stdout 是控制台，用宽字符输出绕开代码页。 */
    if (out != INVALID_HANDLE_VALUE && GetConsoleMode(out, &mode)) {
        int wide_len = MultiByteToWideChar(CP_UTF8, 0, buf, -1, NULL, 0);
        if (wide_len > 0) {
            wchar_t *wide = malloc((size_t)wide_len * sizeof(wchar_t));
            if (wide) {
                MultiByteToWideChar(CP_UTF8, 0, buf, -1, wide, wide_len);
                DWORD written = 0;
                WriteConsoleW(out, wide, (DWORD)wcslen(wide), &written, NULL);
                free(wide);
                if (buf != stack_buf) free(buf);
                return needed;
            }
        }
    }
#endif

    int written = fputs(buf, stdout);
    if (buf != stack_buf) free(buf);
    return written < 0 ? written : needed;
}

void print_section(const char *title) {
    console_printf("\n[%s]\n", title);
}

void print_subsection(const char *title) {
    console_printf("\n-- %s --\n", title);
}

/* ===== StrVec ===== */

void sv_init(StrVec *v) {
    v->items = NULL;
    v->count = 0;
    v->cap   = 0;
}

void sv_push(StrVec *v, const char *s) {
    if (v->count >= v->cap) {
        v->cap = v->cap ? v->cap * 2 : 8;
        v->items = realloc(v->items, v->cap * sizeof(char *));
    }
    v->items[v->count++] = strdup(s);  /* 容器独立持有一份 */
}

void sv_push_unique(StrVec *v, const char *s) {
    if (!sv_contains(v, s)) sv_push(v, s);
}

bool sv_contains(StrVec *v, const char *s) {
    for (int i = 0; i < v->count; i++)
        if (strcmp(v->items[i], s) == 0) return true;
    return false;
}

void sv_clear(StrVec *v) {
    for (int i = 0; i < v->count; i++) free(v->items[i]);
    free(v->items);
    sv_init(v);
}

void sv_free(StrVec *v) { sv_clear(v); }

void sv_copy(StrVec *dst, const StrVec *src) {
    sv_clear(dst);
    for (int i = 0; i < src->count; i++)
        sv_push(dst, src->items[i]);
}

/* ===== RHS (= StrVec 的语义别名) ===== */

void rhs_init(RHS *r) { sv_init(r); }
void rhs_push_sym(RHS *r, const char *sym) { sv_push(r, sym); }
void rhs_free(RHS *r) { sv_free(r); }

RHS rhs_copy(const RHS *r) {
    /* 深拷贝：RHS 内是 strdup 的字符串，浅拷指针会导致重复 free。 */
    RHS c;
    sv_init(&c);
    sv_copy(&c, r);
    return c;
}

bool rhs_equal(const RHS *a, const RHS *b) {
    /* 右部是有序串，按位置逐个比较，不能当集合。 */
    if (a->count != b->count) return false;
    for (int i = 0; i < a->count; i++)
        if (strcmp(a->items[i], b->items[i]) != 0) return false;
    return true;
}

bool rhs_is_epsilon(const RHS *r) {
    return r->count == 0;
}

/* ===== ProdEntry ===== */

void pe_init(ProdEntry *pe, const char *lhs) {
    pe->lhs       = strdup(lhs);
    pe->rhs_list  = NULL;
    pe->rhs_count = 0;
    pe->rhs_cap   = 0;
}

void pe_add_rhs(ProdEntry *pe, const RHS *r) {
    /* 右部去重，避免 ε/单产生式展开时产生重复规则。 */
    for (int i = 0; i < pe->rhs_count; i++)
        if (rhs_equal(&pe->rhs_list[i], r)) return;

    if (pe->rhs_count >= pe->rhs_cap) {
        pe->rhs_cap = pe->rhs_cap ? pe->rhs_cap * 2 : 4;
        pe->rhs_list = realloc(pe->rhs_list, pe->rhs_cap * sizeof(RHS));
    }
    pe->rhs_list[pe->rhs_count] = rhs_copy(r);
    pe->rhs_count++;
}

void pe_free(ProdEntry *pe) {
    free(pe->lhs);
    for (int i = 0; i < pe->rhs_count; i++) rhs_free(&pe->rhs_list[i]);
    free(pe->rhs_list);
    pe->rhs_list = NULL;
    pe->rhs_count = 0;
    pe->rhs_cap = 0;
}

void pe_print(ProdEntry *pe) {
    /* 一个左部的多个右部用竖线合并成常见文法写法。 */
    if (pe->rhs_count == 0) return;
    console_printf("  %s → ", pe->lhs);
    for (int i = 0; i < pe->rhs_count; i++) {
        if (i > 0) console_printf(" | ");
        RHS *r = &pe->rhs_list[i];
        if (rhs_is_epsilon(r)) {
            console_printf("ε");
        } else {
            for (int j = 0; j < r->count; j++)
                console_printf("%s", r->items[j]);
        }
    }
    console_printf("\n");
}
