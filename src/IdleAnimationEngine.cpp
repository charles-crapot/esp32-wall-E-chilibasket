#include "IdleAnimationEngine.h"

namespace {
const uint32_t FirstIdleDelayMs = 25000;
const uint32_t MinIdleDelayMs = 30000;
const uint32_t MaxIdleDelayMs = 45000;
const uint32_t IdleGestureDurationMs = 3000;
const uint32_t IdleVariantCount = 6;
}

IdleAnimationEngine::IdleAnimationEngine() : active_(false), startedMs_(0), nextStartMs_(FirstIdleDelayMs) {
}

void IdleAnimationEngine::begin(uint32_t nowMs) {
    reset(nowMs);
}

void IdleAnimationEngine::reset(uint32_t nowMs) {
    player_.begin();
    active_ = false;
    startedMs_ = 0;
    nextStartMs_ = nowMs + FirstIdleDelayMs;
}

void IdleAnimationEngine::stop() {
    player_.stop();
    active_ = false;
}

void IdleAnimationEngine::update(uint32_t nowMs, bool manualInput, uint32_t randomValue, ServoTargets& targets) {
    if (manualInput) {
        player_.stop();
        active_ = false;
        nextStartMs_ = nowMs + FirstIdleDelayMs;
        player_.update(nowMs, targets);
        return;
    }

    if (active_) {
        if (nowMs - startedMs_ >= IdleGestureDurationMs) {
            player_.stop();
            active_ = false;
            nextStartMs_ = nowMs + randomDelay(randomValue);
        } else {
            player_.update(nowMs, targets);
            return;
        }
    }

    player_.update(nowMs, targets);
    if (!active_ && nowMs >= nextStartMs_) {
        if (player_.start(randomAnimation(randomValue), nowMs) != nullptr) {
            active_ = true;
            startedMs_ = nowMs;
            player_.update(nowMs, targets);
        }
    }
}

bool IdleAnimationEngine::active() const {
    return active_;
}

AnimationId IdleAnimationEngine::randomAnimation(uint32_t randomValue) const {
    return static_cast<AnimationId>(ANIMATION_IDLE_CURIOUS + (randomValue % IdleVariantCount));
}

uint32_t IdleAnimationEngine::randomDelay(uint32_t randomValue) const {
    const uint32_t range = MaxIdleDelayMs - MinIdleDelayMs + 1;
    return MinIdleDelayMs + ((randomValue / IdleVariantCount) % range);
}
