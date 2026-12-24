#pragma once

#include <stddef.h>
#include <stdint.h>

enum ServoIndex : uint8_t {
    SERVO_HEAD_Z = 0,
    SERVO_HEAD_X = 1,
    SERVO_ARM_LEFT = 2,
    SERVO_ARM_RIGHT = 3,
    SERVO_EYE_LEFT = 4,
    SERVO_EYE_RIGHT = 5,
    SERVO_COUNT = 6
};

enum AnimationId : uint8_t {
    ANIMATION_NONE = 0,
    ANIMATION_INIT = 1,
    ANIMATION_CURIOUS = 2,
    ANIMATION_HAPPY = 3,
    ANIMATION_SURPRISED = 4,
    ANIMATION_TIRED = 5,
    ANIMATION_DANCE = 6,
    ANIMATION_IDLE_CURIOUS = 7,
    ANIMATION_IDLE_HAPPY = 8,
    ANIMATION_IDLE_SAD = 9,
    ANIMATION_IDLE_HEAD_TILT = 10,
    ANIMATION_IDLE_EYE_SCAN = 11,
    ANIMATION_IDLE_ARM_GESTURE = 12
};

struct ServoTargets {
    float values[SERVO_COUNT];
};

struct Keyframe {
    uint32_t timeMs;
    float values[SERVO_COUNT];
};

struct AnimationDefinition {
    AnimationId id;
    const char* name;
    const char* soundFile;
    uint32_t durationMs;
    const Keyframe* keys;
    size_t keyCount;
};

const AnimationDefinition* animationById(AnimationId id);

class AnimationPlayer {
public:
    AnimationPlayer();
    void begin();
    void stop();
    const AnimationDefinition* start(AnimationId id, uint32_t nowMs);
    void update(uint32_t nowMs, ServoTargets& targets);
    bool active() const;

private:
    const AnimationDefinition* current_;
    uint32_t startedMs_;
};
