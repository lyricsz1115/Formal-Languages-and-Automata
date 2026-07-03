/* main.c — C 语言实现主入口
   用法:
     ./cfgpda          运行全部测试
     ./cfgpda task1    仅运行任务一
     ./cfgpda task2    仅运行任务二
*/

#include <stdio.h>
#include <string.h>
#include <locale.h>
#include "common.h"
#include "io_utils.h"
#include "pda_to_cfg.h"
#include "repl.h"
#include "transform.h"

#ifdef _WIN32
#include <windows.h>
#endif

extern int test_task1_main(void);
extern int test_task2_main(void);
extern int test_extra_main(void);

static void configure_console_encoding(void) {
    /* 配合 common.c 中的 console_printf，尽量保证 PowerShell / CMD 下
       中文、epsilon、箭头等 UTF-8 字符能正常显示。 */
    setlocale(LC_ALL, "");
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

static void print_usage(const char *prog) {
    printf("用法:\n");
    printf("  %s all                       运行全部内置测试\n", prog);
    printf("  %s task1                     运行任务一内置测试\n", prog);
    printf("  %s task2                     运行任务二内置测试\n", prog);
    printf("  %s extra                     运行额外测试\n", prog);
    printf("  %s cfg-file <输入> [输出]     从文件读取 CFG 并化简\n", prog);
    printf("  %s pda-file <输入> [输出]     从文件读取 PDA, 构造 CFG 并化简\n", prog);
}

static bool redirect_output_if_needed(const char *path) {
    if (!path) return true;
    if (!freopen(path, "w", stdout)) {
        fprintf(stderr, "无法打开输出文件: %s\n", path);
        return false;
    }
    return true;
}

static int run_cfg_file(const char *input_path, const char *output_path) {
    CFG cfg;
    char err[256];
    if (!load_cfg_from_file(input_path, &cfg, err, sizeof(err))) {
        fprintf(stderr, "读取 CFG 失败: %s\n", err);
        return 1;
    }
    if (!redirect_output_if_needed(output_path)) {
        cfg_free(&cfg);
        return 1;
    }

    print_section("从文件读取 CFG 并执行三步变换");
    printf("输入文件: %s\n", input_path);
    CFG result = transform_cfg(&cfg, true);
    cfg_print(&result, "最终 CFG");

    cfg_free(&cfg);
    cfg_free(&result);
    return 0;
}

static int run_pda_file(const char *input_path, const char *output_path) {
    PDA pda;
    char err[256];
    if (!load_pda_from_file(input_path, &pda, err, sizeof(err))) {
        fprintf(stderr, "读取 PDA 失败: %s\n", err);
        return 1;
    }
    if (!redirect_output_if_needed(output_path)) {
        pda_free(&pda);
        return 1;
    }

    print_section("从文件读取 PDA, 构造等价 CFG 并化简");
    printf("输入文件: %s\n", input_path);
    pda_print(&pda, "原始 PDA");
    CFG cfg_from_pda = pda_to_cfg(&pda);
    cfg_print(&cfg_from_pda, "构造的等价 CFG (变换前)");
    CFG result = transform_cfg(&cfg_from_pda, true);
    cfg_print(&result, "最终 CFG");

    pda_free(&pda);
    cfg_free(&cfg_from_pda);
    cfg_free(&result);
    return 0;
}

int main(int argc, char *argv[]) {
    configure_console_encoding();

    /* 无参数 → 进入交互式 REPL 模式 */
    if (argc <= 1) {
        return repl_run();
    }

    if (argc >= 2 && (strcmp(argv[1], "help") == 0 || strcmp(argv[1], "--help") == 0)) {
        print_usage(argv[0]);
        return 0;
    }

    if (argc >= 3 && strcmp(argv[1], "cfg-file") == 0) {
        return run_cfg_file(argv[2], argc >= 4 ? argv[3] : NULL);
    }

    if (argc >= 3 && strcmp(argv[1], "pda-file") == 0) {
        return run_pda_file(argv[2], argc >= 4 ? argv[3] : NULL);
    }

    int passed = 0, failed = 0;

    if (strcmp(argv[1], "task1") == 0 || strcmp(argv[1], "all") == 0) {
        print_section("任务一: 上下文无关文法变换算法");
        if (test_task1_main() == 0) {
            printf("\n任务一测试: 通过 \n");
            passed++;
        } else {
            printf("\n任务一测试: 失败 \n");
            failed++;
        }
    }

    if (strcmp(argv[1], "task2") == 0 || strcmp(argv[1], "all") == 0) {
        print_section("任务二: PDA → CFG 构造与变换");
        if (test_task2_main() == 0) {
            printf("\n任务二测试: 通过 \n");
            passed++;
        } else {
            printf("\n任务二测试: 失败 \n");
            failed++;
        }
    }

    if (strcmp(argv[1], "extra") == 0 || strcmp(argv[1], "all") == 0) {
        print_section("额外测试: 边界情况与模块验证");
        if (test_extra_main() == 0) {
            printf("\n额外测试: 全部通过 \n");
            passed++;
        } else {
            printf("\n额外测试: 存在失败 \n");
            failed++;
        }
    }

    if (passed == 0 && failed == 0) {
        print_usage(argv[0]);
        return 1;
    }

    print_section("测试结果");
    printf("%d 通过, %d 失败\n", passed, failed);

    return failed > 0 ? 1 : 0;
}
