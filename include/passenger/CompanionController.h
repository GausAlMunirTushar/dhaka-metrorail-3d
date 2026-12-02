#pragma once

#include <deque>

#include "utils/MathUtils.h"

class MetroTrain;
class PlayerController;

// Keeps the two companion team-member avatars smoothly following the active player
// along a breadcrumb path through station entry, AFC gates, escalators, and onto the train.
class CompanionController {
public:
    void reset(const Vec3& playerPos);
    void update(float dt, PlayerController& player, const MetroTrain& southTrain, const MetroTrain& northTrain);

private:
    std::deque<Vec3> trail_;
};
