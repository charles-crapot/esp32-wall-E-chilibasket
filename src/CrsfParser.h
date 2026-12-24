#pragma once

#include <stddef.h>
#include <stdint.h>

class CrsfParser {
public:
    enum { MaxChannels = 16 };

    CrsfParser();
    void reset();
    bool pushByte(uint8_t byte);
    size_t channelCount() const;
    uint16_t channel(size_t index) const;

private:
    bool handleFrame();
    static uint8_t crc8(const uint8_t* data, size_t size);

    uint8_t frame_[64];
    size_t index_;
    size_t expected_;
    bool reading_;
    uint16_t channels_[MaxChannels];
    size_t channelCount_;
};
