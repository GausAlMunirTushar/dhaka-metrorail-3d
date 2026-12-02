#pragma once

#include "utils/MathUtils.h"

enum class GateDirection {
    ENTRY,
    EXIT
};

// Animated Automatic Fare Collection (AFC) barrier gate with LED indicator & sliding glass flaps.
class AFCGate {
public:
    void initialize(const Vec3& pos, GateDirection dir);
    void update(float dt);
    void triggerOpen();
    void triggerReject();
    void reset();

    bool isOpen() const { return openAmount_ > 0.65f; }
    float getOpenAmount() const { return openAmount_; }
    float getRejectFlash() const { return rejectTimer_; }
    float getAcceptFlash() const { return acceptTimer_; }
    Vec3 getPosition() const { return pos_; }
    GateDirection getDirection() const { return dir_; }

private:
    Vec3 pos_;
    GateDirection dir_ = GateDirection::ENTRY;
    float openAmount_ = 0.0f;
    float holdTimer_ = 0.0f;
    float acceptTimer_ = 0.0f;
    float rejectTimer_ = 0.0f;
};
