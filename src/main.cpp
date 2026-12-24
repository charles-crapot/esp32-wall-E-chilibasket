#include <Arduino.h>
#include <HardwareSerial.h>
#include <Wire.h>
#include <esp_arduino_version.h>
#include <esp_system.h>
#include <math.h>

#include "AnimationEngine.h"
#include "AudioPlayer.h"
#include "CrsfParser.h"
#include "IdleAnimationEngine.h"
#include "Pca9685.h"

#ifndef ESP_ARDUINO_VERSION_MAJOR
#define ESP_ARDUINO_VERSION_MAJOR 2
#endif

const uint8_t ElrsRxPin = 16;
const uint8_t I2cSdaPin = 21;
const uint8_t I2cSclPin = 22;
const uint8_t AudioBckPin = 26;
const uint8_t AudioWsPin = 25;
const uint8_t AudioDataPin = 4;

const uint8_t MotorLeftPwmPin = 18;
const uint8_t MotorLeftIn1Pin = 32;
const uint8_t MotorLeftIn2Pin = 33;
const uint8_t MotorRightPwmPin = 19;
const uint8_t MotorRightIn1Pin = 27;
const uint8_t MotorRightIn2Pin = 23;
const uint8_t MotorLeftPwmChannel = 0;
const uint8_t MotorRightPwmChannel = 1;

struct ServoConfig {
    uint8_t rcChannel;
    uint8_t pcaChannel;
    uint16_t minUs;
    uint16_t neutralUs;
    uint16_t maxUs;
    bool inverted;
};

const ServoConfig servoConfigs[SERVO_COUNT] = {
    {2, 2, 950, 1500, 2000, false},
    {3, 3, 950, 1500, 2000, false},
    {5, 0, 950, 1500, 2000, false},
    {6, 1, 950, 1500, 2000, false},
    {7, 4, 950, 1500, 2000, false},
    {8, 5, 950, 1500, 2000, false}
};

CrsfParser crsf;
AnimationPlayer animations;
IdleAnimationEngine idleAnimations;
Pca9685 pca;
AudioPlayer audio;

float servoPositions[SERVO_COUNT] = {};
bool pcaReady = false;
bool haveRc = false;
uint32_t lastRcMs = 0;
bool failsafeActive = true;
bool armed = false;
bool armCandidateActive = false;
uint32_t armCandidateSince = 0;
bool animationSwitchStates[6] = {};
uint32_t lastServoUpdateMs = 0;
ServoTargets idleTargets;
bool armingSwitchState = false;

float clampFloat(float value, float minValue, float maxValue) {
    if (value < minValue) {
        return minValue;
    }
    if (value > maxValue) {
        return maxValue;
    }
    return value;
}

float normalizeChannel(uint16_t value) {
    float normalized;
    if (value >= 988) {
        normalized = static_cast<float>(value - 988) / 823.0f;
    } else {
        normalized = static_cast<float>(value - 988) / 816.0f;
    }
    normalized = clampFloat(normalized, -1.0f, 1.0f);
    if (fabsf(normalized) < 0.06f) {
        return 0.0f;
    }
    const float sign = normalized < 0.0f ? -1.0f : 1.0f;
    return sign * (fabsf(normalized) - 0.06f) / 0.94f;
}

bool switchHigh(size_t channelIndex) {
    return crsf.channel(channelIndex) > 1400;
}

bool manualAnalogInputDetected() {
    for (size_t channel = 0; channel < 9; ++channel) {
        if (channel == 4) {
            continue;
        }
        if (fabsf(normalizeChannel(crsf.channel(channel))) > 0.001f) {
            return true;
        }
    }
    return false;
}

bool animationSwitchesActive() {
    for (size_t channel = 9; channel < 16; ++channel) {
        if (switchHigh(channel)) {
            return true;
        }
    }
    return false;
}

float approach(float current, float target, float maxDelta) {
    const float delta = target - current;
    if (delta > maxDelta) {
        return current + maxDelta;
    }
    if (delta < -maxDelta) {
        return current - maxDelta;
    }
    return target;
}

uint16_t pulseForServo(size_t index, float value) {
    const ServoConfig& config = servoConfigs[index];
    if (config.inverted) {
        value = -value;
    }
    value = clampFloat(value, -1.0f, 1.0f);
    if (value < 0.0f) {
        return static_cast<uint16_t>(config.neutralUs + value * (config.neutralUs - config.minUs));
    }
    return static_cast<uint16_t>(config.neutralUs + value * (config.maxUs - config.neutralUs));
}

void setupPwm(uint8_t pin, uint8_t channel) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    (void)pin;
    (void)channel;
    ledcAttach(pin, 5000, 8);
#else
    ledcSetup(channel, 5000, 8);
    ledcAttachPin(pin, channel);
#endif
}

void writePwm(uint8_t pin, uint8_t channel, uint8_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    (void)channel;
    ledcWrite(pin, duty);
#else
    (void)pin;
    ledcWrite(channel, duty);
#endif
}

void setMotor(uint8_t pwmPin, uint8_t pwmChannel, uint8_t in1Pin, uint8_t in2Pin, float value) {
    value = clampFloat(value, -1.0f, 1.0f);
    if (fabsf(value) < 0.01f) {
        digitalWrite(in1Pin, LOW);
        digitalWrite(in2Pin, LOW);
        writePwm(pwmPin, pwmChannel, 0);
        return;
    }

    const bool forward = value > 0.0f;
    digitalWrite(in1Pin, forward ? HIGH : LOW);
    digitalWrite(in2Pin, forward ? LOW : HIGH);
    writePwm(pwmPin, pwmChannel, static_cast<uint8_t>(fabsf(value) * 255.0f));
}

