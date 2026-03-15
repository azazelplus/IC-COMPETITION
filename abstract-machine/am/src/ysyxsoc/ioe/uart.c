#include "../npc.h"
#include <am.h>

void __am_uart_config(AM_INPUT_CONFIG_T *cfg) { cfg->present = false; }
void __am_uart_rx(AM_UART_RX_T *rx) {
  while (inb(SERIAL_PORT + SERIAL_IIR_OFFSET) != 0b11000100 &&
         inb(SERIAL_PORT + SERIAL_IIR_OFFSET) != 0b11001100)
    ;
  rx->data = inb(SERIAL_PORT);
}