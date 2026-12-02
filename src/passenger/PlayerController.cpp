#include "passenger/PlayerController.h"

#include <cmath>
#include <vector>

#include "core/Config.h"
#include "simulation/CollisionSystem.h"
#include "station/Station.h"
#include "train/MetroTrain.h"

void PlayerController::initialize(const Vec3& startPos) {
    // 0: Tushar (Male, primary player — teal/navy jacket + dark backpack)
    AvatarStyle tushar;
    tushar.name = "Tushar";
    tushar.isFemale = false;
    tushar.topColor = Color(0.08f, 0.44f, 0.56f, 1.0f);
    tushar.bottomColor = Color(0.16f, 0.20f, 0.28f, 1.0f);
    tushar.accentColor = Color(0.22f, 0.24f, 0.28f, 1.0f);
    tushar.hairColor = Color(0.09f, 0.08f, 0.08f, 1.0f);
    tushar.skinColor = Color(0.76f, 0.58f, 0.45f, 1.0f);
    tushar.hasBackpack = true;
    tushar.heightScale = 1.02f;

    // 1: Afia (Female companion — maroon/crimson kamiz + cream orna + long dark hair)
    AvatarStyle afia;
    afia.name = "Afia";
    afia.isFemale = true;
    afia.topColor = Color(0.74f, 0.16f, 0.28f, 1.0f);
    afia.bottomColor = Color(0.92f, 0.88f, 0.80f, 1.0f);
    afia.accentColor = Color(0.96f, 0.86f, 0.68f, 1.0f);
    afia.hairColor = Color(0.07f, 0.06f, 0.07f, 1.0f);
    afia.skinColor = Color(0.82f, 0.65f, 0.53f, 1.0f);
    afia.hasBackpack = false;
    afia.heightScale = 0.96f;

    // 2: Bulbul (Male companion — mustard/olive casual shirt + royal blue backpack)
    AvatarStyle bulbul;
    bulbul.name = "Bulbul";
    bulbul.isFemale = false;
    bulbul.topColor = Color(0.78f, 0.56f, 0.14f, 1.0f);
    bulbul.bottomColor = Color(0.20f, 0.22f, 0.24f, 1.0f);
    bulbul.accentColor = Color(0.14f, 0.34f, 0.68f, 1.0f);
    bulbul.hairColor = Color(0.11f, 0.09f, 0.08f, 1.0f);
    bulbul.skinColor = Color(0.72f, 0.54f, 0.41f, 1.0f);
    bulbul.hasBackpack = true;
    bulbul.heightScale = 1.00f;

    avatars_[0].initialize(tushar, startPos);
    avatars_[1].initialize(afia, startPos + Vec3(-0.75f, 0.0f, -1.2f));
    avatars_[2].initialize(bulbul, startPos + Vec3(0.75f, 0.0f, -1.5f));
    activeIndex_ = 0;
    yaw_ = 0.0f; // facing straight up the street escalator into the station!
    pitch_ = -5.0f;
    velY_ = 0.0f;
    grounded_ = true;
    boardedTrainSlot_ = -1;
}

void PlayerController::reset(const Vec3& startPos) {
    initialize(startPos);
}

void PlayerController::lookDelta(float dx, float dy) {
    yaw_ = MathUtils::wrapAngle(yaw_ - dx * Config::MOUSE_SENSITIVITY);
    pitch_ = MathUtils::clamp(pitch_ - dy * Config::MOUSE_SENSITIVITY, -72.0f, 68.0f);
}

void PlayerController::switchActiveAvatar() {
    activeIndex_ = (activeIndex_ + 1) % 3;
    yaw_ = getActiveAvatar().getYaw();
}

void PlayerController::toggleSitOnTrain() {
    if (!isOnTrain()) return;
    PassengerAvatar& av = getActiveAvatar();
    av.setSeated(!av.isSeated());
    if (av.isSeated()) {
        // Snap neatly onto nearest coach side bench facing across aisle toward the city window
        const float side = trainLocalOffset_.x < 0.0f ? -1.0f : 1.0f;
        trainLocalOffset_.x = side * (Config::COACH_WIDTH * 0.5f - 0.50f);
        yaw_ = side < 0.0f ? 90.0f : -90.0f;
        av.setYaw(yaw_);
    }
}

