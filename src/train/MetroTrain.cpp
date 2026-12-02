#include "train/MetroTrain.h"

#include <cmath>

#include "core/Config.h"
#include "core/GLHeaders.h"
#include "render/Renderer.h"

void MetroTrain::initialize(TravelDirection direction, float initialCenterZ) {
    coachModel_.initialize();
    dir_ = direction;
    centerZ_ = initialCenterZ;
    speed_ = 0.0f;
    doorOpen_ = 0.0f;
    wheelAngleDeg_ = 0.0f;
    braking_ = false;
}

void MetroTrain::shutdown() { coachModel_.shutdown(); }

void MetroTrain::update(float dt) {
    const float dist = speed_ * dt;
    centerZ_ += getDirectionSign() * dist;
    wheelAngleDeg_ += MathUtils::toDegrees(dist / Config::WHEEL_RADIUS);
    if (wheelAngleDeg_ > 36000.0f) wheelAngleDeg_ -= 36000.0f;
}

bool MetroTrain::isNearOpenDoorway(const Vec3& pos) const {
    if (doorOpen_ < 0.55f) return false;
    if (std::fabs(pos.y - Config::PLATFORM_Y) > 1.8f) return false;
    const float tx = getTrackX();
    if (std::fabs(pos.x - tx) > 3.2f) return false;

    const float localZ = pos.z - centerZ_;
    const float step = Config::COACH_LENGTH + Config::COUPLER_GAP;
    for (int c = 0; c < Config::NUM_COACHES; ++c) {
        const float carCenter = (static_cast<float>(c) - 2.5f) * step;
        if (std::fabs(localZ - (carCenter - 2.6f)) < 1.35f ||
            std::fabs(localZ - (carCenter + 2.6f)) < 1.35f) {
            return true;
        }
    }
    return false;
}

void MetroTrain::clampInsideInterior(Vec3& pos) const {
    const float tx = getTrackX();
    const float halfW = Config::COACH_WIDTH * 0.5f - 0.62f;
    const float halfL = Config::TRAIN_TOTAL_LENGTH * 0.5f - 1.5f;
    pos.x = MathUtils::clamp(pos.x, tx - halfW, tx + halfW);
    pos.z = MathUtils::clamp(pos.z, centerZ_ - halfL, centerZ_ + halfL);
    pos.y = Config::TRAIN_FLOOR_Y;
}

void MetroTrain::render(const Vec3& cameraPos, float nightFactor, const std::string& nextStationName) const {
    if (std::fabs(centerZ_ - cameraPos.z) > Config::CHUNK_VISIBLE_RADIUS) return;
    const float tx = getTrackX();
    const float halfL = Config::TRAIN_TOTAL_LENGTH * 0.5f + 4.0f;
    if (!Renderer::boxInFrustum(tx - 3.0f, Config::VIADUCT_DECK_Y, centerZ_ - halfL,
                                tx + 3.0f, Config::CATENARY_WIRE_Y + 2.0f, centerZ_ + halfL)) {
        return;
    }

    const bool south = (dir_ == TravelDirection::SOUTHBOUND);
    const std::string destLabel = south ? "MOTIJHEEL" : "UTTARA NORTH";
    const float step = Config::COACH_LENGTH + Config::COUPLER_GAP;

    glPushMatrix();
    glTranslatef(tx, Config::TRAIN_FLOOR_Y, centerZ_);
    if (!south) glRotatef(180.0f, 0.0f, 1.0f, 0.0f);

    // Note: in local train space, +Z is forward (front cab = car 5, rear cab = car 0)
    // Southbound opens West (-X) doors; Northbound (rotated 180 deg) opens East (+X world = -X local)!
    const float platformSideDoorOpen = doorOpen_;
    const float otherSideDoorOpen = 0.0f;

    const bool showInnerText = (cameraPos - getCenterPosition()).length() < 28.0f;
    for (int c = 0; c < Config::NUM_COACHES; ++c) {
        const float zCar = (static_cast<float>(c) - 2.5f) * step;
        const bool isFront = (c == Config::NUM_COACHES - 1);
        const bool isRear = (c == 0);
        const bool hasPanto = (c == 1 || c == 4);
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, zCar);
        coachModel_.renderCoach(c, isFront, isRear, hasPanto,
                                platformSideDoorOpen, otherSideDoorOpen,
                                wheelAngleDeg_, nightFactor, showInnerText, destLabel, nextStationName);
        glPopMatrix();
    }

    glPopMatrix();
}
