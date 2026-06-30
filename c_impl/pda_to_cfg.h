/* pda_to_cfg.h — PDA 构造等价 CFG */

#ifndef PDA_TO_CFG_H
#define PDA_TO_CFG_H

#include "cfg.h"
#include "pda.h"

CFG pda_to_cfg(const PDA *pda);

#endif
