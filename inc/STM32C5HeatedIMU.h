#ifndef STM32C5_HEATED_IMU_H
#define STM32C5_HEATED_IMU_H

#include <stdint.h>
#include "STM32C5I2C.h"
#include "STM32C5Pin.h"

namespace codal {

struct ImuSample {
    int16_t ax;       /* raw accel X */
    int16_t ay;       /* raw accel Y */
    int16_t az;       /* raw accel Z */
    int16_t gx;       /* raw gyro X */
    int16_t gy;       /* raw gyro Y */
    int16_t gz;       /* raw gyro Z */
    int16_t tempC100; /* die temperature in 0.01 deg C */
};

/**
 * Onboard ST LSM6DS3TR-C 6-axis IMU + thermally-guarded PWM heater.
 *   I2C2:   PB4 (SDA), PB3 (SCL), 7-bit addr 0x6A
 *   INT1:   PC13
 *   Heater: PA8 (TIM1_CH1 PWM)
 *
 * Safety envelope:
 *   - Disabled by default (heater PA8 LOW)
 *   - Hard max duty cycle cap: 60% (614 / 1023)
 *   - Hard temperature cutoff: 55.0 C (5500 in 0.01 C)
 *   - Automatic shutoff on I2C read error / invalid WHO_AM_I
 */
class STM32C5HeatedIMU {
    STM32C5Pin sda;
    STM32C5Pin scl;
    STM32C5Pin heaterPin;
    STM32C5I2C i2c;
    bool initialized;
    bool heaterEnabled;
    int16_t targetTempC100;
    uint16_t maxDuty;
    int16_t maxSafeTempC100;
    uint16_t currentDuty;

    bool writeReg(uint8_t reg, uint8_t val);
    bool readRegs(uint8_t reg, uint8_t *buf, int len);
    void forceHeaterOff();

  public:
    static constexpr uint8_t I2C_ADDR_8BIT = (0x6A << 1);
    static constexpr uint8_t WHO_AM_I_VAL = 0x6A;
    static constexpr uint16_t DEFAULT_MAX_DUTY = 614;       /* ~60% */
    static constexpr int16_t DEFAULT_MAX_TEMP_C100 = 5500;  /* 55.0 C */

    STM32C5HeatedIMU();

    bool init();
    bool readSample(ImuSample &out);
    int16_t readTemperatureC100();

    void enableHeater(bool enable, int16_t setpointC100 = 4000);
    /** Run one closed-loop control step; returns applied PWM duty (0..1023). */
    uint16_t updateHeater();
    uint16_t getHeaterDuty() const { return currentDuty; }
    bool isHeaterEnabled() const { return heaterEnabled; }
};

} // namespace codal

#endif /* STM32C5_HEATED_IMU_H */
