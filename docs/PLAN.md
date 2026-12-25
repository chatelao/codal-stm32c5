# Implementation Plan: Add Seeed Studio XIAO STM32C5 to the Ecosystem

> [!IMPORTANT]
> **Status:** Phase 1 **Complete** (`codal-stm32c5@v0.1.0`, `pxt-common-packages`, `pxt-maker`, GitHub Actions CI + Unicorn Cortex-M33 E2E emulation passing). Phase 2 **In Progress** (CODAL `STM32C5Battery`, `STM32C5HeatedIMU`, `STM32C5FDCAN`, MakeCode `libs/can` + `libs/can---stm32c5`, and Renode `.repl`/`.robot` scaffolding landed).
> **Scope:** `chatelao/codal-stm32c5` + `chatelao/pxt-common-packages` + `chatelao/pxt-maker` (Unicorn + Renode emulation; `chatelao/qemu` not modified).
>
> ### Implementation Progress Snapshot
> - **Done (Phase 1):** `codal-stm32c5` (trimmed CMSIS_6 + ST `stm32c5xx-dfp`/LL `2.2.0`, 144 MHz HSIS + 4WS FLASH + ICACHE, 98-IRQ startup + `SCB->VTOR`, 4-arg Cortex-M33 `swap_context`, safe boot defaults `PB14=HIGH`/`PA8=LOW`/`PA15=LOW`, `STM32C5Pin` GPIO/ADC1/TIM1+TIM2 PWM, `STM32C5LowLevelTimer` TIM5, `STM32C5I2C`, `STM32C5SPI`); `pxt-common-packages/libs/core---stm32c5` (`DEV_NUM_PINS=80`, UB-safe `IS_ANALOG_PIN`); `pxt-maker` (`variants.stm32c5`, `seeed-xiao-stm32c5`, docs, SVGs, `xiao-stm32c5-verify.js`, `gh-pages.yml`, `stm32c5-ci.yml`).
> - **Done (Phase 2a & Emulation):** `STM32C5Battery` (`PA15`/`PA4`), `STM32C5HeatedIMU` (`LSM6DS3TR-C` @ `I2C2` `0x6A` + `PA8` heater PID with 60% duty cap & 55.0 °C hard cutoff), `STM32C5FDCAN` (Bosch M_CAN `FDCAN2`/`FDCAN1`, Classical + FD + loopback, `PB14` standby), `pxt-common-packages` + `pxt-maker` `libs/can` & `libs/can---stm32c5`, Unicorn 2.1.4 Cortex-M33 E2E firmware test (`tests/e2e-xiao-stm32c5-blink` + `tests/emu-xiao-stm32c5.py --expect-app`), and Renode platform/Robot test (`tests/renode/xiao_stm32c5.{repl,robot}`).
> - **Remaining (Phase 2b & Phase 3):**
>   1. MakeCode IMU (`libs/accelerometer` / `gyroscope` / heated-IMU) and Battery packages + simulator UI panels.
>   2. Expose rear pogo pads (`D11`–`D15`) in `seeed-xiao-stm32c5/device.d.ts` & `board.json` and add `STM32C5Serial` (`codal::Serial`) + `libs/serial` wiring if UART blocks are needed.
>   3. Wire `antmicro/renode-test-action` job into `.github/workflows/stm32c5-ci.yml` to run `tests/renode/xiao_stm32c5.robot` (testing `CAN.MCAN2`, `I2C2` IMU, timers) in CI alongside Unicorn.
>   4. Schematic-gated: 16 MB external NOR Flash (`XSPI`/`SNORFS`), 64 KB user data flash `settings` backend, USB 2.0 FS CDC / 1200-bps bootloader touch, and physical XIAO STM32C5 hardware verification.

---

## 1. Executive Summary & Core Architectural Decision

The **Seeed Studio XIAO STM32C5** (released Nov 2026) is the first STM32-based XIAO board. It pairs an **STM32C5A3CG** (Arm Cortex-M33 @ 144 MHz, 1 MB Flash, 256 KB SRAM) with a factory **TinyUF2** bootloader (`0x08008000`, family ID `0x00C5C5C5`, volume `XIAOC5BOOT`), dual native **CAN FD** controllers (one with an onboard TI TCAN3403-Q1 transceiver), a heated **LSM6DS3TR-C** 6-axis IMU, and **16 MB** external NOR Flash.

### Key Finding: Do NOT reuse legacy `core---stm32`
The existing `core---stm32` in `pxt-common-packages` and `pxt-maker` is tightly coupled to legacy `STM32F1` / `STM32F4` targets (`lancaster-university/codal-big-brainpad`, `codal-jacdac-feather`) using `pext/yotta:latest`, `ZPin`/`ZSPI`/`ZI2C`/`TIM5->CNT`, `DEV_NUM_PINS = 64` (only `PA_0..PD_15`, **missing `PE_2` used by `D8/SPI3_SCK`**), and STM32F4-specific PLL/RTC/UUID/Flash registers.

### Recommended Architecture
Follow the exact pattern used for `XIAO RA4M1` and `RP2350`:
1. Create a **new isolated CMake CODAL repository**: `chatelao/codal-stm32c5` (built with `pext/arm:gcc12`, matching `codal-ra4m1` and `codal-pi-pico2`).
2. Add a **new platform core package**: `core---stm32c5` in `pxt-common-packages` and `pxt-maker` (do not touch `core---stm32` or `mixer---stm32` to avoid regressing `nucleo-f411re`, `jacdac-brain-f4`, and `bluepill`).
3. Add a **new hardware variant `"stm32c5"`** and board package **`libs/seeed-xiao-stm32c5`** in `pxt-maker`.
4. Keep **`pxt` (`pxt-core`) changes optional** — existing Thumb-1 emitter, UF2 packer, and `codal` build engine already support the v1 TinyUF2 drag-and-drop flow.
5. Keep **`qemu` emulation as a separate Phase 3 effort** — the current `chatelao/qemu` repo is on `esp-develop` (QEMU 9.2.2) with no `arm-softmmu` CI, no STM32C5/Bosch M_CAN/LSM6DS3 models.

### System Overview

```mermaid
flowchart LR
    subgraph Hardware["Seeed Studio XIAO STM32C5"]
        MCU["STM32C5A3CG (Cortex-M33, 144 MHz)"]
        UF2["TinyUF2 @ 0x08000000 (32 KB)"]
        CAN["FDCAN2 + TCAN3403-Q1"]
        IMU["LSM6DS3TR-C @ I2C2 (0x6A) + Heater"]
        XFLASH["16 MB External NOR Flash"]
    end

    subgraph CODAL["New Repo: codal-stm32c5"]
        TARGET["target.json + CMakeLists.txt + ld/stm32c5.ld"]
        DRIVERS["Pin / Timer / ADC / PWM / I2C / SPI / UART"]
        EXT["Phase 2: FDCAN / IMU / Heater / Storage / BAT"]
    end

    subgraph PXT["MakeCode Ecosystem"]
        CP["pxt-common-packages: core---stm32c5 (+ optional modules)"]
        PM["pxt-maker: variant stm32c5 + seeed-xiao-stm32c5 + docs + CI"]
        PC["pxt (pxt-core): no mandatory v1 changes"]
    end

    subgraph EMU["Phase 3 (Optional): qemu"]
        QSOC["stm32c5a3_soc + xiao_stm32c5 machine + qtests"]
    end

    CODAL --> CP --> PM
    PC -.-> PM
    PM -->|"UF2 (0x00C5C5C5 @ 0x08008000)"| UF2
    PM -.->|"Phase 3 ELF"| QSOC
```

