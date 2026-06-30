/* common.c — StrVec / RHS / ProdEntry 实现 */

#define COMMON_NO_PRINTF_REDIRECT
#include "common.h"
#include <stdarg.h>
#include <wchar.h>

#ifdef _WIN32
#include <windows.h>
#endif

int console_printf(const char *fmt, ...) {
    /* 统一处理 UTF-8 输出。Windows 控制台经常按本地代码页解释 printf
       字节流，中文和数学符号会乱码；这里先格式化为 UTF-8，再在控制台
       环境中转成宽字符输出。重定向到文件时仍使用普通 stdout。 */
    va_list ap;
    va_start(ap, fmt);
    /* 第一次 vsnprintf 只计算最终字符串长度，便于按需分配缓冲区。 */
    int needed = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);

    if (needed < 0) return needed;

    char stack_buf[4096];
    char *buf = stack_buf;
    /* 大多数输出很短，优先使用栈上缓冲；超出时再动态分配。 */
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
    /* GetConsoleMode 成功说明 stdout 连接的是 Windows 控制台。
       此时使用 WriteConsoleW 输出宽字符，能绕过代码页乱码问题。 */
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

    /* 如果 stdout 被重定向到文件/管道，就不要使用 WriteConsoleW，
       直接写出 UTF-8 字节，便于保存日志或管道处理。 */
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
    /* 所有字符串在容器内独立持有，调用者可以安全释放原始字符串。 */
    if (v->count >= v->cap) {
        /* 容量按 2 倍增长，避免频繁 realloc。 */
        v->cap = v->cap ? v->cap * 2 : 8;
        v->items = realloc(v->items, v->cap * sizeof(char *));
    }
    v->items[v->count++] = strdup(s);
}

void sv_push_unique(StrVec *v, const char *s) {
    if (!sv_contains(v, s)) sv_push(v, s);
}

bool sv_contains(StrVec *v, const char *s) {
    for (int i = 0; i < v->count; i++)
        if (strcmp(v->items[i], s) == 0) return true;
    return false;
}

int sv_find(StrVec *v, const char *s) {
    for (int i = 0; i < v->count; i++)
        if (strcmp(v->items[i], s) == 0) return i;
    return -1;
}

void sv_remove_at(StrVec *v, int idx) {
    if (idx < 0 || idx >= v->count) return;
    free(v->items[idx]);
    /* 删除后把后续元素整体前移，保持数组连续。 */
    for (int i = idx; i < v->count - 1; i++)
        v->items[i] = v->items[i + 1];
    v->count--;
}

void sv_clear(StrVec *v) {
    /* 每个字符串都是 strdup 得到的，需要逐个释放。 */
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

void sv_assign(StrVec *dst, const StrVec *src) {
    sv_copy(dst, src);
}

/* ===== RHS ===== */

void rhs_init(RHS *r) {
    sv_init(r);
}

void rhs_push_sym(RHS *r, const char *sym) {
    sv_push(r, sym);
}

RHS rhs_copy(const RHS *r) {
    /* RHS 内部是字符串数组，不能浅拷贝指针，否则释放时会重复 free。 */
    RHS c;
    sv_init(&c);
    sv_copy(&c, r);
    return c;
}

void rhs_free(RHS *r) {
    sv_free(r);
}

bool rhs_equal(const RHS *a, const RHS *b) {
    /* 右部是否相同要求长度相同且每个位置的符号都相同；
       文法右部是有序串，不能按集合比较。 */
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
    /* 同一左部的右部去重，避免 epsilon/unit 展开时产生重复规则。 */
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
    /* 释放一个左部条目时，需要释放 lhs 以及它下面所有 RHS。 */
    free(pe->lhs);
    for (int i = 0; i < pe->rhs_count; i++) rhs_free(&pe->rhs_list[i]);
    free(pe->rhs_list);
    pe->rhs_list = NULL;
    pe->rhs_count = 0;
    pe->rhs_cap = 0;
}

void pe_print(ProdEntry *pe) {
    /* pe 只负责一个左部，多个 RHS 用竖线合并成常见文法写法。 */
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
