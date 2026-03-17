#include "engine.h"

int main(int argc, char *argv[]) {
  engine_init(argc, argv);
  engine_start();
  engine_close();
  return !engine_ret_good();
}
