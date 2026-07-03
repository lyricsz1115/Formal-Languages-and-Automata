/* repl.h — 交互式 REPL 模式公共接口 */

#ifndef REPL_H
#define REPL_H

/* 运行交互式 REPL 循环。
   返回 0 表示正常退出，非 0 表示内部错误。 */
int repl_run(void);

#endif
