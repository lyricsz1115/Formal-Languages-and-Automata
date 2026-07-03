/* io_utils.h — 从文本文件读取 CFG/PDA */

#ifndef IO_UTILS_H
#define IO_UTILS_H

#include "cfg.h"
#include "pda.h"

/* 从文本文件读取 CFG。
   支持格式示例：
     start=S
     S -> a | b A | B | c c D
     A -> a b B | epsilon

   约定：右部符号用空格分隔；epsilon 或 ε 表示空串。 */
bool load_cfg_from_file(const char *path, CFG *cfg, char *err, int err_size);

/* 从 FILE* 流读取 CFG（调用者负责打开和关闭流）。
   与 load_cfg_from_file 使用相同的解析逻辑，便于支持 stdin / tmpfile。 */
bool load_cfg_from_stream(FILE *fp, CFG *cfg, char *err, int err_size);

/* 从文本文件读取 PDA。
   支持格式示例：
     states=q0,q1
     input=a,b
     stack=B,z0
     start=q0
     bottom=z0
     trans q0 b z0 -> q0 B z0
     trans q0 a B -> q1 epsilon

   trans 行含义：trans 当前状态 输入符号 栈顶 -> 下一状态 压栈符号串。
   输入符号和压栈符号串都可写 epsilon 或 ε 表示空。 */
bool load_pda_from_file(const char *path, PDA *pda, char *err, int err_size);

/* 从 FILE* 流读取 PDA（调用者负责打开和关闭流）。
   与 load_pda_from_file 使用相同的解析逻辑。 */
bool load_pda_from_stream(FILE *fp, PDA *pda, char *err, int err_size);

#endif
