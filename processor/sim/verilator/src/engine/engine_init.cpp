#include "cpu.h"
#include "debugger.h"
#include "engine.h"
#include "rom.h"
#include <getopt.h>
#include <signal.h>

EngineState engine_state = {.state = ENGINE_RUNNING};
static char *output_file_path = (char *)"./build"; // Log output path
static char *diff_so_file = NULL;                  // Difftest ref.so path
static char *img_file = NULL;                      // Image bin file path

static void welcome() {
  Log("Sdb: %s", MUXDEF(CONFIG_SDB, ANSI_FMT("ON", ANSI_FG_GREEN),
                        ANSI_FMT("OFF", ANSI_FG_RED)));
  Log("Log: %s", MUXDEF(CONFIG_LOG, ANSI_FMT("ON", ANSI_FG_GREEN),
                        ANSI_FMT("OFF", ANSI_FG_RED)));
  Log("Difftest: %s", MUXDEF(CONFIG_DIFFTEST, ANSI_FMT("ON", ANSI_FG_GREEN),
                             ANSI_FMT("OFF", ANSI_FG_RED)));
  printf("For help, type \"help\"\n");
}

static int parse_args(int argc, char *argv[]) {
  const struct option table[] = {
      {"diff", required_argument, NULL, 'd'},
      {"output", required_argument, NULL, 'o'},
      {"image", required_argument, NULL, 'i'},
      {"help", no_argument, NULL, 'h'},
      {0, 0, NULL, 0},
  };
  int o;
  while ((o = getopt_long(argc, argv, "-hd:o:i:", table, NULL)) != -1) {
    switch (o) {
    case 'd':
      diff_so_file = optarg;
      break;
    case 'o':
      output_file_path = optarg;
      break;
    case 'i':
      img_file = optarg;
      break;
    default:
      printf("Usage: %s [OPTION...] [args]\n\n", argv[0]);
      printf("\t-d,--diff=REF_SO        run DiffTest with reference REF_SO\n");
      printf("\t-o,--output=PATH         output log to $PATH/*.log\n");
      printf("\t-i,--image=FILE         specify image file\n");
      printf("\n");
      exit(0);
    }
  }
  return 0;
}

static void handle_interrupt(int sig) {
  engine_state.state = ENGINE_QUIT;
  Log("Interrupt received, quitting...");
}

void engine_init(int argc, char *argv[]) {
  parse_args(argc, argv);
  init_common_log(output_file_path);
  init_inst_profile_log(output_file_path);
  init_cpu(output_file_path);
  init_rom(img_file);

  IFDEF(CONFIG_SDB, init_sdb());
  IFDEF(CONFIG_LOG, init_log(output_file_path));
  IFDEF(CONFIG_DIFFTEST, init_difftest(diff_so_file));

  /* C-c exit gently */
  signal(SIGINT, handle_interrupt);

  welcome();
}
