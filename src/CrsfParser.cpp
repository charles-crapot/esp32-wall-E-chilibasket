#include "CrsfParser.h"

CrsfParser::CrsfParser() {
    reset();
}

void CrsfParser::reset() {
    reading_ = false;
    index_ = 0;
    expected_ = 0;
    channelCount_ = 0;
    for (size_t i = 0; i < MaxChannels; ++i) {
        channels_[i] = 988;
    }
}

bool CrsfParser::pushByte(uint8_t byte) {
    if (!reading_) {
        if (byte == 0xC8) {
            reading_ = true;
            index_ = 0;
        }
        return false;
    }

    if (index_ == 0) {
        if (byte < 2 || byte > 62) {
            reading_ = false;
            return false;
        }
        frame_[0] = byte;
        expected_ = static_cast<size_t>(byte) + 1;
        index_ = 1;
        return false;
    }

    frame_[index_++] = byte;
    if (index_ < expected_) {
        return false;
    }

    reading_ = false;
    return handleFrame();
}

size_t CrsfParser::channelCount() const {
    return channelCount_;
}

uint16_t CrsfParser::channel(size_t index) const {
    if (index >= channelCount_) {
        return 988;
    }
    return channels_[index];
}

bool CrsfParser::handleFrame() {
    const size_t length = frame_[0];
    if (length < 2 || length > 62) {
        return false;
    }

    const uint8_t receivedCrc = frame_[length];
    const uint8_t calculatedCrc = crc8(&frame_[1], length - 1);
    if (receivedCrc != calculatedCrc) {
        return false;
    }

    if (frame_[1] != 0x16) {
        return false;
    }

    const size_t payloadSize = length - 2;
    size_t count = payloadSize * 8 / 11;
    if (count > MaxChannels) {
        count = MaxChannels;
    }
    if (count == 0) {
        return false;
    }

    const uint8_t* payload = &frame_[2];
    for (size_t channelIndex = 0; channelIndex < count; ++channelIndex) {
        uint16_t value = 0;
        for (uint8_t bit = 0; bit < 11; ++bit) {
            const size_t bitIndex = channelIndex * 11 + bit;
            if ((payload[bitIndex / 8] & (1 << (bitIndex % 8))) != 0) {
                value |= static_cast<uint16_t>(1 << bit);
            }
        }
        channels_[channelIndex] = value;
    }
    channelCount_ = count;
    return true;
}

uint8_t CrsfParser::crc8(const uint8_t* data, size_t size) {
    uint8_t crc = 0;
    for (size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; ++bit) {
            if ((crc & 0x80) != 0) {
                crc = static_cast<uint8_t>((crc << 1) ^ 0xD5);
            } else {
                crc = static_cast<uint8_t>(crc << 1);
            }
        }
    }
    return crc;
}
