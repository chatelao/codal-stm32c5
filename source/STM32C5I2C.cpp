#include "STM32C5I2C.h"
#include "CodalDevice.h"

namespace codal {

STM32C5I2C::STM32C5I2C(Pin &sda, Pin &scl)
    : I2C(sda, scl), sda(sda), scl(scl), freqHz(100000) {
    sda.getDigitalValue(PullMode::Up);
    scl.getDigitalValue(PullMode::Up);
}

int STM32C5I2C::setFrequency(uint32_t frequency) {
    if (frequency == 0) return DEVICE_INVALID_PARAMETER;
    freqHz = frequency;
    return DEVICE_OK;
}

void STM32C5I2C::delayHalf() {
    uint32_t halfUs = 1000000UL / (freqHz * 2UL);
    if (halfUs < 1) halfUs = 1;
    target_wait_us(halfUs);
}

void STM32C5I2C::startCond() {
    sda.getDigitalValue(PullMode::Up);
    scl.getDigitalValue(PullMode::Up);
    delayHalf();
    sda.setDigitalValue(0);
    delayHalf();
    scl.setDigitalValue(0);
}

void STM32C5I2C::stopCond() {
    sda.setDigitalValue(0);
    delayHalf();
    scl.getDigitalValue(PullMode::Up);
    delayHalf();
    sda.getDigitalValue(PullMode::Up);
    delayHalf();
}

bool STM32C5I2C::writeByte(uint8_t b) {
    for (int i = 7; i >= 0; i--) {
        if ((b >> i) & 1) {
            sda.getDigitalValue(PullMode::Up);
        } else {
            sda.setDigitalValue(0);
        }
        delayHalf();
        scl.getDigitalValue(PullMode::Up);
        delayHalf();
        scl.setDigitalValue(0);
    }
    sda.getDigitalValue(PullMode::Up);
    delayHalf();
    scl.getDigitalValue(PullMode::Up);
    delayHalf();
    bool ack = (sda.getDigitalValue(PullMode::Up) == 0);
    scl.setDigitalValue(0);
    return ack;
}

uint8_t STM32C5I2C::readByte(bool ack) {
    uint8_t b = 0;
    sda.getDigitalValue(PullMode::Up);
    for (int i = 7; i >= 0; i--) {
        delayHalf();
        scl.getDigitalValue(PullMode::Up);
        delayHalf();
        if (sda.getDigitalValue(PullMode::Up)) {
            b |= (uint8_t)(1U << i);
        }
        scl.setDigitalValue(0);
    }
    if (ack) {
        sda.setDigitalValue(0);
    } else {
        sda.getDigitalValue(PullMode::Up);
    }
    delayHalf();
    scl.getDigitalValue(PullMode::Up);
    delayHalf();
    scl.setDigitalValue(0);
    sda.getDigitalValue(PullMode::Up);
    return b;
}

int STM32C5I2C::write(uint16_t address, uint8_t *data, int len, bool repeated) {
    if (!data && len > 0) return DEVICE_INVALID_PARAMETER;
    startCond();
    if (!writeByte((uint8_t)(address & 0xFE))) {
        stopCond();
        return DEVICE_I2C_ERROR;
    }
    for (int i = 0; i < len; i++) {
        if (!writeByte(data[i])) {
            stopCond();
            return DEVICE_I2C_ERROR;
        }
    }
    if (!repeated) stopCond();
    return DEVICE_OK;
}

int STM32C5I2C::read(uint16_t address, uint8_t *data, int len, bool repeated) {
    if (!data || len <= 0) return DEVICE_INVALID_PARAMETER;
    startCond();
    if (!writeByte((uint8_t)((address & 0xFE) | 0x01))) {
        stopCond();
        return DEVICE_I2C_ERROR;
    }
    for (int i = 0; i < len; i++) {
        data[i] = readByte(i < (len - 1));
    }
    if (!repeated) stopCond();
    return DEVICE_OK;
}

} // namespace codal
