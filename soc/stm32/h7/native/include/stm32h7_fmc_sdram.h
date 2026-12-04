#ifndef __MODULES_ST_STM32H7_INCLUDE_STM32H7_FMC_SDRAM_H
#define __MODULES_ST_STM32H7_INCLUDE_STM32H7_FMC_SDRAM_H

#include <nuttx/typed/driver.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct stm32h7_fmc_sdram_hw_config
{
  uint32_t cpu_base;          /* 0xC0000000 (Bank 1) or 0xD0000000 (Bank 2) */
  uint32_t size_bytes;        /* Power-of-2 in [1 MB, 256 MB] */
  uint16_t refresh_count;     /* 13-bit FMC_SDRTR.COUNT in [41, 8191] */
  uint8_t  bank;              /* 1 = Bank 1, 2 = Bank 2 */
  uint8_t  bus_width;         /* 8, 16, or 32 */
  uint8_t  column_bits;       /* 8..11 */
  uint8_t  row_bits;          /* 11..13 */
  uint8_t  internal_banks;    /* 2 or 4 */
  uint8_t  cas_latency;       /* 1, 2, or 3 */
  uint8_t  sd_clock_divider;  /* 2 or 3 */
  uint8_t  read_pipe_delay;   /* 0, 1, or 2 */
  uint8_t  load_to_active;    /* tMRD: 1..16 */
  uint8_t  exit_self_refresh; /* tXSR: 1..16 */
  uint8_t  self_refresh;      /* tRAS: 1..16 */
  uint8_t  row_cycle;         /* tRC:  1..16 */
  uint8_t  write_recovery;    /* tWR:  1..16 */
  uint8_t  rp_delay;          /* tRP:  1..16 */
  uint8_t  rcd_delay;         /* tRCD: 1..16 */
  uint8_t  auto_refresh_num;  /* 1..16 (typically 8) */
  uint8_t  cache_policy;      /* os_cache_policy */
  bool     read_burst;
  bool     write_protection;
  bool     allow_execute;
  bool     add_to_heap;
};

OS_DRIVER_DECLARE(stm32h7_fmc_sdram_driver, struct stm32h7_fmc_sdram_hw_config);

#ifdef __cplusplus
}
#endif

#endif /* __MODULES_ST_STM32H7_INCLUDE_STM32H7_FMC_SDRAM_H */
