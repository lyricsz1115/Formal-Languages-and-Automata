/* repl.c — 交互式 REPL 模式实现 */

#include "repl.h"
#include "cfg.h"
#include "pda.h"
#include "io_utils.h"
#include "transform.h"
#include "pda_to_cfg.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

/* ---- 外部测试入口 (定义于 test_task1.c / test_task2.c / test_extra.c) ---- */
extern int test_task1_main(void);
extern int test_task2_main(void);
extern int test_extra_main(void);

/* ================================================================
   会话状态
   ================================================================ */
typedef struct {
    CFG  current_cfg;
    PDA  current_pda;
    CFG  result_cfg;
    bool has_cfg;
    bool has_pda;
    bool has_result;
    bool running;
} ReplState;

static void state_init(ReplState *s) {
    cfg_init(&s->current_cfg);
    pda_init(&s->current_pda);
    cfg_init(&s->result_cfg);
    s->has_cfg    = false;
    s->has_pda    = false;
    s->has_result = false;
    s->running    = true;
}

static void state_reset_cfg(ReplState *s) {
    if (s->has_cfg)       { cfg_free(&s->current_cfg); s->has_cfg = false; }
    if (s->has_result)    { cfg_free(&s->result_cfg);  s->has_result = false; }
    cfg_init(&s->current_cfg);
    cfg_init(&s->result_cfg);
}

static void state_reset_pda(ReplState *s) {
    if (s->has_pda)       { pda_free(&s->current_pda); s->has_pda = false; }
    pda_init(&s->current_pda);
    state_reset_cfg(s);  /* PDA 关联的 CFG 也一并释放 */
}

static void state_free(ReplState *s) {
    if (s->has_cfg)    cfg_free(&s->current_cfg);
    if (s->has_pda)    pda_free(&s->current_pda);
    if (s->has_result) cfg_free(&s->result_cfg);
}

/* ================================================================
   辅助函数
   ================================================================ */

/* 去除行首尾空白和末尾 \r\n。就地修改，返回首字符指针。 */
static char *trim_line(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    char *end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) end--;
    *end = '\0';
    return s;
}

/* 简单分词：按空白将 line 拆成 tokens（就地修改），以 NULL 结束。
   返回 token 数量（不含 NULL 哨兵）。最多 max_tokens 个。 */
static int tokenize(char *line, char **tokens, int max_tokens) {
    int count = 0;
    char *p = line;
    while (*p && count < max_tokens) {
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) break;
        tokens[count++] = p;
        while (*p && !isspace((unsigned char)*p)) p++;
        if (*p) { *p = '\0'; p++; }
    }
    tokens[count] = NULL;
    return count;
}

/* 收集多行输入直至遇到单独一行的 "."，返回累积字符串 (caller frees)。
   遇到 EOF 时返回 NULL (调用者视为取消)。sub_prompt 为每行提示符。 */
static char *read_multiline(const char *sub_prompt) {
    size_t cap = 4096;
    size_t len = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) return NULL;
    buf[0] = '\0';

    char line[1024];
    while (1) {
        printf("%s", sub_prompt);
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) {
            /* EOF — 取消输入 */
            free(buf);
            return NULL;
        }
        char *s = trim_line(line);
        /* 单独一行 "." 结束 */
        if (strcmp(s, ".") == 0) break;
        /* 将本行追加到累积缓冲区 */
        size_t slen = strlen(s);
        if (len + slen + 2 > cap) {
            cap = cap * 2 + slen + 256;
            char *nb = (char *)realloc(buf, cap);
            if (!nb) { free(buf); return NULL; }
            buf = nb;
        }
        strcpy(buf + len, s);
        len += slen;
        buf[len++] = '\n';
        buf[len] = '\0';
    }
    return buf;
}

/* 将字符串写入 tmpfile，然后调用 stream 解析器。
   成功时结果存入 *out，返回 true；失败时打印 err 并返回 false。 */
static bool parse_cfg_from_text(const char *text, CFG *out, char *err, int err_sz) {
    FILE *fp = tmpfile();
    if (!fp) {
        snprintf(err, err_sz, "无法创建临时文件");
        return false;
    }
    fputs(text, fp);
    rewind(fp);
    bool ok = load_cfg_from_stream(fp, out, err, err_sz);
    fclose(fp);
    return ok;
}

