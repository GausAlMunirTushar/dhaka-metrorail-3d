#pragma once

#include "utils/MathUtils.h"

enum class CameraMode {
    FIRST_PERSON = 0,
    THIRD_PERSON,
    DRONE_FREE,
    DRONE_FOLLOW_TRAIN,
    DRONE_CORRIDOR,
    CAB_VIEW,
    STREET_VIEW,
    STATION_SHOWCASE
};

// Multi-mode camera supporting PRD First/Third-Person passenger views
// plus real-life Quadcopter Drone, Train-Tracking Drone, Cab & Street views.
class Camera {
public:
    void initialize();
    void reset(const Vec3& playerPos, float playerYaw);

    void setProjection(int width, int height) const;
    void applyView() const;

    void setMode(CameraMode mode, const Vec3& focusPos, float focusYaw);
    void toggleFirstThirdPerson();

    // Per-frame camera update
    void update(float dt, const Vec3& playerPos, float playerYaw, float playerPitch, bool playerOnTrain,
                const Vec3& trainHeadPos, const Vec3& trainDir, const Vec3& nearestStationPos);

    // Drone manual flight inputs (active in DRONE_FREE)
    void applyDroneInput(float dt, float fwd, float right, float up, float yawInput, bool boost);
    void lookDelta(float dx, float dy);
    void zoom(float amount);

    CameraMode getMode() const { return mode_; }
    bool isDroneMode() const {
        return mode_ == CameraMode::DRONE_FREE ||
               mode_ == CameraMode::DRONE_FOLLOW_TRAIN ||
               mode_ == CameraMode::DRONE_CORRIDOR;
    }
    bool isPlayerControlledCamera() const {
        return mode_ == CameraMode::FIRST_PERSON || mode_ == CameraMode::THIRD_PERSON;
    }
    const char* getModeName() const;
    Vec3 getPosition() const { return pos_; }
    Vec3 getForward() const { return (target_ - pos_).normalized(); }
    Vec3 getRight() const;
    float getYaw() const { return yaw_; }
    float getPitch() const { return pitch_; }
    float getFov() const { return fov_; }
    float getDroneSpeed() const { return droneVel_.length(); }

private:
    CameraMode mode_ = CameraMode::THIRD_PERSON;
    Vec3 pos_{0.0f, 3.0f, 0.0f};
    Vec3 target_{0.0f, 2.0f, 10.0f};
    Vec3 dronePos_{-38.0f, 46.0f, 1345.0f};
    Vec3 droneVel_{0.0f, 0.0f, 0.0f};
    float yaw_ = 0.0f;       // 0 looks +Z (south), positive turns right (-X)
    float pitch_ = -12.0f;
    float fov_ = 58.0f;
    float orbitTime_ = 0.0f;
    bool initialized_ = false;
};
