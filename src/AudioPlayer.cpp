#include "AudioPlayer.h"

AudioPlayer::AudioPlayer()
    : enabled_(false),
      playing_(false),
      i2sReady_(false),
      bckPin_(-1),
      wsPin_(-1),
      dataOutPin_(-1),
      currentSampleRate_(0),
      sampleRate_(0),
      dataRemaining_(0) {
}

bool AudioPlayer::begin(int bckPin, int wsPin, int dataOutPin) {
    bckPin_ = bckPin;
    wsPin_ = wsPin;
    dataOutPin_ = dataOutPin;
    enabled_ = LittleFS.begin(false);
    if (!enabled_) {
        Serial.println("LittleFS unavailable; audio disabled");
    }
    return enabled_;
}

bool AudioPlayer::play(const char* path) {
    stop();
    if (!enabled_) {
        return false;
    }
    if (!openWav(path)) {
        Serial.printf("WAV invalid or missing: %s\n", path);
        return false;
    }
    if (!configureOutput(sampleRate_)) {
        Serial.println("I2S initialization failed");
        return false;
    }
    playing_ = true;
    return true;
}

void AudioPlayer::stop() {
    playing_ = false;
    dataRemaining_ = 0;
    if (file_) {
        file_.close();
    }
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    if (i2sReady_) {
        i2s_.end();
        i2sReady_ = false;
    }
#else
    if (i2sReady_) {
        i2s_zero_dma_buffer(I2S_NUM_0);
    }
#endif
}

void AudioPlayer::update() {
    if (!playing_ || !file_) {
        return;
    }
    if (dataRemaining_ == 0) {
        stop();
        return;
    }

    const size_t requested = dataRemaining_ < sizeof(buffer_) ? dataRemaining_ : sizeof(buffer_);
    const size_t count = file_.read(buffer_, requested);
    if (count == 0) {
        stop();
        return;
    }
    dataRemaining_ -= count;

#if ESP_ARDUINO_VERSION_MAJOR >= 3
    const size_t written = i2s_.write(buffer_, count);
    if (written != count) {
        stop();
        return;
    }
#else
    size_t written = 0;
    const esp_err_t result = i2s_write(I2S_NUM_0, buffer_, count, &written, pdMS_TO_TICKS(100));
    if (result != ESP_OK || written != count) {
        stop();
        return;
    }
#endif
    if (dataRemaining_ == 0) {
        stop();
    }
}

bool AudioPlayer::isPlaying() const {
    return playing_;
}

bool AudioPlayer::openWav(const char* path) {
    file_ = LittleFS.open(path, FILE_READ);
    if (!file_) {
        return false;
    }

    uint8_t header[12];
    if (file_.read(header, sizeof(header)) != sizeof(header)) {
        return false;
    }
    if (memcmp(header, "RIFF", 4) != 0 || memcmp(header + 8, "WAVE", 4) != 0) {
        return false;
    }

    bool formatFound = false;
    bool dataFound = false;
    uint16_t audioFormat = 0;
    uint16_t channels = 0;
    uint16_t bitsPerSample = 0;
    uint32_t dataOffset = 0;
    uint32_t dataSize = 0;
    sampleRate_ = 0;

    while (file_.position() + 8 <= file_.size()) {
        uint8_t chunkHeader[8];
        if (file_.read(chunkHeader, sizeof(chunkHeader)) != sizeof(chunkHeader)) {
            return false;
        }
        const uint32_t chunkSize = readU32(chunkHeader + 4);
        const uint32_t chunkData = file_.position();

        if (memcmp(chunkHeader, "fmt ", 4) == 0 && chunkSize >= 16) {
            uint8_t format[16];
            if (file_.read(format, sizeof(format)) != sizeof(format)) {
                return false;
            }
            audioFormat = readU16(format);
            channels = readU16(format + 2);
            sampleRate_ = readU32(format + 4);
            bitsPerSample = readU16(format + 14);
            formatFound = true;
        } else if (memcmp(chunkHeader, "data", 4) == 0) {
            dataOffset = chunkData;
            dataSize = chunkSize;
            dataFound = true;
        }

        const uint32_t nextChunk = chunkData + chunkSize + (chunkSize & 1);
        if (nextChunk <= chunkData || nextChunk > file_.size()) {
            break;
        }
        file_.seek(nextChunk);
    }

    if (!formatFound || !dataFound || audioFormat != 1 || channels != 1 || bitsPerSample != 16 || sampleRate_ == 0) {
        return false;
    }
    if (dataOffset >= file_.size()) {
        return false;
    }
    if (dataSize == 0 || dataOffset + dataSize > file_.size()) {
        dataSize = file_.size() - dataOffset;
    }

    file_.seek(dataOffset);
    dataRemaining_ = dataSize;
    return true;
}

bool AudioPlayer::configureOutput(uint32_t sampleRate) {
    if (i2sReady_ && currentSampleRate_ == sampleRate) {
        return true;
    }

#if ESP_ARDUINO_VERSION_MAJOR >= 3
    if (i2sReady_) {
        i2s_.end();
        i2sReady_ = false;
    }
    i2s_.setPins(bckPin_, wsPin_, dataOutPin_);
    if (!i2s_.begin(I2S_MODE_STD, sampleRate, I2S_DATA_BIT_WIDTH_16BIT,
                    I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
        return false;
    }
#else
    if (i2sReady_) {
        i2s_driver_uninstall(I2S_NUM_0);
        i2sReady_ = false;
    }

    i2s_config_t config = {};
    config.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX);
    config.sample_rate = sampleRate;
    config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    config.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
    config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    config.intr_alloc_flags = 0;
    config.dma_buf_count = 8;
    config.dma_buf_len = 256;
    config.use_apll = false;
    config.tx_desc_auto_clear = true;
    config.fixed_mclk = 0;

    if (i2s_driver_install(I2S_NUM_0, &config, 0, nullptr) != ESP_OK) {
        return false;
    }

    i2s_pin_config_t pins = {};
    pins.bck_io_num = bckPin_;
    pins.ws_io_num = wsPin_;
    pins.data_out_num = dataOutPin_;
    pins.data_in_num = I2S_PIN_NO_CHANGE;
    if (i2s_set_pin(I2S_NUM_0, &pins) != ESP_OK) {
        i2s_driver_uninstall(I2S_NUM_0);
        return false;
    }

    i2s_zero_dma_buffer(I2S_NUM_0);
#endif
    i2sReady_ = true;
    currentSampleRate_ = sampleRate;
    return true;
}

uint16_t AudioPlayer::readU16(const uint8_t* data) const {
    return static_cast<uint16_t>(data[0]) | static_cast<uint16_t>(data[1] << 8);
}

uint32_t AudioPlayer::readU32(const uint8_t* data) const {
    return static_cast<uint32_t>(data[0]) |
           (static_cast<uint32_t>(data[1]) << 8) |
           (static_cast<uint32_t>(data[2]) << 16) |
           (static_cast<uint32_t>(data[3]) << 24);
}
