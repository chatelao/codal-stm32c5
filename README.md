# codal-stm32c5

CODAL hardware target for the **Seeed Studio XIAO STM32C5** (`STM32C5A3CG`, Arm Cortex-M33 @ 144 MHz, 1 MB Flash, 256 KB SRAM, TinyUF2 bootloader `XIAOC5BOOT` at `0x08008000`, family ID `0x00C5C5C5`).

## Architecture

- Uses trimmed CMSIS Core (`ARM-software/CMSIS_6`, Apache-2.0) and STMicroelectronics `stm32c5xx-dfp` / `stm32c5xx-drivers` LL headers pinned at **2.2.0** (BSD-3-Clause).
- `-mcpu=cortex-m33 -mthumb -mfloat-abi=soft` for Phase 1.
- See [docs/PLAN.md](docs/PLAN.md) for the full ecosystem implementation plan.
