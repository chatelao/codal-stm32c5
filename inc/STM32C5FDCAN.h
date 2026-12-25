#ifndef STM32C5_FDCAN_H
#define STM32C5_FDCAN_H

#include <stdint.h>

namespace codal {

struct CANFrame {
    uint32_t id;
    uint8_t len;
    bool extended;
    bool fd;
    bool brs;
    uint8_t data[64];
};

/**
 * STM32C5 FDCAN (Bosch M_CAN) driver for XIAO STM32C5.
 *   FDCAN2 (default, onboard TCAN3403-Q1 transceiver):
 *     RX = PB5 (D13, AF9), TX = PB13 (D14, AF9), STB = PB14 (D15, LOW=normal, HIGH=standby)
 */
class STM32C5FDCAN {
    uint8_t instance;
    bool initialized;
    bool fdMode;
    bool loopbackMode;
    uint32_t mramBase() const;

  public:
    explicit STM32C5FDCAN(uint8_t instance = 2);

    void setTransceiverStandby(bool standby);
    bool init(uint32_t bitrate = 1000000, bool fd = false, bool loopback = false);
    bool send(const CANFrame &frame);
    bool receive(CANFrame &out);
    void deinit();

    bool isInitialized() const { return initialized; }
};

} // namespace codal

#endif /* STM32C5_FDCAN_H */
