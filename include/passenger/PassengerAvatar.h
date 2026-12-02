#pragma once

#include <string>

#include "utils/MathUtils.h"

struct AvatarStyle {
    std::string name;
    bool isFemale = false;
    Color topColor{0.10f, 0.45f, 0.62f, 1.0f};
    Color bottomColor{0.18f, 0.22f, 0.28f, 1.0f};
    Color accentColor{0.85f, 0.85f, 0.85f, 1.0f}; // backpack or orna/scarf
    Color hairColor{0.10f, 0.08f, 0.08f, 1.0f};
    Color skinColor{0.78f, 0.60f, 0.47f, 1.0f};
    bool hasBackpack = true;
    float heightScale = 1.0f;
};

// Articulated low-poly passenger character representing one of the three team members
// (Tushar, Afia [female], Bulbul) with walking limb animation and seated coach posture.
class PassengerAvatar {
public:
    void initialize(const AvatarStyle& style, const Vec3& startPos);
    void updateAnimation(float dt, float moveSpeed);
    void render(bool showLabel, bool hideHeadForFirstPerson = false) const;

    void setPosition(const Vec3& p) { pos_ = p; }
    void setYaw(float deg) { yaw_ = deg; }
    void setSeated(bool s) { seated_ = s; }

    Vec3 getPosition() const { return pos_; }
    float getYaw() const { return yaw_; }
    bool isSeated() const { return seated_; }
    const AvatarStyle& getStyle() const { return style_; }
    const std::string& getName() const { return style_.name; }

private:
    AvatarStyle style_;
    Vec3 pos_;
    float yaw_ = 0.0f;
    float walkPhase_ = 0.0f;
    float walkBlend_ = 0.0f;
    bool seated_ = false;
};