static bool parse_pda_from_text(const char *text, PDA *out, char *err, int err_sz) {
    FILE *fp = tmpfile();
    if (!fp) {
        snprintf(err, err_sz, "无法创建临时文件");
        return false;
    }
    fputs(text, fp);
    rewind(fp);
    bool ok = load_pda_from_stream(fp, out, err, err_sz);
    fclose(fp);
    return ok;
}

/* ================================================================
   命令处理函数
   ================================================================ */

static int cmd_help(void) {
    printf("\n");
    printf("  CFG/PDA 交互式工具 — 可用命令:\n");
    printf("  ──────────────────────────────────────────\n");
    printf("  help / h / ?              显示本帮助\n");
    printf("  quit / exit / q           退出程序\n");
    printf("  cfg-load  <文件路径>      从文件加载 CFG 并执行三步变换\n");
    printf("  pda-load  <文件路径>      从文件加载 PDA, 构造等价 CFG 并变换\n");
    printf("  cfg-input                 逐行输入 CFG 文法 (单独一行 . 结束)\n");
    printf("  pda-input                逐行输入 PDA (单独一行 . 结束)\n");
    printf("  transform / run           对当前 CFG 执行三步变换\n");
    printf("  show / print / ls         显示当前加载的文法/PDA/结果\n");
    printf("  save      <文件路径>      将变换结果保存到文件\n");
    printf("  test      task1|task2|extra|all  运行内置测试\n");
    printf("\n");
    printf("  CFG 输入格式示例:\n");
    printf("    start=S\n");
    printf("    S -> a | b A | epsilon\n");
    printf("    A -> a b B\n");
    printf("\n");
    printf("  PDA 输入格式示例:\n");
    printf("    states=q0,q1\n");
    printf("    input=a,b\n");
    printf("    stack=Z,z0\n");
    printf("    start=q0\n");
    printf("    bottom=z0\n");
    printf("    trans q0 a z0 -> q0 Z z0\n");
    printf("    trans q1 epsilon Z -> q1 epsilon\n");
    printf("\n");
    return 0;
}

static int cmd_quit(ReplState *s) {
    s->running = false;
    return 0;
}

static int cmd_cfg_load(ReplState *s, const char *path) {
    if (!path) {
        printf("  用法: cfg-load <文件路径>\n");
        return 1;
    }
    CFG cfg;
    char err[256];
    if (!load_cfg_from_file(path, &cfg, err, sizeof(err))) {
        printf("  错误: %s\n", err);
        return 1;
    }
    state_reset_cfg(s);
    s->current_cfg = cfg;
    s->has_cfg = true;

    printf("  已加载 CFG: %s\n", path);

    /* 自动执行变换 */
    CFG result = transform_cfg(&cfg, false);
    cfg_print(&result, "变换结果");

    if (s->has_result) cfg_free(&s->result_cfg);
    s->result_cfg = result;
    s->has_result = true;

    return 0;
}

static int cmd_pda_load(ReplState *s, const char *path) {
    if (!path) {
        printf("  用法: pda-load <文件路径>\n");
        return 1;
    }
    PDA pda;
    char err[256];
    if (!load_pda_from_file(path, &pda, err, sizeof(err))) {
        printf("  错误: %s\n", err);
        return 1;
    }
    state_reset_pda(s);
    /* 先存 PDA，再构造 CFG */
    s->current_pda = pda;
    s->has_pda = true;

    pda_print(&pda, "原始 PDA");

    CFG cfg_from_pda = pda_to_cfg(&pda);
    s->current_cfg = cfg_from_pda;
    s->has_cfg = true;

    printf("\n  已从 PDA 构造等价 CFG (%d 个产生式)\n",
           (int)cfg_from_pda.prod_count);

    /* 自动执行变换 */
    CFG result = transform_cfg(&cfg_from_pda, false);
    cfg_print(&result, "变换结果");

    if (s->has_result) cfg_free(&s->result_cfg);
    s->result_cfg = result;
    s->has_result = true;

    return 0;
}

