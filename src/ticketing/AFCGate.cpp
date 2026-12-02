#include "ticketing/AFCGate.h"

#include <algorithm>

void AFCGate::initialize(const Vec3& pos, GateDirection dir) {
    pos_ = pos;
    dir_ = dir;
    reset();
}

void AFCGate::reset() {
    openAmount_ = 0.0f;
    holdTimer_ = 0.0f;
    acceptTimer_ = 0.0f;
    rejectTimer_ = 0.0f;
}

void AFCGate::triggerOpen() {
    holdTimer_ = 5.5f; // enough time for Tushar + Afia + Bulbul to pass cleanly
    acceptTimer_ = 2.0f;
    rejectTimer_ = 0.0f;
}

void AFCGate::triggerReject() {
    rejectTimer_ = 1.6f;
    acceptTimer_ = 0.0f;
}

void AFCGate::update(float dt) {
    if (holdTimer_ > 0.0f) {
        holdTimer_ = std::max(0.0f, holdTimer_ - dt);
        openAmount_ = std::min(1.0f, openAmount_ + dt * 4.0f);
    } else {
        openAmount_ = std::max(0.0f, openAmount_ - dt * 2.8f);
    }
    if (acceptTimer_ > 0.0f) acceptTimer_ = std::max(0.0f, acceptTimer_ - dt);
    if (rejectTimer_ > 0.0f) rejectTimer_ = std::max(0.0f, rejectTimer_ - dt);
}
