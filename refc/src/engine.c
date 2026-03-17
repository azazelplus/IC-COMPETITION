#include "engine.h"
#include "cpu.h"
#include "memory.h"
#include "isa.h"

#include <errno.h>
#include <getopt.h>
#include <signal.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <sys/types.h>

EngineState engine_state = {.state = ENGINE_RUNNING};
static EngineArgs g_args = {
    .image_file = NULL,
    .output_dir = "./build",
    .max_inst = 0,
};
static FILE *log_fp = NULL;

const EngineArgs *engine_args(void) { return &g_args; }

void common_log_write(const char *format, ...) {
  if (log_fp == NULL) {
    return;
  }
  va_list args;
  va_start(args, format);
  vfprintf(log_fp, format, args);
  va_end(args);
  fflush(log_fp);
}

static void ensure_output_dir(const char *path) {
  if (path == NULL) {
    return;
  }
  if (mkdir(path, 0755) != 0 && errno != EEXIST) {
    panic("Can not create '%s'", path);
  }
}

static void init_common_log(const char *path) {
  ensure_output_dir(path);
  if (path == NULL) {
    log_fp = stdout;
    return;
  }
  char log_file[512];
  snprintf(log_file, sizeof(log_file), "%s/common.log", path);
  log_fp = fopen(log_file, "w");
  Assert(log_fp, "Can not open '%s'", log_file);
  Log("Log is written to %s", log_file);
}

static void close_common_log(void) {
  if (log_fp != NULL && log_fp != stdout) {
    fclose(log_fp);
  }
  log_fp = NULL;
}

static void welcome(void) {
  Log("refc simulator started");
  Log("ROM [%08x, %08x], RAM [%08x, %08x]", ROM_BASE, ROM_BASE + ROM_SIZE - 1,
      RAM_BASE, RAM_BASE + RAM_SIZE - 1);
  if (g_args.image_file != NULL) {
    Log("Image: %s", g_args.image_file);
  }
}

static int parse_args(int argc, char *argv[]) {
  const struct option table[] = {
      {"image", required_argument, NULL, 'i'},
      {"output", required_argument, NULL, 'o'},
      {"max-inst", required_argument, NULL, 'm'},
      {"help", no_argument, NULL, 'h'},
      {0, 0, NULL, 0},
  };
  int o;
  while ((o = getopt_long(argc, argv, "hi:o:m:", table, NULL)) != -1) {
    switch (o) {
    case 'i': g_args.image_file = optarg; break;
    case 'o': g_args.output_dir = optarg; break;
    case 'm': g_args.max_inst = strtoull(optarg, NULL, 0); break;
    default:
      printf("Usage: %s --image=FILE [--output=DIR] [--max-inst=N]\n", argv[0]);
      exit(0);
    }
  }
  return 0;
}

static void handle_interrupt(int sig) {
  (void)sig;
  set_engine_state(ENGINE_QUIT, cpu.pc, engine_state.halt_ret);
  Log("Interrupt received, quitting...");
}

void engine_init(int argc, char *argv[]) {
  parse_args(argc, argv);
  init_common_log(g_args.output_dir);
  signal(SIGINT, handle_interrupt);
  init_mem();
  load_image(g_args.image_file);
  init_cpu();
  init_isa();
  welcome();
}

void engine_start(void) {
  cpu_exec(g_args.max_inst);
}

void engine_close(void) {
  const char *status = NULL;
  if (engine_state.state == ENGINE_ABORT) {
    status = ANSI_FMT("ABORT", ANSI_FG_RED);
  } else if (engine_state.state == ENGINE_QUIT) {
    status = ANSI_FMT("QUIT", ANSI_FG_YELLOW);
  } else if (engine_state.halt_ret == 0) {
    status = ANSI_FMT("HIT GOOD TRAP", ANSI_FG_GREEN);
  } else {
    status = ANSI_FMT("HIT BAD TRAP", ANSI_FG_RED);
  }
  Log("%s at pc = " FMT_WORD ", insts = %lu", status, engine_state.halt_pc,
      g_nr_guest_inst);
  close_common_log();
}
