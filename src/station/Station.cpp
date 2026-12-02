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
    return {-15.4f, Config::GROUND_Y, data_.z - 27.2f};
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

    const float ax = std::fabs(x);

    // 1. Street <-> Concourse Escalator/Stairs (West & East sidewalk bay: |x| in [13.2, 17.8], lz in [-24.6, -7.4])
    if (ax >= 13.2f && ax <= 17.8f && lz >= -24.6f && lz <= -7.4f && currentY < Config::CONCOURSE_Y + 2.0f) {
        const float t = MathUtils::clamp((lz - (-24.0f)) / 16.0f, 0.0f, 1.0f);
        outY = MathUtils::lerp(Config::GROUND_Y, Config::CONCOURSE_Y, t);
        return true;
    }

    // 2. Concourse <-> Platform Escalator/Stairs (Paid zone: |x| in [5.0, 9.2], lz in [3.4, 20.6])
    // Takes strict priority over CONCOURSE_Y / PLATFORM_Y when at or above concourse level!
    if (ax >= 5.0f && ax <= 9.2f && lz >= 3.4f && lz <= 20.6f && currentY >= Config::CONCOURSE_Y - 1.5f) {
        const float t = MathUtils::clamp((lz - 4.0f) / 16.0f, 0.0f, 1.0f);
        outY = MathUtils::lerp(Config::CONCOURSE_Y, Config::PLATFORM_Y, t);
        return true;
    }

    // 3. Elevated Side Platforms (Y = 12.25)
    if (currentY >= Config::PLATFORM_Y - 2.2f &&
        ax >= Config::PLATFORM_INNER_X - 0.1f && ax <= Config::PLATFORM_OUTER_X &&
        std::fabs(lz) <= Config::PLATFORM_HALF_LEN) {
        outY = Config::PLATFORM_Y;
        return true;
    }

    // 4. Concourse Floor (Y = 5.5)
    if (currentY >= Config::CONCOURSE_Y - 1.8f && currentY < Config::PLATFORM_Y - 1.8f &&
        ax <= Config::CONCOURSE_HALF_X && std::fabs(lz) <= Config::CONCOURSE_HALF_Z) {
        outY = Config::CONCOURSE_Y;
        return true;
    }

    // 5. Dhaka Street / Sidewalk Level (Y = 0.0)
    outY = Config::GROUND_Y;
    return true;
}
