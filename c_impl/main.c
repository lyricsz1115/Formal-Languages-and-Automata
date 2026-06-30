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

int main(int argc, char *argv[]) {
    configure_console_encoding();

    int passed = 0, failed = 0;

    if (argc <= 1 || strcmp(argv[1], "task1") == 0 || strcmp(argv[1], "all") == 0) {
        print_section("任务一: 上下文无关文法变换算法");
        if (test_task1_main() == 0) {
            printf("\n任务一测试: 通过 ✓\n");
            passed++;
        } else {
            printf("\n任务一测试: 失败 ✗\n");
            failed++;
        }
    }

    if (argc <= 1 || strcmp(argv[1], "task2") == 0 || strcmp(argv[1], "all") == 0) {
        print_section("任务二: PDA → CFG 构造与变换");
        if (test_task2_main() == 0) {
            printf("\n任务二测试: 通过 ✓\n");
            passed++;
        } else {
            printf("\n任务二测试: 失败 ✗\n");
            failed++;
        }
    }

    if (argc <= 1 || strcmp(argv[1], "extra") == 0 || strcmp(argv[1], "all") == 0) {
        print_section("额外测试: 边界情况与模块验证");
        if (test_extra_main() == 0) {
            printf("\n额外测试: 全部通过 ✓\n");
            passed++;
        } else {
            printf("\n额外测试: 存在失败 ✗\n");
            failed++;
        }
    }

    print_section("测试结果");
    printf("%d 通过, %d 失败\n", passed, failed);

    return failed > 0 ? 1 : 0;
}
