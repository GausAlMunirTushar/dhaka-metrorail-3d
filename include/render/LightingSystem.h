#pragma once

#include "utils/MathUtils.h"

enum class TimeOfDay {
    DAY = 0,
    SUNSET,
    NIGHT
};

// Day / Golden Sunset / Dhaka Night lighting, fog, sky dome & local station/headlight illumination.
class LightingSystem {
public:
    void initialize();
    void reset();
    void update(float dt);
    void apply(const Vec3& focusStationPos, const Vec3& trainHeadPos, const Vec3& trainHeadDir) const;
    void renderSky(const Vec3& cameraPos) const;

    void setMode(TimeOfDay mode);
    void cycleMode();
    void snapToTarget();

    TimeOfDay getMode() const { return targetMode_; }
    const char* getModeName() const;
    float getNightFactor() const { return nightFactor_; }
    float getSunsetFactor() const { return sunsetFactor_; }
    Color getSkyColor() const;

private:
    TimeOfDay targetMode_ = TimeOfDay::DAY;
    float nightFactor_ = 0.0f;
    float sunsetFactor_ = 0.0f;
};
