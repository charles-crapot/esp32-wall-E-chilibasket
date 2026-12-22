#pragma once

#include <Arduino.h>
#include <Wire.h>

class Pca9685 {
public:
    bool begin(TwoWire& wire, uint8_t address = 0x40);
    void setPulse(uint8_t channel, uint16_t pulseUs);

private:
    bool writeRegister(uint8_t reg, uint8_t value);

    TwoWire* wire_;
    uint8_t address_;
};