---

## 2. Verified Hardware Specification & Pin Map

Sources: Seeed Studio Wiki (`xiao_stm32c5_getting_started`, `xiao_stm32c5_pin_multiplexing`, `xiao_stm32c5_with_micropython`), `Seeed-Studio/micropython-seeed-boards`, STMicroelectronics `STM32C5A3CG` product page.

### 2.1 Core Specifications
| Property | Value |
| --- | --- |
| Form factor / logic | XIAO (21 × 17.8 mm), castellated edge + rear pogo pads, 3.3 V logic |
| MCU / package | STMicroelectronics `STM32C5A3CG` (UFQFPN48) |
| CPU | Arm Cortex-M33 @ up to 144 MHz, FPU (SP), DSP, MPU, 8 KB ICACHE (ART) |
| Internal Flash | 1 MB dual-bank w/ ECC (`0x08000000..0x080FFFFF`) + 64 KB user data flash + 4.5 KB OTP |
| SRAM | 256 KB (`0x20000000..0x2003FFFF`, 128 KB w/ ECC) |
| External Flash | 16 MB NOR Flash (via XSPI/Octo-SPI — **exact IC & pins TBD from schematic**) |
| Clocks | 48 MHz ±10 ppm HSE crystal; 144 MHz HSI; 32 kHz LSI |
| USB | USB-C, USB 2.0 Full Speed (12 Mbps) on `PA11`/`PA12` |
| Bootloader | Factory **TinyUF2** (`0x08000000..0x08007FFF`, 32 KB) |
| UF2 volume / ID / offset | `XIAOC5BOOT` / **`0x00C5C5C5`** (`12961221`) / **`0x08008000`** |
| Usable app Flash | `0x08008000..0x080FFFFF` = **992 KB** (`0xF8000`) |
| Bootloader entry | Double-tap Reset (v1); 1200-bps USB CDC touch (supported by Seeed BSP; Phase 2) |
| Onboard peripherals | `LSM6DS3TR-C` IMU (I2C2 `0x6A`) + PWM heater; `TCAN3403-Q1` on `FDCAN2` (120 Ω JP1 default-on); LiPo charger + divider |
| ST SDK note | `STMicroelectronics/STM32CubeC5` (v2.2.0+) uses **HAL2 + LL + CMSIS** (not legacy HAL1) |

### 2.2 Complete Pin Map & Proposed `DAL` Encoding
Use standard STM32 nibble encoding `(port << 4) | pin` (same base as `core---stm32`, extended to Port E — **`DEV_NUM_PINS = 80`** minimum so `PE_2` fits):

| XIAO Signal | MCU Pin | `DAL` ID | Hex | Alternate Functions / Notes |
| --- | --- | --- | --- | --- |
| `D0` / `A0` | `PA0` | `PA_0` | `0x00` | `ADC1_IN0`, `TIM2_CH1` (AF1), GPIO |
| `D1` / `A1` | `PA1` | `PA_1` | `0x01` | `ADC1_IN1`, GPIO |
| `D2` / `A2` | `PA2` | `PA_2` | `0x02` | `ADC1_IN2`, GPIO |
| `D3` / `A3` | `PA3` | `PA_3` | `0x03` | `ADC1_IN3`, `TIM2_CH4` (AF1), GPIO |
| `D4` / `SDA` | `PB7` | `PB_7` | `0x17` | `I2C1_SDA`, GPIO (external header I2C) |
| `D5` / `SCL` | `PB6` | `PB_6` | `0x16` | `I2C1_SCL`, GPIO (external header I2C) |
| `D6` / `TX` | `PA9` | `PA_9` | `0x09` | `USART1_TX`, GPIO (also MicroPython REPL UART) |
| `D7` / `RX` | `PA10` | `PA_10` | `0x0A` | `USART1_RX`, GPIO |
| `D8` / `SCK` | `PE2` | `PE_2` | `0x42` | `SPI3_SCK`, GPIO (**requires Port E in `DEV_NUM_PINS`!**) |
| `D9` / `MISO` | `PB0` | `PB_0` | `0x10` | `SPI3_MISO`, GPIO |
| `D10` / `MOSI` | `PB15` | `PB_15` | `0x1F` | `SPI3_MOSI`, GPIO |
| `D11` | `PB8` | `PB_8` | `0x18` | `FDCAN1_RX` (rear pogo pad; needs external transceiver) |
| `D12` | `PB9` | `PB_9` | `0x19` | `FDCAN1_TX` (rear pogo pad; needs external transceiver) |
| `D13` | `PB5` | `PB_5` | `0x15` | `FDCAN2_RX` (onboard `TCAN3403-Q1`; rear pogo pad) |
| `D14` | `PB13` | `PB_13` | `0x1D` | `FDCAN2_TX` (onboard `TCAN3403-Q1`; rear pogo pad) |
| `D15` / `CAN_STB` | `PB14` | `PB_14` | `0x1E` | `TCAN3403-Q1` standby (active-high; **drive LOW for normal**) |
| `CAN_H` / `CAN_L` | — | — | — | Differential bus pads (`TCAN3403-Q1`), 120 Ω `JP1` |
| `BAT_EN` | `PA15` | `PA_15` | `0x0F` | Enables `TPS22916CNYFPR` battery divider switch |
| `BAT_READ` | `PA4` | `PA_4` | `0x04` | `ADC1_IN4`, reads `VBAT / 2` (2× 10 kΩ divider) |
| `USER_LED` | `PB12` | `PB_12` | `0x1C` | Green user LED, **active-low** (`CFG_PIN_CONFIG_ACTIVE_LO`) |
| `CHARGE_LED` | — | — | — | Charger IC `NCHG` (red; not MCU-controlled) |
| `IMU_SDA` | `PB4` | `PB_4` | `0x14` | `I2C2_SDA`, onboard `LSM6DS3TR-C` @ `0x6A` |
| `IMU_SCL` | `PB3` | `PB_3` | `0x13` | `I2C2_SCL`, onboard `LSM6DS3TR-C` @ `0x6A` |
| `IMU_INT` | `PC13` | `PC_13` | `0x2D` | `LSM6DS3TR-C` `INT1` |
| `IMU_HEATER_PWM` | `PA8` | `PA_8` | `0x08` | `TIM1_CH1` PWM for IMU heating resistors |
| `USB_D-` / `USB_D+` | `PA11` / `PA12` | `PA_11` / `PA_12` | `0x0B` / `0x0C` | USB 2.0 FS |
| `SWDIO` / `SWCLK` | `PA13` / `PA14` | `PA_13` / `PA_14` | `0x0D` / `0x0E` | SWD debug pads |
| `BOOT` / `RST` | `PH2-BOOT0` / `NRST` | — | — | System pads / buttons |

