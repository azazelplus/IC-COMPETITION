#include "rom.h"

extern "C" void rom_read(int raddr, int *rdata) {
  int raddr_offset = raddr - ROM_OFFSET;
  Assert(raddr_offset >= 0 && raddr_offset < ROM_SIZE,
         "Invalid rom address: " FMT_WORD, raddr);
  uint32_t val = rom[raddr_offset] | (rom[raddr_offset + 1] << 8) |
                 (rom[raddr_offset + 2] << 16) | (rom[raddr_offset + 3] << 24);
  *rdata = val;
}
