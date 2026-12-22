#include "Pca9685.h"

namespace {
const uint8_t Mode1 = 0x00;
const uint8_t Prescale = 0xFE;
const uint8_t Led0OnL = 0x06;
const uint8_t Prescale50Hz = 121;
}

bool Pca9685::begin(TwoWire& wire, uint8_t address) {
    wire_ = &wire;
    address_ = address;

    wire_->beginTransmission(address_);
    if (wire_->endTransmission() != 0) {
        return false;
    }

    if (!writeRegister(Mode1, 0x00)) {
        return false;
    }
    delay(1);
    if (!writeRegister(Mode1, 0x10)) {
        return false;
    }
    if (!writeRegister(Prescale, Prescale50Hz)) {
        return false;
    }
    if (!writeRegister(Mode1, 0x00)) {
        return false;
    }
    delay(5);
    if (!writeRegister(Mode1, 0x20)) {
        return false;
    }

    for (uint8_t channel = 0; channel < 16; ++channel) {
        setPulse(channel, 0);
    }
    return true;
}

void Pca9685::setPulse(uint8_t channel, uint16_t pulseUs) {
    if (channel > 15) {
        return;
    }

    uint8_t values[4] = {0, 0, 0, 0};
    if (pulseUs == 0) {
        values[3] = 0x10;
    } else {
        uint32_t ticks = (static_cast<uint32_t>(pulseUs) * 4096UL + 10000UL) / 20000UL;
        if (ticks > 4095) {
            ticks = 4095;
        }
        values[2] = static_cast<uint8_t>(ticks & 0xFF);
        values[3] = static_cast<uint8_t>((ticks >> 8) & 0x0F);
    }

    wire_->beginTransmission(address_);
    wire_->write(static_cast<uint8_t>(Led0OnL + channel * 4));
    for (uint8_t i = 0; i < 4; ++i) {
        wire_->write(values[i]);
    }
    wire_->endTransmission();
}

bool Pca9685::writeRegister(uint8_t reg, uint8_t value) {
    wire_->beginTransmission(address_);
    wire_->write(reg);
    wire_->write(value);
    return wire_->endTransmission() == 0;
}