void PlayerController::boardTrain(const MetroTrain& train, int trainSlot) {
    boardedTrainSlot_ = trainSlot;
    velY_ = 0.0f;
    grounded_ = true;
    PassengerAvatar& av = getActiveAvatar();
    av.setSeated(false);
    const Vec3 cur = av.getPosition();
    trainLocalOffset_ = Vec3(0.0f, 0.0f, MathUtils::clamp(cur.z - train.getCenterZ(),
                                                          -Config::TRAIN_TOTAL_LENGTH * 0.45f,
                                                          Config::TRAIN_TOTAL_LENGTH * 0.45f));
    av.setPosition(Vec3(train.getTrackX() + trainLocalOffset_.x, Config::TRAIN_FLOOR_Y,
                        train.getCenterZ() + trainLocalOffset_.z));
}

void PlayerController::alightTrain(const MetroTrain& train) {
    if (!isOnTrain()) return;
    PassengerAvatar& av = getActiveAvatar();
    av.setSeated(false);
    const float platformX = (train.getDirection() == TravelDirection::SOUTHBOUND) ? -5.15f : 5.15f;
    av.setPosition(Vec3(platformX, Config::PLATFORM_Y, train.getCenterZ() + trainLocalOffset_.z));
    boardedTrainSlot_ = -1;
}

void PlayerController::teleportTo(const Vec3& pos, float yawDeg) {
    boardedTrainSlot_ = -1;
    velY_ = 0.0f;
    grounded_ = true;
    yaw_ = yawDeg;
    pitch_ = -6.0f;
    for (int i = 0; i < 3; ++i) {
        avatars_[static_cast<size_t>(i)].setSeated(false);
    }
    getActiveAvatar().setPosition(pos);
    getActiveAvatar().setYaw(yawDeg);
    int slot = 0;
    for (int i = 0; i < 3; ++i) {
        if (i == activeIndex_) continue;
        const float ox = (slot == 0) ? -0.95f : 0.95f;
        avatars_[static_cast<size_t>(i)].setPosition(pos + Vec3(ox, 0.0f, -1.2f));
        avatars_[static_cast<size_t>(i)].setYaw(yawDeg);
        ++slot;
    }
}

