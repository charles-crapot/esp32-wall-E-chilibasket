#pragma once

#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>
#include <esp_arduino_version.h>

#ifndef ESP_ARDUINO_VERSION_MAJOR
#define ESP_ARDUINO_VERSION_MAJOR 2
#endif

#if ESP_ARDUINO_VERSION_MAJOR >= 3
#include <ESP_I2S.h>
#else
#include <driver/i2s.h>
#endif

class AudioPlayer {
public:
    AudioPlayer();
    bool begin(int bckPin, int wsPin, int dataOutPin);
    bool play(const char* path);
    void stop();
    void update();
    bool isPlaying() const;

private:
    bool openWav(const char* path);
    bool configureOutput(uint32_t sampleRate);
    uint16_t readU16(const uint8_t* data) const;
    uint32_t readU32(const uint8_t* data) const;

    File file_;
    bool enabled_;
    bool playing_;
    bool i2sReady_;
    int bckPin_;
    int wsPin_;
    int dataOutPin_;
    uint32_t currentSampleRate_;
    uint32_t sampleRate_;
    uint32_t dataRemaining_;
    uint8_t buffer_[512];
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    I2SClass i2s_;
#endif
};
