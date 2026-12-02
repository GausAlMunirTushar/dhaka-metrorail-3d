#pragma once

#include <vector>

#include "utils/MathUtils.h"

class MetroTrain;
class Station;

// Resolves player collision against Dhaka buildings, station railings, closed AFC gates,
// and elevated platform screen doors (PSDs) so the player never falls off or clips through barriers.
class CollisionSystem {
public:
    Vec3 resolveHorizontal(const Vec3& oldPos, const Vec3& newPos,
                           const std::vector<Station>& stations,
                           const MetroTrain& southTrain, const MetroTrain& northTrain,
                           bool freeExplore) const;
};