void PlayerController::update(float dt, float moveFwd, float moveRight, bool sprint, bool jumpPressed,
                              const std::vector<Station>& stations, const CollisionSystem& collision,
                              const MetroTrain& southTrain, const MetroTrain& northTrain, bool freeExplore) {
    PassengerAvatar& av = getActiveAvatar();
    const float yr = MathUtils::toRadians(yaw_);
    const Vec3 fwd(std::sin(yr), 0.0f, std::cos(yr));
    const Vec3 right(-std::cos(yr), 0.0f, std::sin(yr));

    Vec3 wish = fwd * moveFwd + right * moveRight;
    const float wishLen = wish.length();
    if (wishLen > 1.0f) wish = wish * (1.0f / wishLen);

    const float spd = sprint ? Config::PLAYER_RUN_SPEED : Config::PLAYER_WALK_SPEED;

    // Case 1: Riding inside a moving MetroTrain
    if (isOnTrain()) {
        const MetroTrain& tr = (boardedTrainSlot_ == 0) ? southTrain : northTrain;
        if (av.isSeated() && wishLen > 0.25f) {
            av.setSeated(false); // stand up automatically when walking
        }
        if (!av.isSeated()) {
            const Vec3 delta = wish * (spd * 0.65f * dt);
            trainLocalOffset_.x += delta.x;
            trainLocalOffset_.z += delta.z;

            // Check if player walks out through an open doorway onto the platform!
            const float exitX = (tr.getDirection() == TravelDirection::SOUTHBOUND) ? -1.15f : 1.15f;
            const bool steppingTowardPlatform = (tr.getDirection() == TravelDirection::SOUTHBOUND)
                                              ? (trainLocalOffset_.x < exitX)
                                              : (trainLocalOffset_.x > exitX);
            Vec3 worldCandidate(tr.getTrackX() + trainLocalOffset_.x, Config::TRAIN_FLOOR_Y,
                                tr.getCenterZ() + trainLocalOffset_.z);
            if (steppingTowardPlatform && tr.isNearOpenDoorway(worldCandidate)) {
                alightTrain(tr);
                return;
            }
        }
        Vec3 worldPos(tr.getTrackX() + trainLocalOffset_.x, Config::TRAIN_FLOOR_Y,
                      tr.getCenterZ() + trainLocalOffset_.z);
        tr.clampInsideInterior(worldPos);
        trainLocalOffset_.x = worldPos.x - tr.getTrackX();
        trainLocalOffset_.z = worldPos.z - tr.getCenterZ();
        av.setPosition(worldPos);
        if (!av.isSeated()) av.setYaw(yaw_);
        av.updateAnimation(dt, av.isSeated() ? 0.0f : wishLen * spd * 0.65f);
        return;
    }

    // Case 2: Walking on Street, Escalators, Concourse, or Platform
    Vec3 pos = av.getPosition();
    Vec3 nextPos = pos + wish * (spd * dt);

    // Gentle automatic upward escalator glide when standing on an escalator belt and not walking backward
    for (const auto& st : stations) {
        if (!st.isInsideStationRange(pos.z)) continue;
        const float lz = pos.z - st.getZ();
        const float ax = std::fabs(pos.x);
        const bool onStreetEsc = (ax >= Config::STREET_ESC_X - Config::STREET_ESC_HALF_W &&
                                  ax <= Config::STREET_ESC_X + Config::STREET_ESC_HALF_W &&
                                  lz >= Config::STREET_ESC_Z0 + 0.2f && lz <= Config::STREET_ESC_Z1 - 0.1f &&
                                  pos.y < Config::CONCOURSE_Y - 0.1f);
        const bool onPlatEsc   = (ax >= Config::PLAT_ESC_X - Config::PLAT_ESC_HALF_W &&
                                  ax <= Config::PLAT_ESC_X + Config::PLAT_ESC_HALF_W &&
                                  lz >= Config::PLAT_ESC_Z0 + 0.2f && lz <= Config::PLAT_ESC_Z1 - 0.1f &&
                                  pos.y >= Config::CONCOURSE_Y - 0.5f && pos.y < Config::PLATFORM_Y - 0.1f);
        if ((onStreetEsc || onPlatEsc) && wish.z >= -0.05f) {
            nextPos.z += 2.4f * dt; // real moving escalator carries Tushar, Afia & Bulbul up smoothly!
        }
        break;
    }

    // Check seamless walk-in boarding through an open train doorway from the platform!
    if (pos.y > Config::PLATFORM_Y - 1.0f) {
        if (southTrain.isNearOpenDoorway(nextPos) && nextPos.x > -Config::PLATFORM_INNER_X - 0.25f) {
            boardTrain(southTrain, 0);
            return;
        }
        if (northTrain.isNearOpenDoorway(nextPos) && nextPos.x < Config::PLATFORM_INNER_X + 0.25f) {
            boardTrain(northTrain, 1);
            return;
        }
    }

    // Resolve horizontal collision (walls, closed AFC gates, platform railings/PSDs)
    nextPos = collision.resolveHorizontal(pos, nextPos, stations, southTrain, northTrain, freeExplore);

    // Sample continuous 3-level floor height (Street <-> Escalator <-> Concourse <-> Escalator <-> Platform)
    float floorY = Config::GROUND_Y;
    for (const auto& st : stations) {
        if (st.isInsideStationRange(nextPos.z)) {
            float candidateY = Config::GROUND_Y;
            if (st.sampleFloorY(nextPos.x, nextPos.z, pos.y, candidateY)) {
                floorY = candidateY;
                break;
            }
        }
    }

    if (jumpPressed && grounded_) {
        velY_ = Config::JUMP_VELOCITY;
        grounded_ = false;
    }
    if (!grounded_) {
        velY_ -= Config::GRAVITY * dt;
        nextPos.y = pos.y + velY_ * dt;
        if (nextPos.y <= floorY) {
            nextPos.y = floorY;
            velY_ = 0.0f;
            grounded_ = true;
        }
    } else {
        // Smooth vertical interpolation up/down escalators
        const float dy = floorY - pos.y;
        const float maxStep = 14.0f * dt;
        nextPos.y = std::fabs(dy) <= maxStep ? floorY : (pos.y + (dy > 0 ? maxStep : -maxStep));
    }

    av.setPosition(nextPos);
    av.setYaw(yaw_);
    const float movedDist = (nextPos - pos).lengthXZ();
    av.updateAnimation(dt, dt > 1e-4f ? movedDist / dt : 0.0f);
}
