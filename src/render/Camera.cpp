#include "render/Camera.h"

#include <cmath>

#include "core/Config.h"
#include "core/GLHeaders.h"

using MathUtils::clamp;
using MathUtils::toRadians;

void Camera::initialize() {
    fov_ = Config::FOV_DEFAULT;
    mode_ = CameraMode::THIRD_PERSON;
    initialized_ = false;
}

void Camera::reset(const Vec3& playerPos, float playerYaw) {
    fov_ = Config::FOV_DEFAULT;
    mode_ = CameraMode::THIRD_PERSON;
    yaw_ = playerYaw;
    pitch_ = -12.0f;
    dronePos_ = playerPos + Vec3(-42.0f, 44.0f, -52.0f);
    droneVel_ = {0.0f, 0.0f, 0.0f};
    orbitTime_ = 0.0f;
    initialized_ = false;
}

void Camera::setProjection(int width, int height) const {
    const float aspect = height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(fov_, aspect, Config::NEAR_PLANE, Config::FAR_PLANE);
    glMatrixMode(GL_MODELVIEW);
}

void Camera::applyView() const {
    gluLookAt(pos_.x, pos_.y, pos_.z, target_.x, target_.y, target_.z, 0.0, 1.0, 0.0);
}

void Camera::setMode(CameraMode mode, const Vec3& focusPos, float focusYaw) {
    if (mode == CameraMode::DRONE_FREE && mode_ != CameraMode::DRONE_FREE) {
        // Launch drone smoothly from above the current scene focus
        dronePos_ = Vec3(focusPos.x - 32.0f, std::max(focusPos.y + 32.0f, 34.0f), focusPos.z - 42.0f);
        droneVel_ = {0.0f, 0.0f, 0.0f};
        const Vec3 toFocus = (focusPos + Vec3(0.0f, 8.0f, 0.0f) - dronePos_).normalized();
        yaw_ = MathUtils::toDegrees(std::atan2(toFocus.x, toFocus.z));
        pitch_ = clamp(MathUtils::toDegrees(std::asin(clamp(toFocus.y, -1.0f, 1.0f))), -82.0f, 45.0f);
    } else if (mode == CameraMode::FIRST_PERSON || mode == CameraMode::THIRD_PERSON) {
        yaw_ = focusYaw;
    }
    mode_ = mode;
}

void Camera::toggleFirstThirdPerson() {
    if (mode_ == CameraMode::FIRST_PERSON) mode_ = CameraMode::THIRD_PERSON;
    else mode_ = CameraMode::FIRST_PERSON;
}

void Camera::lookDelta(float dx, float dy) {
    yaw_ = MathUtils::wrapAngle(yaw_ - dx * Config::MOUSE_SENSITIVITY);
    pitch_ = clamp(pitch_ - dy * Config::MOUSE_SENSITIVITY, -82.0f, 75.0f);
}

void Camera::zoom(float amount) {
    fov_ = clamp(fov_ - amount, Config::FOV_MIN, Config::FOV_MAX);
}

void Camera::applyDroneInput(float dt, float fwd, float right, float up, float yawInput, bool boost) {
    if (mode_ != CameraMode::DRONE_FREE) return;
    yaw_ = MathUtils::wrapAngle(yaw_ - yawInput * 75.0f * dt);

    const float yr = toRadians(yaw_);
    const Vec3 flatFwd(std::sin(yr), 0.0f, std::cos(yr));
    const Vec3 flatRight(-std::cos(yr), 0.0f, std::sin(yr));

    const float spd = boost ? Config::DRONE_BOOST_SPEED : Config::DRONE_SPEED;
    const Vec3 desiredVel = flatFwd * (fwd * spd) + flatRight * (right * spd) + Vec3(0.0f, up * spd * 0.65f, 0.0f);
    const float k = 1.0f - std::exp(-Config::DRONE_DAMPING * dt);
    droneVel_ = droneVel_ + (desiredVel - droneVel_) * k;
    dronePos_ += droneVel_ * dt;

    dronePos_.x = clamp(dronePos_.x, -260.0f, 260.0f);
    dronePos_.y = clamp(dronePos_.y, 2.5f, 340.0f);
    dronePos_.z = clamp(dronePos_.z, Config::CORRIDOR_START_Z - 120.0f, Config::CORRIDOR_END_Z + 120.0f);
}