static int cmd_cfg_input(ReplState *s) {
    printf("  逐行输入 CFG 文法 (文件格式), 单独一行 . 结束:\n");
    printf("  示例: start=S\n");
    printf("        S -> a | b A | epsilon\n");
    printf("        .\n\n");

    char *text = read_multiline("cfg> ");
    if (!text) {
        printf("  已取消输入。\n");
        return 0;
    }
    if (text[0] == '\0') {
        printf("  未输入任何内容。\n");
        free(text);
        return 1;
    }

    CFG cfg;
    char err[256];
    if (!parse_cfg_from_text(text, &cfg, err, sizeof(err))) {
        printf("  解析失败: %s\n", err);
        free(text);
        return 1;
    }
    free(text);

    state_reset_cfg(s);
    s->current_cfg = cfg;
    s->has_cfg = true;

    printf("  已接收 CFG，开始变换...\n");
    CFG result = transform_cfg(&cfg, false);
    cfg_print(&result, "变换结果");

    if (s->has_result) cfg_free(&s->result_cfg);
    s->result_cfg = result;
    s->has_result = true;
    return 0;
}

static int cmd_pda_input(ReplState *s) {
    printf("  逐行输入 PDA (文件格式), 单独一行 . 结束:\n");
    printf("  示例: states=q0,q1\n");
    printf("        input=a,b\n");
    printf("        stack=Z,z0\n");
    printf("        start=q0\n");
    printf("        bottom=z0\n");
    printf("        trans q0 a z0 -> q0 Z z0\n");
    printf("        .\n\n");

    char *text = read_multiline("pda> ");
    if (!text) {
        printf("  已取消输入。\n");
        return 0;
    }
    if (text[0] == '\0') {
        printf("  未输入任何内容。\n");
        free(text);
        return 1;
    }

    PDA pda;
    char err[256];
    if (!parse_pda_from_text(text, &pda, err, sizeof(err))) {
        printf("  解析失败: %s\n", err);
        free(text);
        return 1;
    }
    free(text);

    state_reset_pda(s);
    s->current_pda = pda;
    s->has_pda = true;

    pda_print(&pda, "输入的 PDA");

    CFG cfg_from_pda = pda_to_cfg(&pda);
    s->current_cfg = cfg_from_pda;
    s->has_cfg = true;

    printf("\n  已从 PDA 构造等价 CFG (%d 个产生式)，开始变换...\n",
           (int)cfg_from_pda.prod_count);

    CFG result = transform_cfg(&cfg_from_pda, false);
    cfg_print(&result, "变换结果");

    if (s->has_result) cfg_free(&s->result_cfg);
    s->result_cfg = result;
    s->has_result = true;
    return 0;
}

static int cmd_transform(ReplState *s) {
    if (!s->has_cfg) {
        printf("  没有已加载的 CFG。请先用 cfg-load / pda-load / cfg-input。\n");
        return 1;
    }
    CFG result = transform_cfg(&s->current_cfg, false);
    cfg_print(&result, "变换结果");

    if (s->has_result) cfg_free(&s->result_cfg);
    s->result_cfg = result;
    s->has_result = true;
    return 0;
}

static int cmd_show(const ReplState *s) {
    if (s->has_pda) {
        pda_print(&s->current_pda, "当前 PDA");
    }
    if (s->has_cfg) {
        cfg_print(&s->current_cfg, "当前 CFG");
    }
    if (s->has_result) {
        cfg_print(&s->result_cfg, "变换结果");
    }
    if (!s->has_cfg && !s->has_pda) {
        printf("  当前未加载任何文法或 PDA。\n");
    }
    return 0;
}

static int cmd_save(const ReplState *s, const char *path) {
    if (!path) {
        printf("  用法: save <文件路径>\n");
        return 1;
    }
    if (!s->has_result && !s->has_cfg) {
        printf("  没有可保存的数据。请先加载 CFG/PDA 并执行变换。\n");
        return 1;
    }
    if (!freopen(path, "w", stdout)) {
        printf("  无法打开文件: %s\n", path);
        return 1;
    }
    if (s->has_result)
        cfg_print(&s->result_cfg, "CFG 变换结果");
    else
        cfg_print(&s->current_cfg, "当前 CFG");

    /* 恢复 stdout */
    freopen("CON", "w", stdout);
    printf("  已保存到: %s\n", path);
    return 0;
}

