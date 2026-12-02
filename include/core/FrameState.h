#pragma once

// Per-frame read-only rendering state populated once per frame by Application.
struct FrameState {
    float nightFactor = 0.0f;    // 0 = full day, 1 = full night
    float sunsetFactor = 0.0f;   // 1 at golden sunset, 0 otherwise
    float simTime = 0.0f;
    float realTime = 0.0f;

    static FrameState& get() {
        static FrameState instance;
        return instance;
    }
};
