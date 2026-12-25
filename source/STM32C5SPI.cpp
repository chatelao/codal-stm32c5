#include "STM32C5SPI.h"

namespace codal {

STM32C5SPI::STM32C5SPI(Pin &mosi, Pin &miso, Pin &sclk)
    : mosi(mosi), miso(miso), sclk(sclk), bits(8), mode(0), freqHz(1000000) {
    mosi.setDigitalValue(0);
    sclk.setDigitalValue(0);
    miso.getDigitalValue(PullMode::None);
}

int STM32C5SPI::setFrequency(uint32_t frequency) {
    if (frequency == 0) return DEVICE_INVALID_PARAMETER;
    freqHz = frequency;
    return DEVICE_OK;
}

int STM32C5SPI::setMode(int mode, int bits) {
    if (mode < 0 || mode > 3 || bits < 4 || bits > 16) return DEVICE_INVALID_PARAMETER;
    this->mode = mode;
    this->bits = bits;
    int cpol = (mode >> 1) & 1;
    sclk.setDigitalValue(cpol);
    return DEVICE_OK;
}

uint32_t STM32C5SPI::transferWord(uint32_t data) {
    int cpol = (mode >> 1) & 1;
    int cpha = mode & 1;
    uint32_t rx = 0;

    for (int i = bits - 1; i >= 0; i--) {
        int bit = (int)((data >> i) & 1U);
        if (!cpha) {
            mosi.setDigitalValue(bit);
            sclk.setDigitalValue(!cpol);
            rx = (rx << 1) | (uint32_t)(miso.getDigitalValue() ? 1 : 0);
            sclk.setDigitalValue(cpol);
        } else {
            sclk.setDigitalValue(!cpol);
            mosi.setDigitalValue(bit);
            sclk.setDigitalValue(cpol);
            rx = (rx << 1) | (uint32_t)(miso.getDigitalValue() ? 1 : 0);
        }
    }
    return rx;
}

int STM32C5SPI::write(int data) {
    return (int)transferWord((uint32_t)data);
}

int STM32C5SPI::transfer(const uint8_t *txBuffer, uint32_t txSize, uint8_t *rxBuffer, uint32_t rxSize) {
    uint32_t count = txSize > rxSize ? txSize : rxSize;
    for (uint32_t i = 0; i < count; i++) {
        uint8_t tx = (txBuffer && i < txSize) ? txBuffer[i] : 0xFF;
        uint8_t rx = (uint8_t)transferWord(tx);
        if (rxBuffer && i < rxSize) {
            rxBuffer[i] = rx;
        }
    }
    return DEVICE_OK;
}

} // namespace codal
