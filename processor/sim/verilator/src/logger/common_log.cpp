#include <common.h>
#include <cstdarg>
#include <cstdio>

static FILE *log_fp = NULL;

void init_common_log(const char *log_file_path) {
  log_fp = stdout;
  char log_file[256] = {};
  if (log_file_path != NULL) {
    snprintf(log_file, sizeof(log_file), "%s/common.log", log_file_path);
    FILE *fp = fopen(log_file, "w");
    Assert(fp, "Can not open '%s'", log_file_path);
    log_fp = fp;
  }
  Log("Log is written to %s", log_file[0] ? log_file : "stdout");
}

void common_log_write(const char *format, ...) {
  va_list args;
  va_start(args, format);
  vfprintf(log_fp, format, args);
  va_end(args);
  fflush(log_fp);
}

void close_common_log() {
  if (log_fp != stdout) {
    fclose(log_fp);
    log_fp = NULL;
  }
}