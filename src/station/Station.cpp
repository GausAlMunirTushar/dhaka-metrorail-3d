#include "station/Station.h"

#include <cmath>
#include <vector>

#include "core/Config.h"
#include "station/StationBuilder.h"

void Station::initialize(int index, const StationData& data) {
    index_ = index;
    data_ = data;
    entryGate_.initialize(getEntryGatePosition(), GateDirection::ENTRY);
    exitGate_.initialize(getExitGatePosition(), GateDirection::EXIT);
    southPsdOpen_ = 0.0f;
    northPsdOpen_ = 0.0f;
    escalatorPhase_ = 0.0f;
}

void Station::update(float dt, float southboundDoorOpen, float northboundDoorOpen) {
    entryGate_.update(dt);
    exitGate_.update(dt);
    southPsdOpen_ = southboundDoorOpen;
    northPsdOpen_ = northboundDoorOpen;
    escalatorPhase_ += dt * 0.9f;
    if (escalatorPhase_ >= 1.0f) escalatorPhase_ -= 1.0f;
}

void Station::render(const StationBuilder& builder, bool detailed, float nightFactor,
                     const std::string& southTrainEta, const std::string& northTrainEta) const {
    builder.renderStation(*this, detailed, nightFactor, southTrainEta, northTrainEta);
}

Vec3 Station::getTvmPosition() const {
    return {-6.5f, Config::CONCOURSE_Y, data_.z - 13.5f};
}

Vec3 Station::getTicketCounterPosition() const {
    return {-9.8f, Config::CONCOURSE_Y, data_.z - 13.5f};
}

Vec3 Station::getCustomerServicePosition() const {
    return {7.8f, Config::CONCOURSE_Y, data_.z - 13.5f};
}

Vec3 Station::getEntryGatePosition() const {
    return {-2.6f, Config::CONCOURSE_Y, data_.z + Config::AFC_LINE_Z_OFFSET};
}

Vec3 Station::getExitGatePosition() const {
    return {2.6f, Config::CONCOURSE_Y, data_.z + Config::AFC_LINE_Z_OFFSET};
}

Vec3 Station::getStreetSpawnPosition() const {
    return {-17.4f, Config::GROUND_Y, data_.z - 28.5f};
}

Vec3 Station::getSouthPlatformPosition() const {
    return {-6.4f, Config::PLATFORM_Y, data_.z + 24.0f};
}

Vec3 Station::getNorthPlatformPosition() const {
    return {6.4f, Config::PLATFORM_Y, data_.z + 24.0f};
}

bool Station::isInsideConcourseFootprint(float x, float z) const {
    const float lz = z - data_.z;
    return std::fabs(x) <= Config::CONCOURSE_HALF_X && std::fabs(lz) <= Config::CONCOURSE_HALF_Z;
}

bool Station::isInsideStationRange(float z) const {
    return std::fabs(z - data_.z) <= Config::PLATFORM_HALF_LEN + 6.0f;
}

bool Station::sampleFloorY(float x, float z, float currentY, float& outY) const {
    const float lz = z - data_.z;
    if (std::fabs(lz) > Config::PLATFORM_HALF_LEN + 4.0f) return false;

    float bestY = Config::GROUND_Y;
    float bestDiff = std::fabs(currentY - Config::GROUND_Y);
    bool found = false;

    auto consider = [&](float y, float maxReach) {
        const float d = std::fabs(currentY - y);
        if (d <= maxReach && (!found || d < bestDiff)) {
            bestY = y;
            bestDiff = d;
            found = true;
        }
    };

    // Street level everywhere outside buildings
    consider(Config::GROUND_Y, 2.5f);

    // Street <-> Concourse escalators/stairs (West & East: |x| in [11.0, 17.2], lz in [-24.0, -8.0])
    if (std::fabs(x) >= 11.0f && std::fabs(x) <= 17.2f && lz >= -24.5f && lz <= -7.5f) {
        const float t = MathUtils::clamp((lz - (-24.0f)) / 16.0f, 0.0f, 1.0f);
        const float rampY = MathUtils::lerp(Config::GROUND_Y, Config::CONCOURSE_Y, t);
        consider(rampY, 2.6f);
    }

    // Concourse floor (Y = 5.5)
    if (std::fabs(x) <= Config::CONCOURSE_HALF_X && std::fabs(lz) <= Config::CONCOURSE_HALF_Z) {
        consider(Config::CONCOURSE_Y, 2.3f);
    }

    // Concourse <-> Platform escalators/stairs (West & East: |x| in [5.0, 9.2], lz in [4.0, 20.0])
    if (std::fabs(x) >= 5.0f && std::fabs(x) <= 9.2f && lz >= 3.5f && lz <= 20.5f) {
        const float t = MathUtils::clamp((lz - 4.0f) / 16.0f, 0.0f, 1.0f);
        const float rampY = MathUtils::lerp(Config::CONCOURSE_Y, Config::PLATFORM_Y, t);
        consider(rampY, 2.8f);
    }

    // Elevated Side Platforms (Y = 12.25)
    if (std::fabs(x) >= Config::PLATFORM_INNER_X - 0.1f &&
        std::fabs(x) <= Config::PLATFORM_OUTER_X &&
        std::fabs(lz) <= Config::PLATFORM_HALF_LEN) {
        consider(Config::PLATFORM_Y, 2.5f);
    }

    if (found) {
        outY = bestY;
        return true;
    }
    return false;
}
