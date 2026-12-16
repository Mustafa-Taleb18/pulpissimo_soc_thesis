#include <stdint.h>
#include <stdio.h>
#include <pulp.h>
#include <archi/riscv/priv_1_11.h>
#include "boardsupport.h"

#ifndef UART_ENABLE
#define UART_ENABLE 1
#endif

#ifndef UART_CONT
#define UART_CONT 0
#endif

#if UART_CONT
#include "io_mux.h"
#include "hal/udma/udma_v3.h"
#include "hal/udma/uart/udma_uart_v1.h"

#define CONT_UART_ID    0
#ifndef CONT_BYTES
#define CONT_BYTES      8192
#endif

static uint8_t cont_tx_buf[CONT_BYTES] __attribute__((aligned(16)));
static uint8_t cont_rx_buf[CONT_BYTES] __attribute__((aligned(16)));
static unsigned int cont_rx_base;
static unsigned int cont_tx_base;
static unsigned int cont_rx_reg;
static unsigned int cont_tx_reg;

static inline void cont_pad_setup(io_mux_pad_e pad, io_mux_mode_e mode, uint8_t tx_en, uint8_t rx_en)
{
  const uint32_t mux_addr = ARCHI_PAD_CFG_ADDR + pad * IO_MUX_PAD_REG_SEPARATION + IO_MUX_PAD_MUX_SEL_REG_OFFSET;
  uint32_t mux_reg = pulp_read32(mux_addr);
  mux_reg = bitfield_field32_write(mux_reg, PULPISSIMO_PADFRAME_ALL_PADS_CONFIG_PAD_IO00_MUX_SEL_PAD_IO00_MUX_SEL_FIELD, mode);
  pulp_write32(mux_addr, mux_reg);

  const uint32_t cfg_addr = ARCHI_PAD_CFG_ADDR + pad * IO_MUX_PAD_REG_SEPARATION + IO_MUX_PAD_CFG_REG_OFFSET;
  uint32_t cfg_reg = pulp_read32(cfg_addr);
  cfg_reg = bitfield_bit32_write(cfg_reg, PULPISSIMO_PADFRAME_ALL_PADS_CONFIG_PAD_IO00_CFG_TX_EN_BIT, tx_en);
  cfg_reg = bitfield_bit32_write(cfg_reg, PULPISSIMO_PADFRAME_ALL_PADS_CONFIG_PAD_IO00_CFG_RX_EN_BIT, rx_en);
  pulp_write32(cfg_addr, cfg_reg);
}

static void cont_udma_init(void)
{
  for (int i = 0; i < CONT_BYTES; i++) {
    cont_tx_buf[i] = (uint8_t)(0x41 + (i % 26));
    cont_rx_buf[i] = 0;
  }

  /* Route UART0 TX -> PAD_GPIO00 (w_uart_rx) and UART0 RX <- PAD_GPIO01 (w_uart_tx) */
  cont_pad_setup(PAD_GPIO00, PAD_MODE_UART0_TX, 1, 0);
  cont_pad_setup(PAD_GPIO01, PAD_MODE_UART0_RX, 0, 1);

  int periph_id = ARCHI_UDMA_UART_ID(CONT_UART_ID);
  int rx_ch     = UDMA_EVENT_ID(periph_id);

  plp_udma_cg_set(plp_udma_cg_get() | (1u << periph_id));
  /* clkdiv = 0 -> max baudrate (PERIPH_CLK / 16 = 3.125 Mbaud at 50 MHz) */
  plp_uart_setup(CONT_UART_ID, 0, 0);

  cont_rx_base  = hal_udma_channel_base(rx_ch);
  cont_tx_base  = hal_udma_channel_base(rx_ch + 1);
  cont_rx_reg   = UDMA_UART_RX_ADDR(CONT_UART_ID);
  cont_tx_reg   = UDMA_UART_TX_ADDR(CONT_UART_ID);
}

static inline void cont_udma_arm(void)
{
  plp_udma_enqueue(cont_rx_base, (uint32_t)cont_rx_buf, CONT_BYTES,
                   UDMA_CHANNEL_CFG_EN | UDMA_CHANNEL_CFG_SIZE_8);
  plp_udma_enqueue(cont_tx_base, (uint32_t)cont_tx_buf, CONT_BYTES,
                   UDMA_CHANNEL_CFG_EN | UDMA_CHANNEL_CFG_SIZE_8);
}

static inline uint32_t cont_udma_stop_and_count(void)
{
  uint32_t rem = pulp_read32(cont_rx_reg + UDMA_CHANNEL_SIZE_OFFSET);
  pulp_write32(cont_tx_reg + UDMA_CHANNEL_CFG_OFFSET, UDMA_CHANNEL_CFG_CLEAR);
  pulp_write32(cont_rx_reg + UDMA_CHANNEL_CFG_OFFSET, UDMA_CHANNEL_CFG_CLEAR);
  return (rem <= CONT_BYTES) ? (CONT_BYTES - rem) : 0;
}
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
#if UART_CONT
  cont_udma_init();
#endif
}

void __attribute__((noinline)) start_trigger(void)
{
#if UART_CONT
  cont_udma_arm();
  asm volatile ("" ::: "memory");
#endif
  start_cycles = read_mcycle();
}

void __attribute__((noinline)) stop_trigger(void)
{
  uint32_t end_cycles = read_mcycle();
  uint32_t elapsed = end_cycles - start_cycles;
#if UART_CONT
  uint32_t rx_done = cont_udma_stop_and_count();
#endif
  embench_last_cycles = elapsed;
#if UART_ENABLE
  printf("CYCLES: %u\n", elapsed);
#if UART_CONT
  printf("UART_RX_BYTES: %u\n", rx_done);
#endif
#endif
}
