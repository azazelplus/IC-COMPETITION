#ifndef __REFC_DIFFTEST_H__
#define __REFC_DIFFTEST_H__

#include "cpu.h"

#if defined(__GNUC__)
#define __EXPORT __attribute__((visibility("default")))
#else
#define __EXPORT
#endif

enum { DIFFTEST_TO_DUT, DIFFTEST_TO_REF };
typedef CPU_state difftest_regs_t;

#endif
