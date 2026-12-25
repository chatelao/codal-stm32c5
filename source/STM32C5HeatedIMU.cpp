#include "STM32C5HeatedIMU.h"

namespace codal {

static constexpr uint8_t REG_WHO_AM_I = 0x0F;
static constexpr uint8_t REG_CTRL1_XL = 0x10;
static constexpr uint8_t REG_CTRL2_G = 0x11;
static constexpr uint8_t REG_CTRL3_C = 0x12;
static constexpr uint8_t REG_OUT_TEMP_L = 0x20;

STM32C5HeatedIMU::STM32C5HeatedIMU()
    : sda(100 + 0x14, 0x14, PIN_CAPABILITY_DIGITAL),    /* PB4 I2C2_SDA */
      scl(100 + 0x13, 0x13, PIN_CAPABILITY_DIGITAL),    /* PB3 I2C2_SCL */
      heaterPin(100 + 0x08, 0x08, PIN_CAPABILITY_AD),   /* PA8 TIM1_CH1 */
      i2c(sda, scl),
      initialized(false),
      heaterEnabled(false),
      targetTempC100(4000),
      maxDuty(DEFAULT_MAX_DUTY),
      maxSafeTempC100(DEFAULT_MAX_TEMP_C100),
      currentDuty(0) {
    forceHeaterOff();
}

void STM32C5HeatedIMU::forceHeaterOff() {
    currentDuty = 0;
    heaterPin.setDigitalValue(0);
}

bool STM32C5HeatedIMU::writeReg(uint8_t reg, uint8_t val) {
    uint8_t buf[2] = { reg, val };
    return i2c.write(I2C_ADDR_8BIT, buf, 2, false) == DEVICE_OK;
}

bool STM32C5HeatedIMU::readRegs(uint8_t reg, uint8_t *buf, int len) {
    if (i2c.write(I2C_ADDR_8BIT, &reg, 1, true) != DEVICE_OK) {
        return false;
    }
    return i2c.read(I2C_ADDR_8BIT, buf, len, false) == DEVICE_OK;
}

bool STM32C5HeatedIMU::init() {
    uint8_t who = 0;
    if (!readRegs(REG_WHO_AM_I, &who, 1) || who != WHO_AM_I_VAL) {
        initialized = false;
        forceHeaterOff();
        return false;
    }
    /* BDU=1, IF_INC=1 */
    if (!writeReg(REG_CTRL3_C, 0x44)) return false;
    /* Accel 104 Hz, +/-2g */
    if (!writeReg(REG_CTRL1_XL, 0x40)) return false;
    /* Gyro 104 Hz, +/-250 dps */
    if (!writeReg(REG_CTRL2_G, 0x40)) return false;
    initialized = true;
    return true;
}

bool STM32C5HeatedIMU::readSample(ImuSample &out) {
    if (!initialized && !init()) {
        return false;
    }
    uint8_t buf[14];
    if (!readRegs(REG_OUT_TEMP_L, buf, 14)) {
        forceHeaterOff();
        return false;
    }
    int16_t tempRaw = (int16_t)((uint16_t)buf[0] | ((uint16_t)buf[1] << 8));
    /* LSM6DS3TR-C: 25 C + raw / 256 */
    out.tempC100 = (int16_t)(2500 + ((int32_t)tempRaw * 100) / 256);
    out.gx = (int16_t)((uint16_t)buf[2] | ((uint16_t)buf[3] << 8));
    out.gy = (int16_t)((uint16_t)buf[4] | ((uint16_t)buf[5] << 8));
    out.gz = (int16_t)((uint16_t)buf[6] | ((uint16_t)buf[7] << 8));
    out.ax = (int16_t)((uint16_t)buf[8] | ((uint16_t)buf[9] << 8));
    out.ay = (int16_t)((uint16_t)buf[10] | ((uint16_t)buf[11] << 8));
    out.az = (int16_t)((uint16_t)buf[12] | ((uint16_t)buf[13] << 8));
    return true;
}

int16_t STM32C5HeatedIMU::readTemperatureC100() {
    ImuSample s;
    if (!readSample(s)) return -32768;
    return s.tempC100;
}

void STM32C5HeatedIMU::enableHeater(bool enable, int16_t setpointC100) {
    if (setpointC100 < 2000) setpointC100 = 2000;
    if (setpointC100 > (maxSafeTempC100 - 500)) setpointC100 = maxSafeTempC100 - 500;
    targetTempC100 = setpointC100;
    heaterEnabled = enable;
    if (!enable) {
        forceHeaterOff();
    }
}

uint16_t STM32C5HeatedIMU::updateHeater() {
    if (!heaterEnabled) {
        forceHeaterOff();
        return 0;
    }
    int16_t t = readTemperatureC100();
    /* Fault or hard over-temperature cutoff */
    if (t == -32768 || t >= maxSafeTempC100) {
        heaterEnabled = false;
        forceHeaterOff();
        return 0;
    }
    int32_t err = (int32_t)targetTempC100 - (int32_t)t;
    if (err <= 0) {
        forceHeaterOff();
        return 0;
    }
    /* Proportional drive capped at maxDuty (60%) */
    int32_t duty = (err * 60) / 100;
    if (duty > (int32_t)maxDuty) duty = (int32_t)maxDuty;
    currentDuty = (uint16_t)duty;
    heaterPin.setAnalogPeriodUs(1000); /* 1 kHz heater PWM */
    heaterPin.setAnalogValue((int)currentDuty);
    return currentDuty;
}

} // namespace codal
