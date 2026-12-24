#pragma once

#include "AnimationEngine.h"

class IdleAnimationEngine {
public:
    IdleAnimationEngine();
    void begin(uint32_t nowMs);
    void reset(uint32_t nowMs);
    void stop();
    void update(uint32_t nowMs, bool manualInput, uint32_t randomValue, ServoTargets& targets);
    bool active() const;

private:
    AnimationId randomAnimation(uint32_t randomValue) const;
    uint32_t randomDelay(uint32_t randomValue) const;

    AnimationPlayer player_;
    bool active_;
    uint32_t startedMs_;
    uint32_t nextStartMs_;
};
