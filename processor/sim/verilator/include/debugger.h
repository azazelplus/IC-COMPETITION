#ifndef __DEBUGGER_H__
#define __DEBUGGER_H__

void init_common_log(const char *log_file);
void common_log_write(const char *format, ...);
void close_common_log();

void init_inst_profile_log(const char *log_file_path);
void inst_profile_log_step();
void close_inst_profile_log();

void init_sdb();
void sdb_step();
void sdb_mainloop();
void close_sdb();

void init_log(const char *log_file_path);
void log_step();
void close_log();

void init_difftest(const char *diff_so_file);
void difftest_step();
void close_difftest();

#endif