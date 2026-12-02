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

void Station::render(const StationBuilder& builder, bool detailed, bool showInnerSigns, float nightFactor,
                     const std::string& southTrainEta, const std::string& northTrainEta) const {
    builder.renderStation(*this, detailed, showInnerSigns, nightFactor, southTrainEta, northTrainEta);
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
    return {-Config::STREET_ESC_X, Config::GROUND_Y, data_.z + Config::STREET_ESC_Z0 - 3.2f};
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

    // 1. Street <-> Concourse Escalator (outer sidewalk bay: Config::STREET_ESC_X +/- 1.8)
    if (ax >= Config::STREET_ESC_X - Config::STREET_ESC_HALF_W - 0.3f &&
        ax <= Config::STREET_ESC_X + Config::STREET_ESC_HALF_W + 0.3f &&
        lz >= Config::STREET_ESC_Z0 - 0.8f && lz <= Config::STREET_ESC_Z1 + 0.8f &&
        currentY < Config::CONCOURSE_Y + 2.0f) {
        const float t = MathUtils::clamp((lz - Config::STREET_ESC_Z0) / (Config::STREET_ESC_Z1 - Config::STREET_ESC_Z0), 0.0f, 1.0f);
        outY = MathUtils::lerp(Config::GROUND_Y, Config::CONCOURSE_Y, t);
        return true;
    }

    // 2. Elevated Concourse Side Landing Balcony (connects street escalator seamlessly into concourse!)
    if (currentY >= Config::CONCOURSE_Y - 1.8f && currentY < Config::PLATFORM_Y - 1.8f &&
        ax >= Config::CONCOURSE_HALF_X - 0.5f && ax <= Config::STREET_ESC_X + 1.9f &&
        lz >= Config::CONCOURSE_LANDING_Z0 && lz <= Config::CONCOURSE_LANDING_Z1) {
        outY = Config::CONCOURSE_Y;
        return true;
    }

    // 3. Concourse <-> Platform Escalator (paid zone: Config::PLAT_ESC_X +/- 1.8)
    if (ax >= Config::PLAT_ESC_X - Config::PLAT_ESC_HALF_W - 0.3f &&
        ax <= Config::PLAT_ESC_X + Config::PLAT_ESC_HALF_W + 0.3f &&
        lz >= Config::PLAT_ESC_Z0 - 0.8f && lz <= Config::PLAT_ESC_Z1 + 0.8f &&
        currentY >= Config::CONCOURSE_Y - 1.5f) {
        const float t = MathUtils::clamp((lz - Config::PLAT_ESC_Z0) / (Config::PLAT_ESC_Z1 - Config::PLAT_ESC_Z0), 0.0f, 1.0f);
        outY = MathUtils::lerp(Config::CONCOURSE_Y, Config::PLATFORM_Y, t);
        return true;
    }

    // 4. Elevated Side Platforms (Y = 12.25)
    if (currentY >= Config::PLATFORM_Y - 2.2f &&
        ax >= Config::PLATFORM_INNER_X - 0.1f && ax <= Config::PLATFORM_OUTER_X &&
        std::fabs(lz) <= Config::PLATFORM_HALF_LEN) {
        outY = Config::PLATFORM_Y;
        return true;
    }

    // 5. Concourse Main Floor (Y = 5.5)
    if (currentY >= Config::CONCOURSE_Y - 1.8f && currentY < Config::PLATFORM_Y - 1.8f &&
        ax <= Config::CONCOURSE_HALF_X && std::fabs(lz) <= Config::CONCOURSE_HALF_Z) {
        outY = Config::CONCOURSE_Y;
        return true;
    }

    // 6. Dhaka Street / Sidewalk Level (Y = 0.0)
    outY = Config::GROUND_Y;
    return true;
}
