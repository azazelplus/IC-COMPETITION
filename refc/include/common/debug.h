#ifndef __REFC_DEBUG_H__
#define __REFC_DEBUG_H__

#include "common/ansifmt.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void common_log_write(const char *format, ...);

#define _Log(...) do { printf(__VA_ARGS__); common_log_write(__VA_ARGS__); } while (0)
#define Log(format, ...) _Log(ANSI_FMT("[%s:%d %s] " format, ANSI_FG_BLUE) "\n", __FILE__, __LINE__, __func__, ##__VA_ARGS__)
#define Assert(cond, format, ...) do { if (!(cond)) { fflush(stdout); fprintf(stderr, ANSI_FMT(format, ANSI_FG_RED) "\n", ##__VA_ARGS__); abort(); } } while (0)
#define panic(format, ...) Assert(0, format, ##__VA_ARGS__)
#define error_log(format, ...) do { fflush(stdout); fprintf(stderr, ANSI_FMT(format, ANSI_FG_RED) "\n", ##__VA_ARGS__); } while (0)

#endif
