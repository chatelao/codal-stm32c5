#include "STM32C5FDCAN.h"
#include "platform_includes.h"
#include <string.h>

namespace codal {

/* Fixed Bosch M_CAN Message RAM layout on STM32C5 (0x350 bytes per controller) */
static constexpr uint32_t MRAM_STRIDE = 0x350UL;
static constexpr uint32_t MRAM_RXF0_OFFSET = 0x0B0UL;
static constexpr uint32_t MRAM_TXFQ_OFFSET = 0x278UL;
static constexpr uint32_t MRAM_ELEM_SIZE = 72UL; /* 8-byte header + 64-byte payload */

static FDCAN_GlobalTypeDef *fdcanRegs(uint8_t instance) {
    return (instance == 1) ? FDCAN1 : FDCAN2;
}

static uint8_t bytesToDlc(uint8_t len, bool fd) {
    if (!fd) return len > 8 ? 8 : len;
    if (len <= 8) return len;
    if (len <= 12) return 9;
    if (len <= 16) return 10;
    if (len <= 20) return 11;
    if (len <= 24) return 12;
    if (len <= 32) return 13;
    if (len <= 48) return 14;
    return 15;
}

static uint8_t dlcToBytes(uint8_t dlc) {
    static const uint8_t map[16] = { 0,1,2,3,4,5,6,7,8,12,16,20,24,32,48,64 };
    return map[dlc & 0x0F];
}

STM32C5FDCAN::STM32C5FDCAN(uint8_t instance)
    : instance(instance == 1 ? 1 : 2),
      initialized(false),
      fdMode(false),
      loopbackMode(false) {}

uint32_t STM32C5FDCAN::mramBase() const {
    return SRAMCAN_BASE + ((instance == 1) ? 0UL : MRAM_STRIDE);
}

void STM32C5FDCAN::setTransceiverStandby(bool standby) {
    if (instance != 2) return;
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
    if (standby) {
        LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_14);
    } else {
        LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_14);
    }
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_14, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(GPIOB, LL_GPIO_PIN_14, LL_GPIO_OUTPUT_PUSHPULL);
}

bool STM32C5FDCAN::init(uint32_t bitrate, bool fd, bool loopback) {
    fdMode = fd;
    loopbackMode = loopback;

    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
    LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_FDCAN);

    if (instance == 2) {
        /* FDCAN2: PB5 = RX (AF9), PB13 = TX (AF9) */
        LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_5, LL_GPIO_MODE_ALTERNATE);
        LL_GPIO_SetAFPin_0_7(GPIOB, LL_GPIO_PIN_5, LL_GPIO_AF_9);
        LL_GPIO_SetPinSpeed(GPIOB, LL_GPIO_PIN_5, LL_GPIO_SPEED_FREQ_VERY_HIGH);

        LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_13, LL_GPIO_MODE_ALTERNATE);
        LL_GPIO_SetAFPin_8_15(GPIOB, LL_GPIO_PIN_13, LL_GPIO_AF_9);
        LL_GPIO_SetPinSpeed(GPIOB, LL_GPIO_PIN_13, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    } else {
        /* FDCAN1: PB8 = RX (AF9), PB9 = TX (AF9) */
        LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_8, LL_GPIO_MODE_ALTERNATE);
        LL_GPIO_SetAFPin_8_15(GPIOB, LL_GPIO_PIN_8, LL_GPIO_AF_9);
        LL_GPIO_SetPinSpeed(GPIOB, LL_GPIO_PIN_8, LL_GPIO_SPEED_FREQ_VERY_HIGH);

        LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_9, LL_GPIO_MODE_ALTERNATE);
        LL_GPIO_SetAFPin_8_15(GPIOB, LL_GPIO_PIN_9, LL_GPIO_AF_9);
        LL_GPIO_SetPinSpeed(GPIOB, LL_GPIO_PIN_9, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    }

    FDCAN_GlobalTypeDef *can = fdcanRegs(instance);

    /* Request initialization mode and enable configuration change */
    can->CCCR |= FDCAN_CCCR_INIT;
    uint32_t timeout = 100000;
    while (!(can->CCCR & FDCAN_CCCR_INIT) && --timeout) {}
    if (!timeout) return false;
    can->CCCR |= FDCAN_CCCR_CCE;

    /* Simple nominal bit timing from PCLK (assuming 144 MHz, 16 TQ/bit -> NTSEG1=12, NTSEG2=1, NSJW=1) */
    uint32_t nbrp = (bitrate > 0) ? (::SystemCoreClock / (bitrate * 16UL)) : 9UL;
    if (nbrp < 1) nbrp = 1;
    if (nbrp > 512) nbrp = 512;
    can->NBTP = ((1UL) << 25) | ((nbrp - 1UL) << 16) | (12UL << 8) | (1UL);

    if (fd) {
        can->CCCR |= FDCAN_CCCR_FDOE | FDCAN_CCCR_BRSE;
        /* Data phase timing (default 2x nominal) */
        uint32_t dbrp = (nbrp > 1) ? (nbrp / 2UL) : 1UL;
        can->DBTP = ((dbrp - 1UL) << 16) | (12UL << 8) | (1UL << 4) | 1UL;
    } else {
        can->CCCR &= ~(FDCAN_CCCR_FDOE | FDCAN_CCCR_BRSE);
    }

    if (loopback) {
        can->CCCR |= FDCAN_CCCR_TEST | FDCAN_CCCR_MON;
        can->TEST |= (1UL << 4); /* LBCK */
    }

    /* Accept non-matching standard and extended frames into Rx FIFO 0 */
    can->RXGFC = 0;
    /* Tx FIFO mode */
    can->TXBC &= ~FDCAN_TXBC_TFQM;

    /* Clear message RAM */
    memset((void *)mramBase(), 0, MRAM_STRIDE);

    /* Wake onboard transceiver if not internal loopback */
    if (!loopback) {
        setTransceiverStandby(false);
    }

    /* Leave INIT mode */
    can->CCCR &= ~FDCAN_CCCR_INIT;
    timeout = 100000;
    while ((can->CCCR & FDCAN_CCCR_INIT) && --timeout) {}
    initialized = (timeout > 0);
    return initialized;
}

