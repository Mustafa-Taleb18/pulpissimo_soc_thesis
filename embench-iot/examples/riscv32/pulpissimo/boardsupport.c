#include <stdint.h>
#include <stdio.h>
#include <pulp.h>
#include <archi/riscv/priv_1_11.h>
#include "boardsupport.h"

#ifndef UART_ENABLE
#define UART_ENABLE 1
#endif

static uint32_t start_cycles = 0;
volatile uint32_t embench_last_cycles = 0;

static inline uint32_t read_mcycle(void)
{
  uint32_t cycles;
  asm volatile ("csrr %0, mcycle" : "=r"(cycles));
  return cycles;
}

void initialise_board(void)
{
  /* Clear bit 0 of CSR_MCOUNTINHIBIT (0x320) so mcycle increments */
  asm volatile ("csrc %0, 0x1" :: "i"(CSR_MCOUNTINHIBIT));
}

void start_trigger(void)
{
  start_cycles = read_mcycle();
}

void stop_trigger(void)
{
  uint32_t end_cycles = read_mcycle();
  uint32_t elapsed = end_cycles - start_cycles;
  embench_last_cycles = elapsed;
#if UART_ENABLE
  printf("CYCLES: %u\n", elapsed);
#endif
}