> [!WARNING]
> **Critical pinout gap to resolve before Phase 2 storage work:** External 16 MB NOR Flash chip part number and XSPI/OSPI pin assignments are **not** published in the Seeed wiki HTML tables. Inspect `Seeed-Studio-XIAO-STM32C5-v1.0.pdf` schematic or KiCad project before writing any external flash driver.

---

## 3. Repository-Level Architecture Decision: Bare-Metal vs STM32CubeC5 LL/HAL2

Because `STM32C5` is a brand-new 2026 STMicroelectronics family with **HAL2 + LL**, `codal-stm32c5` must choose its hardware layer:

| Criterion | Option A: Bare-metal register headers (like `codal-ra4m1`) | Option B: Vendored trimmed `stm32c5xx` CMSIS + LL (subset of `STM32CubeC5`) | Option C: Full `STM32CubeC5` HAL2 + CMSIS |
| --- | --- | --- | --- |
| Build time & repo size | Tiny, instant builds, zero submodule bloat | Small (~1–3 MB trimmed headers/LL), fast builds | Larger, slower builds, complex `hal_conf` |
| Register accuracy (new silicon) | High risk of typos across RCC/PLL/FDCAN/ADC/XSPI/USB | **Best:** ST-maintained device header, IRQn enum, clock/AF defines, LL helpers | High, but HAL2 API is newer and heavier for CODAL |
| Bring-up speed for Phase 1 | Slow (must transcribe RM0522 manually) | **Fastest & safest** for clocks, FDCAN, ADC, USB, Flash | Moderate (fighting HAL2 state machines/callbacks) |
| Alignment with `chatelao` repos | Matches `codal-ra4m1` | Matches `codal-nrf52` (trimmed `nrfx`) | Heavier than `codal-nrf52` |
| **Recommendation** | Acceptable only if Phase 1 is minimal GPIO+timer | **RECOMMENDED for `codal-stm32c5`** | Avoid unless TinyUSB/ST middleware requires HAL2 |

> [!TIP]
> **For `neon`/`carbon` review:** Confirm Option B (trimmed BSD-licensed CMSIS device headers + LL drivers from `STMicroelectronics/STM32CubeC5`, pinning an exact release tag) vs Option A (pure hand-written `stm32c5_regs.h` matching `codal-ra4m1`).

---

## 4. Phased Implementation Plan

### Phase 0 — Prerequisites & Hardware Verification (No Repo Code Yet)
1. Obtain and record exact details from `Seeed-Studio-XIAO-STM32C5-v1.0.pdf` / KiCad files and ST `RM0522`:
   - 16 MB external NOR Flash IC part number, bus mode (SPI/QSPI/OSPI), and GPIO pins.
   - `TCAN3403-Q1` standby polarity (verify `PB14` LOW = normal, HIGH = standby) and pull resistor state at reset.
   - `IMU_HEATER_PWM` (`PA8`) MOSFET/resistor drive circuit & safe max duty cycle (prevent thermal runaway!).
   - `USER_LED` (`PB12`) active-low confirmation.
   - `BAT_EN` (`PA15`) active polarity (verify HIGH = enable divider).
   - Exact `TinyUF2` behavior on `XIAOC5BOOT`: confirm `INFO_UF2.TXT` exists, confirm VID/PID, confirm whether `0x08008000` requires vector table alignment (`SCB->VTOR = 0x08008000`), and verify if 1200-bps CDC touch works in stock TinyUF2.
2. Decide FPU ABI (`-mfloat-abi=soft` vs `softfp`/`hard`):
   - **Recommended v1:** `-mfloat-abi=soft` (matches `codal-ra4m1` and `codal-pi-pico2`, keeps `cortex_m33_context.S` minimal with no FPU lazy-stacking bugs). Revisit `hard` FPU in Phase 2+ only if DSP/IMU fusion benchmarks justify it.
3. Verify `gcc-arm-none-eabi` version in `pext/arm:gcc12` and GitHub Actions (`gh-pages.yml`) supports `-mcpu=cortex-m33 -mthumb -mfloat-abi=soft`.
4. Confirm STM32C5 internal Flash erase/program page size and 64 KB user data flash layout for future `settings` storage.
5. Tabulate the complete `TIMx_CHy` alternate-function mapping for all 11 header pins (`D0`–`D10`) from the `STM32C5A3CG` datasheet and confirm that the 32-bit timer chosen for `STM32C5LowLevelTimer` (e.g. `TIM5`) does not conflict with any header PWM pin.

---

### Phase 1 — Minimum Viable Board Support (Blink, GPIO, Timer, ADC, PWM, I2C, SPI, TinyUF2)

Goal: Compile MakeCode Blocks/TypeScript in `pxt-maker`, emit a valid `.uf2` (`0x00C5C5C5` @ `0x08008000`), flash via `XIAOC5BOOT` (double-tap Reset), and run blink/GPIO/PWM/ADC/I2C/SPI/UART tests on hardware.

