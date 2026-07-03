/* transform.c — CFG 变换流水线 */

#include "transform.h"
#include "epsilon.h"
#include "unit.h"
#include "useless.h"

CFG transform_cfg(const CFG *cfg, bool verbose) {
    /* 按课程要求固定顺序执行三步，每步返回新 CFG，方便打印中间结果。 */
    if (verbose) {
        print_section("CFG 变换流水线");
        cfg_print(cfg, "原始 CFG");
    }

    CFG c1 = eliminate_epsilon(cfg);
    if (verbose) cfg_print(&c1, "第1步: 消除 ε 产生式后");

    CFG c2 = eliminate_unit(&c1);
    if (verbose) cfg_print(&c2, "第2步: 消除单产生式后");

    CFG c3 = eliminate_useless(&c2);
    if (verbose) cfg_print(&c3, "第3步: 消除无用符号后");

    cfg_free(&c1);
    cfg_free(&c2);
    return c3;  /* c3 是返回值，不释放 */
}