void Camera::update(float dt, const Vec3& playerPos, float playerYaw, float playerPitch, bool playerOnTrain,
                    const Vec3& trainHeadPos, const Vec3& trainDir, const Vec3& nearestStationPos) {
    orbitTime_ += dt;
    const float smooth = 1.0f - std::exp(-7.5f * dt);

    switch (mode_) {
        case CameraMode::FIRST_PERSON: {
            yaw_ = playerYaw;
            pitch_ = playerPitch;
            const float yr = toRadians(yaw_), pr = toRadians(pitch_);
            const Vec3 look(std::sin(yr) * std::cos(pr), std::sin(pr), std::cos(yr) * std::cos(pr));
            pos_ = playerPos + Vec3(0.0f, Config::PLAYER_EYE_HEIGHT, 0.0f);
            target_ = pos_ + look * 12.0f;
            initialized_ = true;
            break;
        }

        case CameraMode::THIRD_PERSON: {
            yaw_ = playerYaw;
            pitch_ = clamp(playerPitch, -45.0f, 30.0f);
            const float yr = toRadians(yaw_), pr = toRadians(pitch_);
            const Vec3 look(std::sin(yr) * std::cos(pr), std::sin(pr), std::cos(yr) * std::cos(pr));
            const float dist = playerOnTrain ? 2.4f : 4.4f;
            const float lift = playerOnTrain ? 1.85f : 2.35f;
            Vec3 desiredPos = playerPos + Vec3(0.0f, lift, 0.0f) - look * dist;
            // Ceiling-safe clamp inside the station concourse so camera never clips into viaduct deck overhead
            if (playerPos.y >= Config::CONCOURSE_Y - 0.8f && playerPos.y <= Config::CONCOURSE_Y + 2.2f) {
                desiredPos.y = std::min(desiredPos.y, Config::VIADUCT_DECK_Y - 2.15f);
            }
            const Vec3 desiredTarget = playerPos + Vec3(0.0f, 1.55f, 0.0f) + look * 4.5f;
            if (!initialized_) {
                pos_ = desiredPos;
                target_ = desiredTarget;
                initialized_ = true;
            } else {
                pos_ = pos_ + (desiredPos - pos_) * smooth;
                target_ = target_ + (desiredTarget - target_) * smooth;
            }
            break;
        }

        case CameraMode::DRONE_FREE: {
            const float yr = toRadians(yaw_), pr = toRadians(pitch_);
            const Vec3 look(std::sin(yr) * std::cos(pr), std::sin(pr), std::cos(yr) * std::cos(pr));
            // Subtle realistic aerial hover micro-float
            const float hoverY = std::sin(orbitTime_ * 1.6f) * 0.14f;
            pos_ = dronePos_ + Vec3(0.0f, hoverY, 0.0f);
            target_ = pos_ + look * 40.0f;
            break;
        }

        case CameraMode::DRONE_FOLLOW_TRAIN: {
            // Unobstructed cinematic DJI-style aerial drone soaring above the avenue & tracking the 6-car metro
            const float sway = std::sin(orbitTime_ * 0.35f);
            const Vec3 trainMid = trainHeadPos - trainDir * 24.0f;
            const Vec3 desiredPos(trainMid.x - 16.5f + 5.0f * sway,
                                  Config::VIADUCT_DECK_Y + 13.0f + 3.5f * std::cos(orbitTime_ * 0.28f),
                                  trainHeadPos.z + trainDir.z * 26.0f);
            const Vec3 desiredTarget = trainHeadPos - trainDir * 26.0f + Vec3(0.0f, 1.8f, 0.0f);
            const float k = 1.0f - std::exp(-3.5f * dt);
            pos_ = pos_ + (desiredPos - pos_) * k;
            target_ = target_ + (desiredTarget - target_) * k;
            break;
        }

        case CameraMode::DRONE_CORRIDOR: {
            // High panoramic drone soaring over the MRT Line-6 viaduct & Dhaka skyline
            const Vec3 anchor = trainHeadPos;
            const Vec3 desiredPos(anchor.x - 68.0f + 18.0f * std::sin(orbitTime_ * 0.16f),
                                  92.0f + 10.0f * std::cos(orbitTime_ * 0.12f),
                                  anchor.z - 125.0f);
            const Vec3 desiredTarget(0.0f, Config::VIADUCT_DECK_Y, anchor.z + 90.0f);
            const float k = 1.0f - std::exp(-2.2f * dt);
            pos_ = pos_ + (desiredPos - pos_) * k;
            target_ = target_ + (desiredTarget - target_) * k;
            break;
        }

        case CameraMode::CAB_VIEW: {
            // Driver's seat inside Car 1 looking directly down the elevated tracks & overhead catenary
            pos_ = trainHeadPos + Vec3(0.0f, 2.15f, 0.0f) + trainDir * 0.35f;
            target_ = pos_ + trainDir * 60.0f + Vec3(0.0f, -0.8f, 0.0f);
            break;
        }

        case CameraMode::STREET_VIEW: {
            // Bustling Dhaka street level looking up at the viaduct piers, traffic, and passing metro
            const Vec3 desiredPos(-17.8f, 2.2f, nearestStationPos.z - 52.0f);
            const Vec3 desiredTarget(0.0f, Config::VIADUCT_DECK_Y + 1.2f, nearestStationPos.z - 4.0f);
            const float k = 1.0f - std::exp(-4.0f * dt);
            pos_ = pos_ + (desiredPos - pos_) * k;
            target_ = target_ + (desiredTarget - target_) * k;
            break;
        }

        case CameraMode::STATION_SHOWCASE: {
            // Interior architectural view of the concourse: TVMs, Ticket Counter, glowing Route Board & AFC gates
            const Vec3 desiredPos(4.5f, Config::CONCOURSE_Y + 2.8f, nearestStationPos.z - 11.5f);
            const Vec3 desiredTarget(-4.2f, Config::CONCOURSE_Y + 1.2f, nearestStationPos.z - 4.5f);
            const float k = 1.0f - std::exp(-4.0f * dt);
            pos_ = pos_ + (desiredPos - pos_) * k;
            target_ = target_ + (desiredTarget - target_) * k;
            break;
        }
    }
}

Vec3 Camera::getRight() const {
    const Vec3 fwd = getForward();
    const Vec3 flat(fwd.x, 0.0f, fwd.z);
    if (flat.lengthSq() > 1e-6f) {
        return flat.cross(Vec3(0.0f, 1.0f, 0.0f)).normalized();
    }
    return Vec3(1.0f, 0.0f, 0.0f);
}

const char* Camera::getModeName() const {
    switch (mode_) {
        case CameraMode::FIRST_PERSON: return "First-Person Passenger";
        case CameraMode::THIRD_PERSON: return "Third-Person (3 Avatars)";
        case CameraMode::DRONE_FREE: return "Free Quadcopter Drone";
        case CameraMode::DRONE_FOLLOW_TRAIN: return "Drone: Train Tracker";
        case CameraMode::DRONE_CORRIDOR: return "Drone: Dhaka Corridor";
        case CameraMode::CAB_VIEW: return "Metro Driver's Cab";
        case CameraMode::STREET_VIEW: return "Dhaka Street Up-View";
        case CameraMode::STATION_SHOWCASE: return "Station Concourse View";
    }
    return "Camera";
}