bool updateArming(uint32_t now, bool linkValid) {
    const bool high = switchHigh(4);
    const bool changed = high != armingSwitchState;
    armingSwitchState = high;
    if (!linkValid || !high) {
        armed = false;
        armCandidateActive = false;
        return changed;
    }
    if (armed) {
        return changed;
    }
    if (!armCandidateActive) {
        armCandidateActive = true;
        armCandidateSince = now;
    }
    if (now - armCandidateSince >= 500) {
        armed = true;
        armCandidateActive = false;
    }
    return changed;
}

void updateAnimationTriggers(uint32_t now, bool linkValid) {
    const bool stopRequested = switchHigh(15);
    for (uint8_t i = 0; i < 6; ++i) {
        const bool high = switchHigh(9 + i);
        const bool rising = high && !animationSwitchStates[i];
        animationSwitchStates[i] = high;
        if (linkValid && !stopRequested && rising) {
            const AnimationDefinition* definition = animations.start(static_cast<AnimationId>(i + 1), now);
            if (definition != nullptr) {
                audio.play(definition->soundFile);
            }
        }
    }
    if (linkValid && stopRequested && animations.active()) {
        animations.stop();
        audio.stop();
    }
}

void updateServosAndMotors(uint32_t now, bool linkValid) {
    if (now - lastServoUpdateMs < 20) {
        return;
    }
    const float dt = static_cast<float>(now - lastServoUpdateMs) / 1000.0f;
    lastServoUpdateMs = now;

    ServoTargets animationTargets;
    animations.update(now, animationTargets);

    for (size_t i = 0; i < SERVO_COUNT; ++i) {
        float target = 0.0f;
        if (linkValid) {
            if (animations.active()) {
                target = animationTargets.values[i];
            } else if (idleAnimations.active()) {
                target = idleTargets.values[i];
            }
            const float manual = normalizeChannel(crsf.channel(servoConfigs[i].rcChannel));
            if (fabsf(manual) > 0.001f) {
                target = manual;
            }
        }
        servoPositions[i] = approach(servoPositions[i], target, 4.0f * dt);
        if (pcaReady) {
            pca.setPulse(servoConfigs[i].pcaChannel, pulseForServo(i, servoPositions[i]));
        }
    }

    if (linkValid && armed) {
        setMotor(MotorLeftPwmPin, MotorLeftPwmChannel, MotorLeftIn1Pin, MotorLeftIn2Pin,
                 normalizeChannel(crsf.channel(0)));
        setMotor(MotorRightPwmPin, MotorRightPwmChannel, MotorRightIn1Pin, MotorRightIn2Pin,
                 normalizeChannel(crsf.channel(1)));
    } else {
        setMotor(MotorLeftPwmPin, MotorLeftPwmChannel, MotorLeftIn1Pin, MotorLeftIn2Pin, 0.0f);
        setMotor(MotorRightPwmPin, MotorRightPwmChannel, MotorRightIn1Pin, MotorRightIn2Pin, 0.0f);
    }
}

void setup() {
    Serial.begin(115200);
    Serial2.begin(115200, SERIAL_8N1, ElrsRxPin, -1);

    pinMode(MotorLeftIn1Pin, OUTPUT);
    pinMode(MotorLeftIn2Pin, OUTPUT);
    pinMode(MotorRightIn1Pin, OUTPUT);
    pinMode(MotorRightIn2Pin, OUTPUT);
    digitalWrite(MotorLeftIn1Pin, LOW);
    digitalWrite(MotorLeftIn2Pin, LOW);
    digitalWrite(MotorRightIn1Pin, LOW);
    digitalWrite(MotorRightIn2Pin, LOW);
    setupPwm(MotorLeftPwmPin, MotorLeftPwmChannel);
    setupPwm(MotorRightPwmPin, MotorRightPwmChannel);
    writePwm(MotorLeftPwmPin, MotorLeftPwmChannel, 0);
    writePwm(MotorRightPwmPin, MotorRightPwmChannel, 0);

    Wire.begin(I2cSdaPin, I2cSclPin);
    Wire.setClock(400000);
    pcaReady = pca.begin(Wire, 0x40);
    if (!pcaReady) {
        Serial.println("PCA9685 not found");
    }

    audio.begin(AudioBckPin, AudioWsPin, AudioDataPin);
    animations.begin();
    const uint32_t now = millis();
    idleAnimations.begin(now);
    lastServoUpdateMs = now;
}

void loop() {
    const uint32_t now = millis();
    while (Serial2.available() > 0) {
        const int value = Serial2.read();
        if (value >= 0 && crsf.pushByte(static_cast<uint8_t>(value))) {
            haveRc = true;
            lastRcMs = now;
        }
    }

    const bool linkValid = haveRc && (now - lastRcMs <= 500);
    if (!linkValid) {
        if (!failsafeActive) {
            failsafeActive = true;
            armed = false;
            armCandidateActive = false;
            animations.stop();
            audio.stop();
        }
    } else {
        failsafeActive = false;
    }

    const bool armingInput = updateArming(now, linkValid);
    updateAnimationTriggers(now, linkValid);
    const bool manualInput = !linkValid || manualAnalogInputDetected() || armingInput ||
                             animationSwitchesActive() || animations.active();
    idleAnimations.update(now, manualInput, esp_random(), idleTargets);
    updateServosAndMotors(now, linkValid);
    audio.update();
}