bool STM32C5FDCAN::send(const CANFrame &frame) {
    if (!initialized) return false;
    FDCAN_GlobalTypeDef *can = fdcanRegs(instance);
    if (can->TXFQS & (1UL << 21)) { /* TFQF full */
        return false;
    }
    uint32_t putIdx = (can->TXFQS >> 16) & 0x03UL;
    volatile uint32_t *elem = (volatile uint32_t *)(mramBase() + MRAM_TXFQ_OFFSET + putIdx * MRAM_ELEM_SIZE);

    uint32_t t0 = frame.extended ? ((frame.id & 0x1FFFFFFFUL) | (1UL << 30))
                                 : ((frame.id & 0x7FFUL) << 18);
    uint8_t dlc = bytesToDlc(frame.len, frame.fd && fdMode);
    uint32_t t1 = ((uint32_t)dlc << 16);
    if (frame.fd && fdMode) t1 |= (1UL << 21);   /* FDF */
    if (frame.brs && fdMode) t1 |= (1UL << 20);  /* BRS */

    elem[0] = t0;
    elem[1] = t1;
    uint32_t words = (frame.len + 3U) / 4U;
    for (uint32_t i = 0; i < words && i < 16; i++) {
        uint32_t w = 0;
        for (uint32_t b = 0; b < 4; b++) {
            uint32_t idx = i * 4 + b;
            if (idx < frame.len) w |= ((uint32_t)frame.data[idx] << (8 * b));
        }
        elem[2 + i] = w;
    }

    can->TXBAR = (1UL << putIdx);
    return true;
}

bool STM32C5FDCAN::receive(CANFrame &out) {
    if (!initialized) return false;
    FDCAN_GlobalTypeDef *can = fdcanRegs(instance);
    uint32_t fill = can->RXF0S & 0x0FUL;
    if (fill == 0) return false;

    uint32_t getIdx = (can->RXF0S >> 8) & 0x03UL;
    volatile uint32_t *elem = (volatile uint32_t *)(mramBase() + MRAM_RXF0_OFFSET + getIdx * MRAM_ELEM_SIZE);

    uint32_t r0 = elem[0];
    uint32_t r1 = elem[1];
    out.extended = (r0 & (1UL << 30)) != 0;
    out.id = out.extended ? (r0 & 0x1FFFFFFFUL) : ((r0 >> 18) & 0x7FFUL);
    out.fd = (r1 & (1UL << 21)) != 0;
    out.brs = (r1 & (1UL << 20)) != 0;
    out.len = dlcToBytes((uint8_t)((r1 >> 16) & 0x0F));

    uint32_t words = (out.len + 3U) / 4U;
    for (uint32_t i = 0; i < words && i < 16; i++) {
        uint32_t w = elem[2 + i];
        for (uint32_t b = 0; b < 4; b++) {
            uint32_t idx = i * 4 + b;
            if (idx < out.len) out.data[idx] = (uint8_t)((w >> (8 * b)) & 0xFF);
        }
    }

    can->RXF0A = getIdx;
    return true;
}

void STM32C5FDCAN::deinit() {
    if (initialized) {
        FDCAN_GlobalTypeDef *can = fdcanRegs(instance);
        can->CCCR |= FDCAN_CCCR_INIT;
        initialized = false;
    }
    setTransceiverStandby(true);
}

} // namespace codal
