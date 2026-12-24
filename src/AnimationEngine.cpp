#include "AnimationEngine.h"

static const Keyframe initKeys[] = {
    {0, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {600, {0.0f, -0.35f, 0.0f, 0.0f, -0.60f, -0.60f}},
    {1200, {-0.35f, -0.10f, 0.20f, 0.20f, -0.20f, -0.20f}},
    {1800, {0.35f, -0.10f, 0.20f, 0.20f, 0.20f, 0.20f}},
    {2400, {0.0f, 0.20f, 0.0f, 0.0f, 0.60f, 0.60f}},
    {3000, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}
};

static const Keyframe curiousKeys[] = {
    {0, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {500, {-0.65f, -0.25f, 0.0f, 0.25f, -0.35f, -0.35f}},
    {1200, {-0.65f, -0.25f, 0.0f, 0.25f, 0.35f, 0.35f}},
    {1900, {0.65f, -0.15f, 0.25f, 0.0f, -0.35f, -0.35f}},
    {2500, {0.65f, -0.15f, 0.25f, 0.0f, 0.35f, 0.35f}},
    {3200, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}
};

static const Keyframe happyKeys[] = {
    {0, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {300, {0.0f, -0.35f, 0.60f, 0.60f, -0.40f, -0.40f}},
    {700, {0.0f, 0.35f, 0.20f, 0.80f, 0.20f, 0.20f}},
    {1100, {0.0f, -0.35f, 0.80f, 0.20f, -0.40f, -0.40f}},
    {1500, {0.0f, 0.35f, 0.20f, 0.80f, 0.20f, 0.20f}},
    {1900, {0.0f, -0.20f, 0.60f, 0.60f, -0.20f, -0.20f}},
    {2400, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}
};

static const Keyframe surprisedKeys[] = {
    {0, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {150, {0.0f, -0.80f, 0.80f, 0.80f, -0.80f, -0.80f}},
    {900, {0.10f, -0.80f, 0.80f, 0.80f, -0.80f, -0.80f}},
    {1200, {0.0f, -0.60f, 0.60f, 0.60f, -0.60f, -0.60f}},
    {1800, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}
};

static const Keyframe tiredKeys[] = {
    {0, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {800, {0.0f, 0.65f, -0.25f, -0.25f, 0.75f, 0.75f}},
    {1600, {0.15f, 0.75f, -0.25f, -0.25f, 0.85f, 0.85f}},
    {2400, {-0.15f, 0.55f, -0.25f, -0.25f, 0.65f, 0.65f}},
    {3200, {0.0f, 0.75f, -0.25f, -0.25f, 0.85f, 0.85f}},
    {4000, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}
};

static const Keyframe danceKeys[] = {
    {0, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {400, {-0.50f, -0.20f, 0.80f, -0.40f, -0.40f, -0.40f}},
    {800, {0.50f, 0.20f, -0.40f, 0.80f, 0.40f, 0.40f}},
    {1200, {-0.50f, -0.20f, 0.80f, -0.40f, -0.40f, -0.40f}},
    {1600, {0.50f, 0.20f, -0.40f, 0.80f, 0.40f, 0.40f}},
    {2000, {0.0f, -0.40f, 0.60f, 0.60f, -0.60f, -0.60f}},
    {2400, {0.0f, 0.40f, 0.20f, 0.20f, 0.60f, 0.60f}},
    {2800, {-0.40f, -0.20f, 0.80f, 0.80f, -0.40f, -0.40f}},
    {3200, {0.40f, -0.20f, 0.80f, 0.80f, -0.40f, -0.40f}},
    {4000, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}
};

static const Keyframe idleCuriousKeys[] = {
    {0, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {600, {-0.45f, -0.15f, 0.0f, 0.15f, -0.25f, -0.25f}},
    {1200, {-0.45f, -0.15f, 0.0f, 0.15f, 0.25f, 0.25f}},
    {1800, {0.45f, -0.10f, 0.15f, 0.0f, -0.25f, -0.25f}},
    {2400, {0.45f, -0.10f, 0.15f, 0.0f, 0.25f, 0.25f}},
    {3000, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}
};

static const Keyframe idleHappyKeys[] = {
    {0, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {400, {0.0f, -0.25f, 0.45f, 0.45f, -0.25f, -0.25f}},
    {800, {0.0f, 0.25f, 0.15f, 0.55f, 0.15f, 0.15f}},
    {1200, {0.0f, -0.25f, 0.55f, 0.15f, -0.25f, -0.25f}},
    {1600, {0.0f, 0.25f, 0.15f, 0.55f, 0.15f, 0.15f}},
    {2200, {0.0f, -0.15f, 0.35f, 0.35f, -0.15f, -0.15f}},
    {3000, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}
};

static const Keyframe idleSadKeys[] = {
    {0, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {700, {0.0f, 0.55f, -0.15f, -0.15f, 0.65f, 0.65f}},
    {1500, {0.10f, 0.65f, -0.15f, -0.15f, 0.75f, 0.75f}},
    {2200, {-0.10f, 0.45f, -0.15f, -0.15f, 0.55f, 0.55f}},
    {3000, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}
};

static const Keyframe idleHeadTiltKeys[] = {
    {0, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {700, {-0.45f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {1400, {0.45f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {2100, {-0.45f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {3000, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}
};

static const Keyframe idleEyeScanKeys[] = {
    {0, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {500, {0.0f, 0.0f, 0.0f, 0.0f, -0.45f, -0.45f}},
    {1100, {0.0f, 0.0f, 0.0f, 0.0f, 0.45f, 0.45f}},
    {1700, {0.0f, 0.0f, 0.0f, 0.0f, -0.45f, -0.45f}},
    {2300, {0.0f, 0.0f, 0.0f, 0.0f, 0.45f, 0.45f}},
    {3000, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}
};

static const Keyframe idleArmGestureKeys[] = {
    {0, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}},
    {600, {0.0f, 0.0f, 0.65f, 0.0f, 0.0f, 0.0f}},
    {1200, {0.0f, 0.0f, 0.65f, 0.20f, 0.0f, 0.0f}},
    {1800, {0.0f, 0.0f, 0.0f, 0.65f, 0.0f, 0.0f}},
    {2400, {0.0f, 0.0f, 0.20f, 0.65f, 0.0f, 0.0f}},
    {3000, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}
};

static const AnimationDefinition animationDefinitions[] = {
    {ANIMATION_INIT, "init", "/sounds/00_init.wav", 3000, initKeys, sizeof(initKeys) / sizeof(initKeys[0])},
    {ANIMATION_CURIOUS, "curious", "/sounds/01_curious.wav", 3200, curiousKeys, sizeof(curiousKeys) / sizeof(curiousKeys[0])},
    {ANIMATION_HAPPY, "happy", "/sounds/02_happy.wav", 2400, happyKeys, sizeof(happyKeys) / sizeof(happyKeys[0])},
    {ANIMATION_SURPRISED, "surprised", "/sounds/03_surprised.wav", 1800, surprisedKeys, sizeof(surprisedKeys) / sizeof(surprisedKeys[0])},
    {ANIMATION_TIRED, "tired", "/sounds/04_tired.wav", 4000, tiredKeys, sizeof(tiredKeys) / sizeof(tiredKeys[0])},
    {ANIMATION_DANCE, "dance", "/sounds/05_dance.wav", 4000, danceKeys, sizeof(danceKeys) / sizeof(danceKeys[0])},
    {ANIMATION_IDLE_CURIOUS, "idle_curious", nullptr, 3000, idleCuriousKeys, sizeof(idleCuriousKeys) / sizeof(idleCuriousKeys[0])},
    {ANIMATION_IDLE_HAPPY, "idle_happy", nullptr, 3000, idleHappyKeys, sizeof(idleHappyKeys) / sizeof(idleHappyKeys[0])},
    {ANIMATION_IDLE_SAD, "idle_sad", nullptr, 3000, idleSadKeys, sizeof(idleSadKeys) / sizeof(idleSadKeys[0])},
    {ANIMATION_IDLE_HEAD_TILT, "idle_head_tilt", nullptr, 3000, idleHeadTiltKeys, sizeof(idleHeadTiltKeys) / sizeof(idleHeadTiltKeys[0])},
    {ANIMATION_IDLE_EYE_SCAN, "idle_eye_scan", nullptr, 3000, idleEyeScanKeys, sizeof(idleEyeScanKeys) / sizeof(idleEyeScanKeys[0])},
    {ANIMATION_IDLE_ARM_GESTURE, "idle_arm_gesture", nullptr, 3000, idleArmGestureKeys, sizeof(idleArmGestureKeys) / sizeof(idleArmGestureKeys[0])}
};

const AnimationDefinition* animationById(AnimationId id) {
    for (size_t i = 0; i < sizeof(animationDefinitions) / sizeof(animationDefinitions[0]); ++i) {
        if (animationDefinitions[i].id == id) {
            return &animationDefinitions[i];
        }
    }
    return nullptr;
}

AnimationPlayer::AnimationPlayer() : current_(nullptr), startedMs_(0) {
}

void AnimationPlayer::begin() {
    stop();
}

void AnimationPlayer::stop() {
    current_ = nullptr;
}

const AnimationDefinition* AnimationPlayer::start(AnimationId id, uint32_t nowMs) {
    current_ = animationById(id);
    if (current_ == nullptr) {
        return nullptr;
    }
    startedMs_ = nowMs;
    return current_;
}

void AnimationPlayer::update(uint32_t nowMs, ServoTargets& targets) {
    for (size_t i = 0; i < SERVO_COUNT; ++i) {
        targets.values[i] = 0.0f;
    }

    if (current_ == nullptr) {
        return;
    }

    const uint32_t elapsed = nowMs - startedMs_;
    if (elapsed >= current_->durationMs || current_->keyCount < 2) {
        current_ = nullptr;
        return;
    }

    const Keyframe* keys = current_->keys;
    size_t segment = 0;
    while (segment + 1 < current_->keyCount && elapsed >= keys[segment + 1].timeMs) {
        ++segment;
    }
    if (segment + 1 >= current_->keyCount) {
        current_ = nullptr;
        return;
    }

    const uint32_t startMs = keys[segment].timeMs;
    const uint32_t endMs = keys[segment + 1].timeMs;
    float t = 1.0f;
    if (endMs > startMs) {
        t = static_cast<float>(elapsed - startMs) / static_cast<float>(endMs - startMs);
    }
    if (t < 0.0f) {
        t = 0.0f;
    } else if (t > 1.0f) {
        t = 1.0f;
    }
    const float eased = t * t * (3.0f - 2.0f * t);

    for (size_t i = 0; i < SERVO_COUNT; ++i) {
        const float from = keys[segment].values[i];
        const float to = keys[segment + 1].values[i];
        targets.values[i] = from + (to - from) * eased;
    }
}

bool AnimationPlayer::active() const {
    return current_ != nullptr;
}
