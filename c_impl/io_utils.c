/* io_utils.c — CFG/PDA 文本输入解析。解析失败时通过 err 返回原因。 */

#include "io_utils.h"
#include <ctype.h>

static void set_err(char *err, int err_size, const char *msg) {
    if (err && err_size > 0) {
        snprintf(err, (size_t)err_size, "%s", msg);
    }
}

static char *trim(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    char *end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) end--;
    *end = '\0';
    return s;
}

static bool is_epsilon_token(const char *s) {
    return strcmp(s, "epsilon") == 0 || strcmp(s, "ε") == 0;
}

static void strip_comment(char *line) {
    char *p = strchr(line, '#');
    if (p) *p = '\0';
}

static void parse_csv_into_vec(char *text, StrVec *vec) {
    char *tok = strtok(text, ",");
    while (tok) {
        tok = trim(tok);
        if (*tok) sv_push_unique(vec, tok);
        tok = strtok(NULL, ",");
    }
}

static void rhs_from_text(char *text, RHS *rhs) {
    rhs_init(rhs);
    text = trim(text);
    if (*text == '\0' || is_epsilon_token(text)) return;

    char *tok = strtok(text, " \t");
    while (tok) {
        tok = trim(tok);
        if (*tok && !is_epsilon_token(tok))
            rhs_push_sym(rhs, tok);
        tok = strtok(NULL, " \t");
    }
}

bool load_cfg_from_stream(FILE *fp, CFG *cfg, char *err, int err_size) {
    cfg_init(cfg);
    char line[1024];
    int line_no = 0;

    while (fgets(line, sizeof(line), fp)) {
        line_no++;
        strip_comment(line);
        char *s = trim(line);
        if (*s == '\0') continue;

        if (strncmp(s, "start=", 6) == 0) {
            free(cfg->S);
            cfg->S = strdup(trim(s + 6));
            continue;
        }

        char *arrow = strstr(s, "->");
        int arrow_len = 2;
        if (!arrow) { arrow = strstr(s, "→"); arrow_len = 3; }  /* → 占 3 字节 (UTF-8) */
        if (!arrow) {
            snprintf(err, (size_t)err_size, "CFG 第 %d 行缺少 ->", line_no);
            cfg_free(cfg);
            return false;
        }

        char *rhs_start = arrow + arrow_len;
        *arrow = '\0';
        char *lhs = trim(s);
        char *rhs_text = trim(rhs_start);
        if (*lhs == '\0') {
            snprintf(err, (size_t)err_size, "CFG 第 %d 行左部为空", line_no);
            cfg_free(cfg);
            return false;
        }
        if (!cfg->S) cfg->S = strdup(lhs);

        char *cursor = rhs_text;
        while (cursor && *cursor) {
            char *bar = strchr(cursor, '|');
            if (bar) *bar = '\0';
            RHS rhs;
            rhs_from_text(cursor, &rhs);
            cfg_add_rhs_to(cfg, lhs, &rhs);
            rhs_free(&rhs);
            cursor = bar ? bar + 1 : NULL;
        }
    }

    if (!cfg->S) {
        set_err(err, err_size, "CFG 文件中没有产生式或 start");
        cfg_free(cfg);
        return false;
    }
    cfg_recompute_vt(cfg);
    return true;
}

bool load_cfg_from_file(const char *path, CFG *cfg, char *err, int err_size) {
    FILE *fp = fopen(path, "r");
    if (!fp) {
        set_err(err, err_size, "无法打开 CFG 输入文件");
        return false;
    }
    bool ok = load_cfg_from_stream(fp, cfg, err, err_size);
    fclose(fp);
    return ok;
}

bool load_pda_from_stream(FILE *fp, PDA *pda, char *err, int err_size) {
    pda_init(pda);
    char line[1024];
    int line_no = 0;

    while (fgets(line, sizeof(line), fp)) {
        line_no++;
        strip_comment(line);
        char *s = trim(line);
        if (*s == '\0') continue;

        if (strncmp(s, "states=", 7) == 0) {
            parse_csv_into_vec(s + 7, &pda->Q);
            continue;
        }
        if (strncmp(s, "input=", 6) == 0) {
            parse_csv_into_vec(s + 6, &pda->Sigma);
            continue;
        }
        if (strncmp(s, "stack=", 6) == 0) {
            parse_csv_into_vec(s + 6, &pda->Gamma);
            continue;
        }
        if (strncmp(s, "start=", 6) == 0) {
            free(pda->q0);
            pda->q0 = strdup(trim(s + 6));
            continue;
        }
        if (strncmp(s, "bottom=", 7) == 0) {
            free(pda->z0);
            pda->z0 = strdup(trim(s + 7));
            continue;
        }
        if (strncmp(s, "final=", 6) == 0) {
            parse_csv_into_vec(s + 6, &pda->F);
            continue;
        }
        if (strncmp(s, "trans ", 6) == 0) {
            char *tokens[64];
            int count = 0;
            char *tok = strtok(s, " \t");
            while (tok && count < 64) {
                tokens[count++] = tok;
                tok = strtok(NULL, " \t");
            }

            if (count < 7 || strcmp(tokens[4], "->") != 0) {
                snprintf(err, (size_t)err_size,
                         "PDA 第 %d 行 trans 格式应为: trans q a X -> p push", line_no);
                pda_free(pda);
                return false;
            }

            const char *input = is_epsilon_token(tokens[2]) ? "" : tokens[2];

            /* push 符号已按空格分好词，逐个收集，跳过 ε 记号 */
            const char *push_syms[64];
            int push_count = 0;
            for (int i = 6; i < count; i++)
                if (!is_epsilon_token(tokens[i]))
                    push_syms[push_count++] = tokens[i];

            pda_add_trans(pda, tokens[1], input, tokens[3], tokens[5],
                          push_syms, push_count);
            continue;
        }

        snprintf(err, (size_t)err_size, "PDA 第 %d 行无法识别", line_no);
        pda_free(pda);
        return false;
    }

    if (pda->Q.count == 0 || pda->Gamma.count == 0 || !pda->q0 || !pda->z0) {
        set_err(err, err_size, "PDA 文件缺少 states/stack/start/bottom");
        pda_free(pda);
        return false;
    }
    return true;
}

bool load_pda_from_file(const char *path, PDA *pda, char *err, int err_size) {
    FILE *fp = fopen(path, "r");
    if (!fp) {
        set_err(err, err_size, "无法打开 PDA 输入文件");
        return false;
    }
    bool ok = load_pda_from_stream(fp, pda, err, err_size);
    fclose(fp);
    return ok;
}
