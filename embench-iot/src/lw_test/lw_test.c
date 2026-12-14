#include <stdint.h>
#include "support.h"

static uint32_t mem_word = 0x12345678U;

void initialise_benchmark (void) {}
void warm_caches (int heat) { (void) heat; }

int
benchmark (void)
{
  uint32_t val;
  asm volatile ("lw %0, 0(%1)" : "=r"(val) : "r"(&mem_word));
  return (int) val;
}

int
verify_benchmark (int res)
{
  return (uint32_t) res == 0x12345678U;
}