static int cmd_test(const char *which) {
    if (!which) {
        printf("  用法: test task1|task2|extra|all\n");
        return 1;
    }
    int passed = 0, failed = 0;

    if (strcmp(which, "task1") == 0 || strcmp(which, "all") == 0) {
        print_section("任务一: CFG 变换");
        if (test_task1_main() == 0) {
            printf("\n  任务一测试: 通过\n");
            passed++;
        } else {
            printf("\n  任务一测试: 失败\n");
            failed++;
        }
    }
    if (strcmp(which, "task2") == 0 || strcmp(which, "all") == 0) {
        print_section("任务二: PDA → CFG");
        if (test_task2_main() == 0) {
            printf("\n  任务二测试: 通过\n");
            passed++;
        } else {
            printf("\n  任务二测试: 失败\n");
            failed++;
        }
    }
    if (strcmp(which, "extra") == 0 || strcmp(which, "all") == 0) {
        print_section("额外测试");
        if (test_extra_main() == 0) {
            printf("\n  额外测试: 全部通过\n");
            passed++;
        } else {
            printf("\n  额外测试: 存在失败\n");
            failed++;
        }
    }
    if (passed == 0 && failed == 0) {
        printf("  未知的测试名称: %s (可用: task1 task2 extra all)\n", which);
        return 1;
    }
    printf("\n  测试结果: %d 通过, %d 失败\n", passed, failed);
    return failed > 0 ? 1 : 0;
}

/* ================================================================
   命令分发
   ================================================================ */

static int dispatch(ReplState *s, char *line) {
    char *tokens[8];
    int n = tokenize(line, tokens, 7);

    if (n == 0) return 0;  /* 空行 */

    const char *cmd = tokens[0];
    const char *arg = n >= 2 ? tokens[1] : NULL;

    /* help */
    if (strcmp(cmd, "help") == 0 || strcmp(cmd, "h") == 0 ||
        strcmp(cmd, "?") == 0)
        return cmd_help();

    /* quit */
    if (strcmp(cmd, "quit") == 0 || strcmp(cmd, "exit") == 0 ||
        strcmp(cmd, "q") == 0)
        return cmd_quit(s);

    /* cfg-load */
    if (strcmp(cmd, "cfg-load") == 0)
        return cmd_cfg_load(s, arg);

    /* pda-load */
    if (strcmp(cmd, "pda-load") == 0)
        return cmd_pda_load(s, arg);

    /* cfg-input */
    if (strcmp(cmd, "cfg-input") == 0)
        return cmd_cfg_input(s);

    /* pda-input */
    if (strcmp(cmd, "pda-input") == 0)
        return cmd_pda_input(s);

    /* transform / run */
    if (strcmp(cmd, "transform") == 0 || strcmp(cmd, "run") == 0)
        return cmd_transform(s);

    /* show / print / ls */
    if (strcmp(cmd, "show") == 0 || strcmp(cmd, "print") == 0 ||
        strcmp(cmd, "ls") == 0)
        return cmd_show(s);

    /* save */
    if (strcmp(cmd, "save") == 0)
        return cmd_save(s, arg);

    /* test */
    if (strcmp(cmd, "test") == 0)
        return cmd_test(arg);

    printf("  未知命令: %s (输入 help 查看帮助)\n", cmd);
    return 1;
}

/* ================================================================
   公共入口
   ================================================================ */

int repl_run(void) {
    ReplState s;
    state_init(&s);

    printf("\n");
    printf("  ╔══════════════════════════════════════╗\n");
    printf("  ║   CFG/PDA 形式语言与自动机工具       ║\n");
    printf("  ║   交互模式 — 输入 help 查看命令       ║\n");
    printf("  ╚══════════════════════════════════════╝\n");
    printf("\n");

    char line[4096];

    while (s.running) {
        printf("cfgpda> ");
        fflush(stdout);

        if (!fgets(line, sizeof(line), stdin)) {
            /* Ctrl+D / EOF → 退出 */
            printf("\n");
            break;
        }

        char *trimmed = trim_line(line);
        if (*trimmed == '\0') continue;  /* 空行 */

        dispatch(&s, trimmed);
        printf("\n");
    }

    state_free(&s);
    printf("  再见！\n");
    return 0;
}
