/* transform.c — CFG 变换流水线 */

#include "transform.h"
#include "epsilon.h"
#include "unit.h"
#include "useless.h"

CFG transform_cfg(const CFG *cfg, bool verbose) {
    /* 三步变换固定按课程要求顺序执行：
       1. 消除 epsilon 产生式
       2. 消除单产生式
       3. 消除无用符号

       每一步都返回一个新的 CFG。这样既方便打印中间结果，
       也避免后一步算法意外修改前一步结果导致调试困难。 */
    if (verbose) {
        print_section("CFG 变换流水线");
        cfg_print(cfg, "原始 CFG");
    }

    /* 第一步可能引入新的开始符号 S'，以保留原语言中的空串。 */
    CFG c1 = eliminate_epsilon(cfg);
    if (verbose) cfg_print(&c1, "第1步: 消除 ε 产生式后");

    /* 第二步会把 A=>*B=>alpha 的单产生式链压缩为 A=>alpha。 */
    CFG c2 = eliminate_unit(&c1);
    if (verbose) cfg_print(&c2, "第2步: 消除单产生式后");

    /* 最后清理非生成符号和不可达符号，使输出文法更简洁。 */
    CFG c3 = eliminate_useless(&c2);
    if (verbose) cfg_print(&c3, "第3步: 消除无用符号后");

    /* c3 是返回值，不能释放；中间结果 c1/c2 已经不再需要。 */
    cfg_free(&c1);
    cfg_free(&c2);
    return c3;
}
