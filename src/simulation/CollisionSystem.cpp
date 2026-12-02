#include "simulation/CollisionSystem.h"

#include <cmath>

#include "core/Config.h"
#include "station/Station.h"
#include "train/MetroTrain.h"

Vec3 CollisionSystem::resolveHorizontal(const Vec3& oldPos, const Vec3& newPos,
                                        const std::vector<Station>& stations,
                                        const MetroTrain& southTrain, const MetroTrain& northTrain,
                                        bool freeExplore) const {
    Vec3 p = newPos;
    p.z = MathUtils::clamp(p.z, Config::CORRIDOR_START_Z + 10.0f, Config::CORRIDOR_END_Z - 10.0f);

    // Find active nearby station if any
    const Station* nearSt = nullptr;
    for (const auto& st : stations) {
        if (st.isInsideStationRange(p.z)) {
            nearSt = &st;
            break;
        }
    }

    // 1. Street Level (Y < 0.8) — keep inside sidewalks/road corridor, outside buildings
    if (oldPos.y < 0.8f) {
        p.x = MathUtils::clamp(p.x, -Config::SIDEWALK_OUTER_X + 0.5f, Config::SIDEWALK_OUTER_X - 0.5f);
        return p;
    }

    // 2. Street <-> Concourse Escalator Ramp (0.8 <= Y < 5.0)
    if (oldPos.y < Config::CONCOURSE_Y - 0.5f) {
        const float xMin = Config::STREET_ESC_X - Config::STREET_ESC_HALF_W + 0.25f;
        const float xMax = Config::STREET_ESC_X + Config::STREET_ESC_HALF_W - 0.25f;
        if (oldPos.x < 0.0f) p.x = MathUtils::clamp(p.x, -xMax, -xMin);
        else                 p.x = MathUtils::clamp(p.x,  xMin,  xMax);
        return p;
    }

    // 3. Concourse Level (5.0 <= Y < 7.5) including Side Escalator Landing Balcony!
    if (oldPos.y < Config::CONCOURSE_Y + 2.0f && nearSt) {
        const float lzOld = oldPos.z - nearSt->getZ();
        const float lzNew = p.z - nearSt->getZ();
        const bool inSideLanding = (lzNew >= Config::CONCOURSE_LANDING_Z0 && lzNew <= Config::CONCOURSE_LANDING_Z1);
        const bool steppingDownEsc = (lzNew >= Config::STREET_ESC_Z0 && lzNew <= Config::STREET_ESC_Z1 + 0.5f &&
                                      std::fabs(oldPos.x) >= Config::STREET_ESC_X - Config::STREET_ESC_HALF_W);

        if (steppingDownEsc) {
            const float xMin = Config::STREET_ESC_X - Config::STREET_ESC_HALF_W + 0.25f;
            const float xMax = Config::STREET_ESC_X + Config::STREET_ESC_HALF_W - 0.25f;
            if (oldPos.x < 0.0f) p.x = MathUtils::clamp(p.x, -xMax, -xMin);
            else                 p.x = MathUtils::clamp(p.x,  xMin,  xMax);
            return p;
        }
        const float maxX = inSideLanding ? (Config::STREET_ESC_X + 1.45f) : (Config::CONCOURSE_HALF_X - 0.55f);
        p.x = MathUtils::clamp(p.x, -maxX, maxX);
        p.z = MathUtils::clamp(p.z, nearSt->getZ() - Config::CONCOURSE_HALF_Z + 0.55f,
                               nearSt->getZ() + Config::CONCOURSE_HALF_Z - 0.55f);

        // AFC Barrier Line across lz = AFC_LINE_Z_OFFSET (-2.0)
        const float gateZ = Config::AFC_LINE_Z_OFFSET;
        const bool crossingToPaid = (lzOld <= gateZ && lzNew > gateZ - 0.35f);
        const bool crossingToUnpaid = (lzOld >= gateZ && lzNew < gateZ + 0.35f);

        if (crossingToPaid || crossingToUnpaid) {
            const bool inEntryLane = (p.x >= -3.6f && p.x <= -1.6f);
            const bool inExitLane  = (p.x >=  1.6f && p.x <=  3.6f);
            const bool entryAllowed = inEntryLane && (freeExplore || nearSt->getEntryGate().isOpen());
            const bool exitAllowed  = inExitLane  && (freeExplore || nearSt->getExitGate().isOpen());

            if (crossingToPaid && !entryAllowed) {
                p.z = nearSt->getZ() + gateZ - 0.40f;
            } else if (crossingToUnpaid && !exitAllowed) {
                p.z = nearSt->getZ() + gateZ + 0.40f;
            }
        }
        return p;
    }

    // 4. Concourse <-> Platform Escalator Ramp (7.5 <= Y < 11.6)
    if (oldPos.y < Config::PLATFORM_Y - 0.6f) {
        const float xMin = Config::PLAT_ESC_X - Config::PLAT_ESC_HALF_W + 0.25f;
        const float xMax = Config::PLAT_ESC_X + Config::PLAT_ESC_HALF_W - 0.25f;
        if (oldPos.x < 0.0f) p.x = MathUtils::clamp(p.x, -xMax, -xMin);
        else                 p.x = MathUtils::clamp(p.x,  xMin,  xMax);
        return p;
    }

    // 5. Elevated Platform Level (Y >= 11.6) — protect against falling onto tracks unless train doorway is open!
    if (nearSt) {
        p.z = MathUtils::clamp(p.z, nearSt->getZ() - Config::PLATFORM_HALF_LEN + 1.0f,
                               nearSt->getZ() + Config::PLATFORM_HALF_LEN - 1.0f);
        if (oldPos.x < 0.0f) {
            p.x = std::max(p.x, -Config::PLATFORM_OUTER_X + 0.6f);
            if (!southTrain.isNearOpenDoorway(p)) {
                p.x = std::min(p.x, -Config::PLATFORM_INNER_X - 0.35f);
            }
        } else {
            p.x = std::min(p.x, Config::PLATFORM_OUTER_X - 0.6f);
            if (!northTrain.isNearOpenDoorway(p)) {
                p.x = std::max(p.x, Config::PLATFORM_INNER_X + 0.35f);
            }
        }
    }

    return p;
}
