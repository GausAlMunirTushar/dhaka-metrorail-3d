#pragma once

#include <array>
#include <vector>

#include "passenger/PassengerAvatar.h"
#include "route/MetroRoute.h"
#include "utils/MathUtils.h"

class CollisionSystem;
class MetroTrain;
class Station;

// Controls the active team-member avatar (default: Tushar; switchable with C to Afia/Bulbul),
// handles 3-level walking/escalator elevation, jumping (disabled inside train), and train boarding.
class PlayerController {
public:
    void initialize(const Vec3& startPos);
    void reset(const Vec3& startPos);

    void update(float dt, float moveFwd, float moveRight, bool sprint, bool jumpPressed,
                const std::vector<Station>& stations, const CollisionSystem& collision,
                const MetroTrain& southTrain, const MetroTrain& northTrain, bool freeExplore);

    void lookDelta(float dx, float dy);
    void switchActiveAvatar();
    void toggleSitOnTrain();
    void boardTrain(const MetroTrain& train, int trainSlot);
    void alightTrain(const MetroTrain& train);
    void teleportTo(const Vec3& pos, float yawDeg);

    PassengerAvatar& getAvatar(int idx) { return avatars_[static_cast<size_t>(idx)]; }
    const PassengerAvatar& getAvatar(int idx) const { return avatars_[static_cast<size_t>(idx)]; }
    PassengerAvatar& getActiveAvatar() { return avatars_[static_cast<size_t>(activeIndex_)]; }
    const PassengerAvatar& getActiveAvatar() const { return avatars_[static_cast<size_t>(activeIndex_)]; }

    int getActiveIndex() const { return activeIndex_; }
    Vec3 getPosition() const { return getActiveAvatar().getPosition(); }
    float getYaw() const { return yaw_; }
    float getPitch() const { return pitch_; }
    bool isOnTrain() const { return boardedTrainSlot_ >= 0; }
    int getBoardedTrainSlot() const { return boardedTrainSlot_; } // -1 none, 0 south, 1 north
    bool isSeated() const { return getActiveAvatar().isSeated(); }
    Vec3 getLocalTrainOffset() const { return trainLocalOffset_; }

private:
    std::array<PassengerAvatar, 3> avatars_;
    int activeIndex_ = 0; // 0 = Tushar, 1 = Afia (female), 2 = Bulbul
    float yaw_ = 28.0f;
    float pitch_ = -6.0f;
    float velY_ = 0.0f;
    bool grounded_ = true;

    int boardedTrainSlot_ = -1;
    Vec3 trainLocalOffset_{0.0f, 0.0f, 0.0f};
};
