/* H723 memory facts exported through the target ABI inventory. */
#pragma once

#define H723_FLASH_BASE     0x08000000u
#define H723_DTCM_BASE      0x20000000u
#define H723_AXI_SRAM_BASE  0x24000000u
#define H723_SRAM1_BASE     0x30000000u
#define H723_SRAM2_BASE     0x30004000u
#define H723_SRAM4_BASE     0x38000000u

#define H723_DTCM_SIZE      (128 * 1024)
#define H723_AXI_SRAM_SIZE  (320 * 1024)
#define H723_SRAM1_SIZE     (16 * 1024)
#define H723_SRAM2_SIZE     (16 * 1024)
#define H723_SRAM4_SIZE     (16 * 1024)