#### 4.1 New Repository: `chatelao/codal-stm32c5`
Mirror the clean CMake structure of [`codal-ra4m1`](file:///home/antigravity/chatelao/codal-ra4m1) and [`codal-pi-pico2`](file:///home/antigravity/chatelao/codal-pi-pico2):

```
codal-stm32c5/
├── CMakeLists.txt
├── target.json
├── target-locked.json
├── LICENSE
├── README.md
├── ld/
│   └── stm32c5a3cg.ld
├── cmsis/                  # Option B: trimmed CMSIS + stm32c5a3xx device + LL headers (BSD)
├── inc/
│   ├── platform_includes.h
│   ├── STM32C5.h
│   ├── STM32C5Pin.h
│   ├── STM32C5LowLevelTimer.h
│   ├── STM32C5I2C.h
│   ├── STM32C5SPI.h
│   ├── STM32C5Serial.h
│   └── (Phase 2: STM32C5FDCAN.h, STM32C5Flash.h, STM32C5HeatedIMU.h, STM32C5Battery.h)
├── source/
│   ├── startup_stm32c5a3xx.S
│   ├── cortex_m33_context.S
│   ├── codal_target_hal.cpp
│   ├── STM32C5Pin.cpp
│   ├── STM32C5LowLevelTimer.cpp
│   ├── STM32C5I2C.cpp
│   ├── STM32C5SPI.cpp
│   └── STM32C5Serial.cpp
└── samples/
    └── main.cpp
```

Key configuration values:
- **`target.json`:**
  - `device`: `"XIAO-STM32C5"`, `processor`: `"STM32C5A3CG"`, `architecture`: `"CORTEX_M33"`, `toolchain`: `"ARM_GCC"`
  - `generate_bin`: `true`, `generate_hex`: `true`
  - `definitions`: `"-DSTM32C5 -DSTM32C5A3xx -D__CORTEX_M=33"`
  - `cpu_opts`: `"-mcpu=cortex-m33 -mthumb -mfloat-abi=soft"` (matches `codal-pi-pico2`)
  - `cpp_flags`: `"-std=c++11 -fwrapv -fno-rtti -fno-threadsafe-statics -fno-exceptions -fno-unwind-tables -Wl,--gc-sections -Wl,--sort-common -Wno-ignored-qualifiers"`
  - `config`:
    - `CODAL_TIMESTAMP`: `"uint32_t"` (or `"uint64_t"` if using 32-bit timer + overflow like RP2350)
    - `PROCESSOR_WORD_TYPE`: `"uint32_t"`
    - `DEVICE_SRAM_BASE`: `"0x20000000"`, `DEVICE_SRAM_END`: `"0x20040000"` (**256 KB**)
    - `DEVICE_STACK_BASE`: `"DEVICE_SRAM_END"`, `DEVICE_STACK_SIZE`: `8192`
    - `SCHEDULER_TICK_PERIOD_US`: `4000`
    - `MESSAGE_BUS_LISTENER_MAX_QUEUE_DEPTH`: `10`
    - `DEVICE_COMPONENT_COUNT`: `32`
    - `DEVICE_HEAP_ALLOCATOR`: `1`, `DEVICE_PANIC_HEAP_FULL`: `1`
    - `DEVICE_USB`: `0` (v1 TinyUF2 only; flip to `1` in Phase 2 when TinyUSB CDC/WebUSB is added)
    - `DEVICE_DMESG`: `1`, `DEVICE_DMESG_BUFFER_SIZE`: `1024`
  - `libraries`: `codal-core` (pinned commit SHA in `target-locked.json`).
- **`CMakeLists.txt`:**
  - Set `CMAKE_SYSTEM_PROCESSOR "armv8-m.main"` (`PARENT_SCOPE`), matching [`codal-pi-pico2/CMakeLists.txt`](file:///home/antigravity/chatelao/codal-pi-pico2/CMakeLists.txt).
  - Propagate `-mcpu=cortex-m33 -mthumb -mfloat-abi=soft -T${STM32C5_LINKER_SCRIPT}` and `-Wl,--gc-sections`.
- **`ld/stm32c5a3cg.ld`:**
  - `FLASH (rx) : ORIGIN = 0x08008000, LENGTH = 992K` (32 KB reserved for TinyUF2)
  - `RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 256K`
  - Export all standard symbols expected by `codal-core` and `codal-ra4m1` (`__StackTop`, `_estack`, `__end__`, `__HeapBase`, `__HeapLimit`, `__StackLimit`, `__init_array_*`, `.isr_vector`).
- **`source/startup_stm32c5a3xx.S` & `codal_target_hal.cpp`:**
  - Set `SCB->VTOR = (uint32_t)&__isr_vector` (`0x08008000`) immediately in `Reset_Handler` (critical when launched by TinyUF2!).
  - Implement `stm32c5_clock_init()` using the onboard **48 MHz HSE crystal** (with ±10 ppm accuracy required for USB/FDCAN) → 144 MHz SYSCLK, enable 8 KB ICACHE (ART Accelerator), configure flash wait states per RM0522.
  - Implement `cortex_m33_context.S` (check whether `codal-core` generic Cortex-M context switch suffices or adapt `codal-ra4m1/source/cortex_m4_context.S` — note Cortex-M33 has identical non-FPU core register layout `r0..r12, sp, lr` under `-mfloat-abi=soft`, plus `MSPLIM`/`PSPLIM` awareness if stack guards are enabled).
  - Implement `target_get_serial()` from STM32C5 UID register (verify address in RM0522), `target_reset()` (`NVIC_SystemReset`), `target_wait_for_event()`, nested IRQ save/restore.
- **Phase 1 drivers:**
  - `STM32C5Pin`: GPIO digital I/O, pull-up/pull-down/none, `ADC1` 12-bit polling (scaled to 10-bit 0..1023 for MakeCode compatibility; `PA0..PA4`), **real hardware PWM** (unlike `codal-ra4m1`'s stub!) using the complete `D0`–`D10` `TIMx_CHy` AF table from Phase 0 (including `TIM2_CH1` on `PA0`, `TIM2_CH4` on `PA3`, `TIM1_CH1` on `PA8`).
  - `STM32C5LowLevelTimer`: hardware 32-bit timer (`TIM5` preferred so `TIM2` remains free for `D0`/`D3` servo/buzzer PWM, verified in Phase 0).
  - `STM32C5I2C`: hardware `I2C1` (`PB6`/`PB7`) and `I2C2` (`PB3`/`PB4` for onboard IMU).
  - `STM32C5SPI`: hardware `SPI3` (`PE2`/`PB0`/`PB15`).
  - `STM32C5Serial`: hardware `USART1` (`PA9`/`PA10`, 115200 8N1; matches Seeed MicroPython REPL). Must inherit `codal::Serial` and implement `setBaud()`, `redirect()`, `read()`, `send()`, `setRxBufferSize()`, and `eventOn()` to satisfy [`libs/serial/serial-target.h`](file:///home/antigravity/chatelao/pxt-common-packages/libs/serial/serial-target.h#L16-L90) (or, if deferred to Phase 2, keep `USART1` as raw debug/DMESG output in Phase 1 and omit `"serial"` from Phase 1 `pxt.json` features/deps).
- **Safe XIAO board-specific pin defaults on boot (kept separate from generic SoC HAL):**
  - Place in a dedicated board init hook (e.g., `model/XiaoSTM32C5.cpp` or early `platform_init()` — **not** late TypeScript `init.ts`, so the heater is guaranteed off immediately at boot):
    - Drive `PB14` (`CAN_STB`) **HIGH** (standby) until FDCAN2 is explicitly opened.
    - Drive `PA8` (`IMU_HEATER_PWM`) **LOW** (off) at reset to prevent unintended heating.
    - Drive `PA15` (`BAT_EN`) **LOW** (divider disabled) at reset to avoid battery drain.
- **Tag release:** `v0.0.1` once `samples/main.cpp` builds and blinks `PB12` on hardware, with an exact `codal-core` commit SHA pinned in `target-locked.json`.

---

#### 4.2 Repository: `chatelao/pxt-common-packages`
Follow the exact pattern of commit `aa9353c` (`feat(ra4m1): add core---ra4m1 platform package`):

1. **New `libs/core---stm32c5/`:**
   - `pxt.json`: `{ "name": "core---stm32c5", "additionalFilePath": "../core" }`
   - `platform.h`:
     - Include `Image.h`, `Timer.h`, `STM32C5.h`
     - `IMAGE_BITS 4`
     - `PAGE_SIZE 256` (or verified STM32C5 flash write/page granularity)
     - `DEV_NUM_PINS 80` (covers `PA_0..PE_15`, including `PE_2` = `0x42` = `66`)
     - `DEV_PWM_PINS` / `DEV_AIN_PINS` / `DEV_ANALOG_PINS` (generated from STM32C5A3CG datasheet for `PA_0..PD_15`)
     - **Mandatory `IS_ANALOG_PIN` override (prevents C++ UB on `PE_2` = 66):** [`libs/core/pins.h`](file:///home/antigravity/chatelao/pxt-common-packages/libs/core/pins.h#L31-L33) defaults to `((DEV_ANALOG_PINS >> (id)) & 1)`, which is Undefined Behavior on a 64-bit integer when `id >= 64`. Override in `platform.h` (matching [`core---samd/platform.h`](file:///home/antigravity/chatelao/pxt-common-packages/libs/core---samd/platform.h#L57)):
       ```cpp
       #define IS_ANALOG_PIN(id) (((id) < 64) ? (((DEV_ANALOG_PINS) >> (id)) & 1) : 0)
       ```
     - `CODAL_PIN STM32C5Pin`, `CODAL_SPI STM32C5SPI`, `CODAL_I2C STM32C5I2C`, `CODAL_TIMER Timer`, **`CODAL_SERIAL codal::STM32C5Serial`** (required so [`libs/serial/serial-target.h`](file:///home/antigravity/chatelao/pxt-common-packages/libs/serial/serial-target.h#L16) does not fall back to `CODAL_MBED::Serial`)
     - `PXT_IS_READONLY(v)` → `(isTagged(v) || ((uintptr_t)(v) < 0x20000000UL))` (valid since Flash is `0x08008000..0x080FFFFF` and SRAM starts at `0x20000000`)
     - `#ifdef JUST_FOR_DAL_D_TS_CPP_WILL_IGNORE` pin enum definitions `PA_0..PE_15` (`0x00..0x4F`)
   - `platform.cpp`:
     - `pxt::allocateTimer()` → `new STM32C5LowLevelTimer()`
     - `pxt::platform_init()` → apply safe XIAO boot defaults (if not already done in `model/`) and seed RNG from `target_get_serial()` (or STM32C5 hardware TRNG)
     - `pxt::deepSleep()`, `pxt::getBootloaderConfigData()` (return `nullptr` for TinyUF2)
     - `cpu_clock_init()` → `stm32c5_clock_init()`
   - `dal.d.ts`, `enums.d.ts`, `shims.d.ts` (if tracked here; keep regenerated cleanly via `pxt build`).
2. **Existing files check (Phase 1):**
   - **Leave [`libs/core/light.cpp`](file:///home/antigravity/chatelao/pxt-common-packages/libs/core/light.cpp#L20-L25) untouched (`BITBANG_SUPPORTED 0`) in Phase 1** — adding `defined(STM32C5)` unconditionally includes `"neopixel.h"`, which would fail to compile unless `codal-stm32c5` also implements `inc/neopixel.h` + `source/neopixel.cpp` (cycle-accurate 144 MHz bitbang). Defer NeoPixel bitbang to Phase 2 if desired.
   - Do **NOT** modify `libs/core---stm32/`, `libs/mixer---stm32/`, or `libs/settings/STM32Flash.cpp` (keep legacy `STM32F4` isolated).

---

#### 4.3 Repository: `chatelao/pxt-maker`
Follow the exact file list of commit `bb1d5a3` (`feat(ra4m1): add Seeed Studio XIAO RA4M1 board support`):

1. **[`pxtarget.json`](file:///home/antigravity/chatelao/pxt-maker/pxtarget.json):**
   - Add `"libs/core---stm32c5"` and `"libs/seeed-xiao-stm32c5"` to `bundleddirs`.
   - Add `variants.stm32c5`:
     ```json
     "stm32c5": {
         "compile": {
             "hasHex": true,
             "useUF2": true,
             "webUSB": false,
             "flashChecksumAddr": 0,
             "ramSize": 262144,
             "flashEnd": 1048576,
             "uf2Family": "0x00C5C5C5",
             "deployFileMarker": "INFO_UF2.TXT",
             "openocdScript": "source [find interface/cmsis-dap.cfg]; source [find target/stm32c5x.cfg]"
         },
         "compileService": {
             "codalTarget": {
                 "name": "codal-stm32c5",
                 "url": "https://github.com/chatelao/codal-stm32c5",
                 "branch": "v0.0.1",
                 "type": "git"
             },
             "codalBinary": "XIAO-STM32C5",
             "serviceId": "codal2stm32c5",
             "dockerImage": "pext/arm:gcc12"
         }
     }
     ```
     > [!CAUTION]
     > **Important `pxt` `flashEnd` vs `flashUsableEnd` semantics:** In [`pxt/pxtlib/emitter/assembler.ts`](file:///home/antigravity/chatelao/pxt/pxtlib/emitter/assembler.ts#L1084-L1095), `totalEnd` masks the upper byte (`(lenTotal + this.baseOffset) & 0xffffff`, producing `0..1 MB`) and compares against `flashEnd`. Meanwhile, [`hexfile.ts`](file:///home/antigravity/chatelao/pxt/pxtcompiler/emitter/hexfile.ts#L357-L361) compares unmasked Intel HEX addresses (`0x08008000+`) against `flashUsableEnd` only when `flashUsableEnd` is set. Therefore, match `stm32f401` (`524288`), `rp2040` (`2097152`), and `rp2350` (`4194304`): set **`"flashEnd": 1048576`** (1 MB) and **omit `"flashUsableEnd"`**.
2. **New `libs/core---stm32c5/`:**
   - `pxt.json`: point `additionalFilePath` to `../../node_modules/pxt-common-packages/libs/core---stm32c5`, plus `cppDependencies` matching [`libs/core---ra4m1/pxt.json`](file:///home/antigravity/chatelao/pxt-maker/libs/core---ra4m1/pxt.json) (`buttons`, `light`, `lightsensor`, `switch`, `thermometer`, `lcd`, `screen---st7735`, `mixer---none`, plus `"serial": "file:../serial"` if `STM32C5Serial` is wired in Phase 1).
   - Freshly generated `dal.d.ts`, `enums.d.ts`, `shims.d.ts` — **verify `PXT_UF2_FAMILY = 12961221` (`0x00C5C5C5`)** (do not copy stale RP2040/F401 values like `core---ra4m1/dal.d.ts` had!).
3. **New `libs/seeed-xiao-stm32c5/`:**
   - `pxt.json`: `name: "seeed-xiao-stm32c5"`, `core: true`, `compileServiceVariant: "stm32c5"`, `public: true`, `weight: 1004`, `dependencies: { "core---stm32c5": "file:../core---stm32c5", "serial": "file:../serial" }` (omit `"serial"` from both `dependencies` and `features` if UART blocks are deferred to Phase 2), `features: ["uf2", "pinled", "pind0", "pind1", "i2c", "spi", "serial"]` (Phase 2 adds `"can"`, `"fdcan"`, `"imu"`, `"accelerometer"`, `"gyroscope"`, `"battery"`, `"storage"`).
   - `config.ts`: define `PIN_D0..PIN_D15`, `PIN_A0..PIN_A3`, `PIN_SDA/SCL/TX/RX/SCK/MISO/MOSI`, `PIN_LED = DAL.PB_12 | DAL.CFG_PIN_CONFIG_ACTIVE_LO`, `PIN_BAT_EN = DAL.PA_15`, `PIN_BAT_READ = DAL.PA_4`, `PIN_CAN_STB = DAL.PB_14`, `PIN_IMU_SDA = DAL.PB_4`, `PIN_IMU_SCL = DAL.PB_3`, `PIN_IMU_INT = DAL.PC_13`, `PIN_IMU_HEATER = DAL.PA_8`.
   - `device.d.ts`: expose `pins.{LED, D0..D10, A0..A3, TX, RX, MISO, MOSI, SCK, SCL, SDA}` in Phase 1 (defer rear pogo pads `D11`–`D15` / `CAN_STB` to Phase 2 alongside FDCAN).
   - `init.ts`: minimal (safe defaults handled in early CODAL/platform boot; no NeoPixel power pin on this board).
   - `board.json`:
     - `driveDisplayName: "XIAOC5BOOT"`
     - `visual`: reuse XIAO `175×210` geometry from `seeed-xiao-ra4m1`, 14 edge `pinBlocks` (`D0..D6`, `_5V`, `GND`, `_3V`, `D10..D7`), green `LED` (`#00e676`) — no onboard NeoPixel, reset button position matching XIAO form factor.
     - `i2cPins`: `{ SDA: "D4", SCL: "D5" }`, `spiPins`: `{ MOSI: "D10", MISO: "D9", SCK: "D8" }`, `onboardComponents: []` (Phase 2: `["accelerometer", "gyroscope"]`).
   - `board.svg` (`175×210`, matching XIAO STM32C5 silkscreen, green LED, STM32C5A3CG chip label, CANH/CANL pad note/graphics).
   - `README.md`, `test.ts` (blinks `pins.LED`, exercises digital/analog/PWM/I2C/SPI).
4. **Docs & gallery assets:**
   - `docs/boards/seeed-xiao-stm32c5.md` (with required `` ```sim `` and `` ```package `` blocks for `verify-gh-pages.js`).
   - `docs/boards/SUMMARY.md` — add `Seeed Studio XIAO STM32C5`.
   - `docs/boards/seeed-studio.md` — add codecard for `seeed-xiao-stm32c5`.
   - `docs/projects/SUMMARY.md` — add board entry (plus Phase 2 tutorials).
   - `docs/static/libs/seeed-xiao-stm32c5.svg` (`320×240` thumbnail, auto-discovered by `pxt` commit `fb8ac01`).
5. **`disablesVariants` audit:**
   - Add `"stm32c5"` to `disablesVariants` on incompatible bundled packages (e.g., `wifi---esp32`, `bluetooth---esp32`, `thread---esp32c6`, `zigbee---esp32c6`, `analog-frontend---ra4m1`, `microphone`, `touch`, etc. — keep `screen---st7735` **enabled** since it uses SPI when `STM32F4` is not defined and is listed in `core---stm32c5/pxt.json` `cppDependencies`, and audit all packages so `pxt-buildpush.yml` `testblocks` stays green).
6. **Tests & CI:**
   - `tests/xiao-stm32c5-verify.js` (modeled on [`tests/xiao-ra4m1-verify.js`](file:///home/antigravity/chatelao/pxt-maker/tests/xiao-ra4m1-verify.js)):
     - Validate `pxtarget.json` (`variants.stm32c5`, `useUF2: true`, `uf2Family: "0x00C5C5C5"`, `ramSize: 262144`, `flashEnd: 1048576`, no `flashUsableEnd`, `codalBinary: "XIAO-STM32C5"`).
     - Validate `board.json`, `board.svg`, `dal.d.ts` (`PXT_UF2_FAMILY == 12961221`, `PE_2 == 66`).
     - Compile `test.ts` for JS simulator via `pxtc.compile`.
     - Build native firmware via `pxt.js build --localbuild --hwvariant stm32c5` with `PXT_FORCE_LOCAL=1 PXT_NODOCKER=force`.
     - Verify output `.uf2` magic bytes, **family ID `0x00C5C5C5`**, and **start address `0x08008000`**!
   - [`.github/workflows/gh-pages.yml`](file:///home/antigravity/chatelao/pxt-maker/.github/workflows/gh-pages.yml): add `seeed-xiao-stm32c5` (`stm32c5`) to the pre-compile firmware template step so GitHub Pages serves cached `hexcache/` binaries.
   - Add a dedicated `.github/workflows/stm32c5-ci.yml` running `tests/xiao-stm32c5-verify.js` (keeps `pico2-ci.yml` clean and allows independent triggers).
7. **Simulator (`pxt-maker/sim/`):**
   - **No changes needed for Phase 1** — `simulator.dynamicBoardDefinition: true` loads `board.json` + `board.svg` automatically.

---

#### 4.4 Repository: `chatelao/pxt` (`pxt-core`)
- **No mandatory changes for Phase 1.** Existing `thumb.ts`, `hexfile.ts` (`UF2.newBlockFile(target.uf2Family)`), `extensioninfo.ts` (`#define PXT_UF2_FAMILY`), and `buildengine.ts` (`codal` / `PXT_NODOCKER=force`) cover the full build.
- **Optional small follow-ups (separate PR):**
  - [`cli/cli.ts`](file:///home/antigravity/chatelao/pxt/cli/cli.ts#L75-L92): add `"c5"` / `"stm32c5"` alias in `parseHwVariant()`.
  - [`pxtlib/webserial.ts`](file:///home/antigravity/chatelao/pxt/pxtlib/webserial.ts#L57-L61): add XIAO STM32C5 USB VID/PID filter once USB CDC is enabled in Phase 2.
  - Note: do NOT touch unrelated `dfuProductId` typing in `localtypings/pxtarget.d.ts` unless doing a separate cleanup.

---

### Phase 2 — Signature Board Features (FDCAN, Heated IMU, Battery, Storage, USB CDC)

Each feature can be implemented and reviewed independently as its own PR:

1. **Dual CAN FD (`FDCAN2` onboard transceiver + optional `FDCAN1`):**
   - `codal-stm32c5`: `STM32C5FDCAN` driver using 48 MHz HSE clock reference, Classical CAN + CAN FD (BRS, up to 64-byte payloads), transceiver standby control on `PB14` (`D15`).
   - `pxt-common-packages`: decide between a **new reusable `libs/can/` + `libs/can---stm32c5/`** package (with simulator mock/loopback UI, following `libs/analog-frontend` pattern!) vs board-local API in `seeed-xiao-stm32c5`. **Recommendation:** reusable `libs/can/` + `libs/can---stm32c5/` so future CAN-enabled boards share blocks.
   - Docs/tutorial: Classical CAN / CAN FD node example & transceiver standby safety note (120 Ω `JP1` termination warning).
2. **Heated 6-axis IMU (`LSM6DS3TR-C` @ `I2C2` `0x6A`, `INT1` `PC13`, heater `PA8` `TIM1_CH1`):**
   - `codal-stm32c5`: `LSM6DS3TRC` driver (accel, gyro, internal die temperature) + closed-loop PID heater controller with **hard safety limits** (max duty cycle, max temperature cutoff e.g. 55–60 °C, sensor-fault shutoff, watchdog/disabled-by-default).
   - `pxt-common-packages`: wire into existing `libs/accelerometer` (+ optional `gyroscope` / `imu-heater` extension) with `sim/` panel (similar to `analog-frontend/sim/analog.ts` sliders for accel/gyro/temperature/heater setpoint).
   - Check `pxt-maker/libs/seeed-xiao-stm32c5`: add `"accelerometer"` to `onboardComponents` and `features` once ready.
3. **Battery Voltage Monitoring (`BAT_EN` `PA15`, `BAT_READ` `PA4` `ADC1_IN4`):**
   - Sample sequence matching Seeed docs: enable `PA15`, wait 5 ms settling, discard first conversion, average 16 samples, multiply ADC mV × 2 (10 kΩ / 10 kΩ divider), then disable `PA15` to save power.
   - Expose as `power` / `battery` helper (or `libs/battery` package if other XIAO boards with BAT dividers adopt it).
4. **Persistent Storage & 16 MB External NOR Flash:**
   - First verify exact IC & XSPI/OSPI pinout from schematic (Phase 0).
   - Option 1: Internal settings store using STM32C5's **dedicated 64 KB dual-bank user data flash** (avoids colliding with app flash `0x08008000` or TinyUF2 `0x08000000` — note legacy `settings.cpp` hardcoded `0x08008000` for STM32F4, which would **brick/corrupt the app** on STM32C5!).
   - Option 2: `STM32C5Flash` + `SNORFS` (`libs/storage`) backed by the 16 MB external NOR Flash for CAN/IMU data logging.
5. **USB CDC + 1200-bps Auto-Bootloader (Optional):**
   - Enable `DEVICE_USB: 1` with USB 2.0 FS peripheral driver (TinyUSB or ST middleware), enabling serial console over USB-C and optional 1200-bps reset into `XIAOC5BOOT`.
   - Confirm whether `UF2` remains primary flashing method (`webUSB: false`) or if HF2/WebUSB is desired.

---

### Phase 3 — Optional QEMU Emulation (`chatelao/qemu`)

> [!NOTE]
> Current state of [`chatelao/qemu`](file:///home/antigravity/chatelao/qemu): branch `esp-develop`, QEMU **9.2.2**, Espressif-focused CI (`xtensa-softmmu` / `riscv32-softmmu` only). No `arm-softmmu` CI, no STM32C5, no Bosch M_CAN/FDCAN, no LSM6DS3, no Renesas RA4M1.

Because upstream QEMU 9.2.2 already provides `"cortex-m33"` (`target/arm/tcg/cpu-v7m.c`) and STM32L4x5 reference models (`hw/arm/stm32l4x5_soc.c`, `hw/misc/stm32l4x5_{rcc,syscfg,exti}.c`, `hw/gpio/stm32l4x5_gpio.c`, `hw/char/stm32l4x5_usart.c`), adding basic headless CI emulation is feasible in staged slices:

1. **SoC & Machine skeleton:**
   - `hw/arm/stm32c5a3_soc.c` / `include/hw/arm/stm32c5a3_soc.h` (`CONFIG_STM32C5A3_SOC`, CPU `"cortex-m33"`, 1 MB Flash @ `0x08000000`, 256 KB SRAM @ `0x20000000`, optional 64 KB user data flash).
   - `hw/arm/xiao_stm32c5.c` machine (`-M xiao-stm32c5`, loads ELF or binary at `0x08008000` with optional stub vector forwarder from `0x08000000` simulating TinyUF2 jump).
2. **Minimum peripherals for MakeCode Phase 1 firmware boot:**
   - **Verification gate against `RM0522`:** STM32C5 is a 2026 ST architecture (closer to STM32H5/U5 IP blocks — e.g., SPI v2 `CFG1/CFG2/TXDR/RXDR` and newer ADC/RCC layouts rather than STM32F2 `CR1/SR/DR`). Do **not** assume QEMU's `stm32f2xx_spi` / `stm32f2xx_adc` are register-compatible with `STM32CubeC5` LL drivers; verify each IP block against `RM0522` before estimating effort.
   - Minimal `stm32c5_rcc` (HSE/HSI/PLL ready bits so `stm32c5_clock_init()` never hangs), `stm32c5_pwr`, `stm32c5_flash` (ICACHE/latency bits).
   - Adapt or author STM32C5-compatible models for GPIO, `USART1`, `TIM5`/`TIM2`, `SPI3`, `ADC1`, and minimal `stm32c5_i2c` (stub or real `i2c-bus` master).
3. **Optional Phase 3b peripherals (high effort):**
   - `hw/sensor/lsm6ds3trc.c` on `I2C2` (`0x6A`) with fake accel/gyro/temp registers (responding to heater PWM duty if modeled).
   - `hw/net/can/stm32_fdcan.c` (Bosch M_CAN IP wired into existing `CONFIG_CAN_BUS` / `include/net/can_emu.h` infrastructure).
   - External 16 MB SPI/XSPI NOR flash using existing `m25p80` model once exact IC/bus is verified.
4. **Tests & CI:**
   - `tests/qtest/stm32c5/` (RCC, GPIO, USART1, timer, optional FDCAN loopback).
   - Add an `arm-softmmu` build + qtest job to `.gitlab-ci.yml` or `.github/workflows/build.yml` (coordinate with `esp-develop` fork maintenance!).

---

## 5. Cross-Repository Checklist

| Repository | Phase 1 (MVP) | Phase 2 (Board Features) | Phase 3 (Emulation) |
| --- | --- | --- | --- |
| **`chatelao/codal-stm32c5`** *(new)* | `CMakeLists.txt`, `target.json`, `target-locked.json`, `ld/stm32c5a3cg.ld`, CMSIS/LL (Option B), startup/M33 context/HAL, Pin/Timer/PWM/ADC/I2C/SPI/UART, XIAO board boot defaults | `FDCAN`, `LSM6DS3TR-C` + heater PID, `BAT`, `Flash`/`SNORFS`, USB CDC | — |
| **`chatelao/pxt-common-packages`** | `libs/core---stm32c5/{pxt.json,platform.h,platform.cpp}` (with `IS_ANALOG_PIN` override & `CODAL_SERIAL`) | `libs/can/` + `libs/can---stm32c5/`, IMU/heater/battery packages + sim UI, `settings` safe offset | — |
| **`chatelao/pxt-maker`** | `pxtarget.json`, `libs/core---stm32c5/`, `libs/seeed-xiao-stm32c5/`, docs + SVGs, `disablesVariants`, `tests/xiao-stm32c5-verify.js`, `gh-pages.yml`, `stm32c5-ci.yml` | Add CAN/IMU/battery deps, features, `onboardComponents`, tutorials | Optional E2E QEMU test script |
| **`chatelao/pxt`** | None required | Optional `cli.ts` alias (`c5`/`stm32c5`), `webserial.ts` VID/PID | — |
| **`chatelao/qemu`** | None required | None required | `stm32c5a3_soc.c`, `xiao_stm32c5.c`, minimal RCC/I2C/peripherals (verified vs `RM0522`), optional `lsm6ds3trc`/`stm32_fdcan`, qtests, `arm-softmmu` CI |
| **`codal-ra4m1`, `codal-pi-pico2`, `codal-nrf52`** | Unchanged (reference only) | Unchanged | Unchanged |

---

## 6. Key Risks & Mitigations

| Risk | Impact | Mitigation |
| --- | --- | --- |
| Setting `flashEnd`/`flashUsableEnd` to `0x08100000` in `pxtarget.json` | Silently disables `assembler.ts` flash-overflow check (masked `& 0xffffff`) | Set `flashEnd: 1048576` (1 MB) and omit `flashUsableEnd`; verify in `xiao-stm32c5-verify.js`. |
| `IS_ANALOG_PIN(PE_2)` shifting 64-bit `DEV_ANALOG_PINS` by `66` | C++ Undefined Behavior on `getPin(PE_2)` (`D8/SPI3_SCK`) | Override `IS_ANALOG_PIN(id)` in `core---stm32c5/platform.h` with `(id) < 64` guard. |
| Hardcoded `0x08008000` in legacy `settings.cpp` (`STM32F4`) | Corrupts application vector table | Keep `core---stm32c5` isolated; use STM32C5's 64 KB user data flash or 16 MB external flash for settings. |
| Unbounded IMU heater PWM (`PA8`) | Overheating / board damage / LiPo drain | Drive `PA8` LOW in early board boot hook; enforce max duty cycle, hard temperature cutoff, and sensor-error shutoff in CODAL driver. |
| `PB14` (`CAN_STB`) floating or wrong polarity | Silent CAN bus or excess standby current | Drive `PB14` HIGH (standby) in early board boot hook; verify polarity on schematic & hardware before driving LOW. |
| `SCB->VTOR` not set to `0x08008000` | Immediate HardFault on IRQ after TinyUF2 jump | Set `SCB->VTOR = (uint32_t)&__isr_vector` as first step in `Reset_Handler`. |
| Missing `1200-bps` USB CDC auto-bootloader in v1 | Manual double-tap Reset required | Explicitly document double-tap Reset → `XIAOC5BOOT` for v1; defer USB CDC auto-entry to Phase 2. |
| External 16 MB NOR Flash pins undocumented on wiki HTML | Blocks Phase 2 storage driver | Gate Phase 2 storage work on schematic inspection (`Seeed-Studio-XIAO-STM32C5-v1.0.pdf`). |
| QEMU `stm32f2xx_*` / `stm32l4x5_*` register mismatch vs STM32C5 (`RM0522`) & `esp-develop` fork maintenance | Broken QEMU boot or high maintenance cost | Keep Phase 3 decoupled from Phases 1–2 and gate peripheral reuse on `RM0522` register audit. |

---

## 7. Open Decisions for `neon` / `carbon` Review

1. **CODAL hardware layer:** Approve **Option B** (trimmed BSD CMSIS + `STM32CubeC5` LL headers pinned to a release tag) vs Option A (pure hand-written register headers like `codal-ra4m1`)? *(Recommended: Option B)*
2. **FPU ABI:** Keep **`-mfloat-abi=soft`** for v1 (matching `codal-pi-pico2` and `codal-ra4m1`), or adopt `softfp`/`hard` with full FPU fiber context switching from day one? *(Recommended: `-mfloat-abi=soft` for Phase 1)*
3. **Phase 1 `serial` blocks:** Implement full `codal::Serial` (`STM32C5Serial` + `CODAL_SERIAL` + `libs/serial` dep) in Phase 1, or keep `USART1` raw debug/DMESG in Phase 1 and defer MakeCode `serial` blocks to Phase 2?
4. **Reusable `libs/can/` package vs board-local API:** Should CAN FD (`FDCAN2` + optional `FDCAN1`) be designed as a reusable `pxt-common-packages/libs/can/` + `libs/can---stm32c5/` module (gated by `"can"` feature, with simulator UI) in Phase 2? *(Recommended: reusable `libs/can/` + `libs/can---stm32c5/`)*
5. **IMU heater API & safety envelope:** What target setpoint range and max duty/thermal cutoff should be baked into the `LSM6DS3TR-C` heater driver?
6. **Rear pogo pads (`D11`–`D15`):** Keep `D0`–`D10` in Phase 1 `device.d.ts`/`board.json`, and expose `D11`–`D15` in Phase 2 alongside FDCAN? *(Recommended: yes)*
7. **Persistent settings location:** Use STM32C5's **64 KB dual-bank user data flash** for MakeCode `settings`, reserving the **16 MB external NOR Flash** for user/CAN/IMU logging (`libs/storage`)? *(Recommended: yes)*
8. **QEMU scope & branching:** Should Phase 3 target `chatelao/qemu` directly (adding `arm-softmmu` CI alongside `esp-develop`), or wait until Phase 1–2 hardware bring-up is complete? *(Recommended: defer until Phase 1–2 complete)*
9. **CI coverage:** Create a dedicated `.github/workflows/stm32c5-ci.yml` for `xiao-stm32c5-verify.js`? *(Recommended: yes)*
10. **Internal naming & aliases:** Confirm variant name `"stm32c5"`, `codalBinary` `"XIAO-STM32C5"`, `serviceId` `"codal2stm32c5"`, board package `"seeed-xiao-stm32c5"`, and optional `pxt` CLI alias `"c5"`/`"stm32c5"`.

---

## 8. Verification Criteria (Per Phase)

- **Phase 1 exit criteria:**
  - `codal-stm32c5` builds cleanly with `pext/arm:gcc12` / `gcc-arm-none-eabi` (zero warnings on target sources).
  - `pxt-maker` `tests/xiao-stm32c5-verify.js` passes (JS sim compile + native localbuild + `.uf2` family ID `0x00C5C5C5` + start address `0x08008000`).
  - `gh-pages.yml` pre-compiles `seeed-xiao-stm32c5` and `verify-gh-pages.js` passes board card/sim rendering.
  - On physical hardware: double-tap Reset → `XIAOC5BOOT` → drag `.uf2` → `PB12` blinks, `D0`–`D3` ADC & PWM (`TIM2`) verified, `I2C1` (`D4`/`D5`), `SPI3` (`D8`/`D9`/`D10` incl. `PE2`), `USART1` (`D6`/`D7`) verified.
  - Legacy `stm32f401` (`nucleo-f411re`, `jacdac-brain-f4`) and `ra4m1` builds remain green.
- **Phase 2 exit criteria:**
  - FDCAN2 Classical CAN (1 Mbps) and CAN FD (BRS) TX/RX verified on hardware with `PB14` standby control.
  - LSM6DS3TR-C accel/gyro/temp readings verified over `I2C2`; heater PWM warms IMU smoothly to setpoint and cuts off safely on fault/overtemp.
  - Battery voltage reading matches multimeter within ADC tolerance with `PA15` disabled between reads.
- **Phase 3 exit criteria:**
  - `qemu-system-arm -M xiao-stm32c5` boots a Phase 1 ELF built at `0x08008000`, prints expected output on `USART1`, and passes `tests/qtest/stm32c5/` in CI.
