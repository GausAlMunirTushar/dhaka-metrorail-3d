#include "passenger/PassengerAvatar.h"

#include <cmath>

#include "core/GLHeaders.h"
#include "render/Renderer.h"

void PassengerAvatar::initialize(const AvatarStyle& style, const Vec3& startPos) {
    style_ = style;
    pos_ = startPos;
    yaw_ = 0.0f;
    walkPhase_ = 0.0f;
    walkBlend_ = 0.0f;
    seated_ = false;
}

void PassengerAvatar::updateAnimation(float dt, float moveSpeed) {
    const bool moving = !seated_ && moveSpeed > 0.15f;
    const float targetBlend = moving ? MathUtils::clamp(moveSpeed / 5.0f, 0.25f, 1.0f) : 0.0f;
    walkBlend_ += (targetBlend - walkBlend_) * MathUtils::clamp(dt * 10.0f, 0.0f, 1.0f);
    if (moving) {
        walkPhase_ += dt * (4.8f + moveSpeed * 0.75f);
        if (walkPhase_ > 2.0f * MathUtils::PI) walkPhase_ -= 2.0f * MathUtils::PI;
    }
}

void PassengerAvatar::render(bool showLabel, bool hideHeadForFirstPerson) const {
    const float s = style_.heightScale;
    const float swing = std::sin(walkPhase_) * 28.0f * walkBlend_;
    const float bob = std::fabs(std::sin(walkPhase_)) * 0.045f * walkBlend_;

    glPushMatrix();
    glTranslatef(pos_.x, pos_.y + (seated_ ? -0.26f : bob), pos_.z);
    glRotatef(yaw_, 0.0f, 1.0f, 0.0f);
    glScalef(s, s, s);

    // Legs / Trousers (or Salwar for female avatar)
    const float legHipY = 0.78f;
    for (int side = -1; side <= 1; side += 2) {
        const float fx = static_cast<float>(side) * 0.11f;
        const float legAngle = seated_ ? -82.0f : (side < 0 ? swing : -swing);
        glPushMatrix();
        glTranslatef(fx, legHipY, 0.0f);
        glRotatef(legAngle, 1.0f, 0.0f, 0.0f);
        Renderer::setMaterial(style_.bottomColor, 0.12f, 10.0f);
        Renderer::drawBoxAt(0.0f, -0.36f, 0.0f, 0.15f, 0.72f, 0.16f);
        // Shoes
        Renderer::setMaterial(Color(0.14f, 0.14f, 0.16f, 1.0f), 0.25f, 18.0f);
        Renderer::drawBoxAt(0.0f, -0.74f, 0.04f, 0.16f, 0.10f, 0.24f);
        glPopMatrix();
    }

    // Torso (Male jacket/shirt vs Female longer kamiz tunic + scarf/orna drape)
    Renderer::setMaterial(style_.topColor, 0.18f, 14.0f);
    if (style_.isFemale) {
        // Upper fitted torso + flared kamiz lower tunic
        Renderer::drawBoxAt(0.0f, 1.12f, 0.0f, 0.36f, 0.56f, 0.22f);
        Renderer::drawBoxAt(0.0f, 0.76f, 0.0f, 0.42f, 0.34f, 0.26f);
        // Graceful contrasting scarf/orna draped diagonally across shoulder
        Renderer::setMaterial(style_.accentColor, 0.15f, 12.0f);
        Renderer::drawBoxAt(-0.14f, 1.18f, 0.12f, 0.12f, 0.52f, 0.05f);
        Renderer::drawBoxAt( 0.14f, 1.10f, -0.12f, 0.14f, 0.48f, 0.05f);
        // Stylish shoulder handbag
        Renderer::setMaterial(Color(0.32f, 0.16f, 0.12f, 1.0f), 0.3f, 22.0f);
        Renderer::drawBoxAt(0.24f, 0.88f, -0.02f, 0.10f, 0.28f, 0.24f);
    } else {
        Renderer::drawBoxAt(0.0f, 1.10f, 0.0f, 0.42f, 0.62f, 0.24f);
        // Collar detail
        Renderer::setMaterial(Color(0.92f, 0.92f, 0.92f, 1.0f), 0.1f, 8.0f);
        Renderer::drawBoxAt(0.0f, 1.38f, 0.05f, 0.22f, 0.08f, 0.18f);
        // Backpack
        if (style_.hasBackpack) {
            Renderer::setMaterial(style_.accentColor, 0.18f, 14.0f);
            Renderer::drawBoxAt(0.0f, 1.12f, -0.20f, 0.30f, 0.42f, 0.16f);
        }
    }

    // Articulated Arms
    const float shoulderY = 1.32f;
    for (int side = -1; side <= 1; side += 2) {
        const float ax = static_cast<float>(side) * (style_.isFemale ? 0.24f : 0.27f);
        const float armAngle = seated_ ? -32.0f : (side < 0 ? -swing * 0.8f : swing * 0.8f);
        glPushMatrix();
        glTranslatef(ax, shoulderY, 0.0f);
        glRotatef(armAngle, 1.0f, 0.0f, 0.0f);
        Renderer::setMaterial(style_.topColor, 0.15f, 12.0f);
        Renderer::drawBoxAt(0.0f, -0.18f, 0.0f, 0.12f, 0.34f, 0.12f);
        Renderer::setMaterial(style_.skinColor, 0.15f, 12.0f);
        Renderer::drawBoxAt(0.0f, -0.42f, 0.0f, 0.10f, 0.20f, 0.10f);
        glPopMatrix();
    }

    // Head & Distinct Hairstyle (hidden only on active player in First-Person mode)
    if (!hideHeadForFirstPerson) {
        Renderer::setMaterial(style_.skinColor, 0.18f, 14.0f);
        glPushMatrix();
        glTranslatef(0.0f, 1.56f, 0.0f);
        Renderer::drawSphere(0.145f, 10, 8);

        // Hair silhouette
        Renderer::setMaterial(style_.hairColor, 0.22f, 18.0f);
        if (style_.isFemale) {
            // Top hair crown + flowing back hair length + gentle bun silhouette
            glPushMatrix();
            glTranslatef(0.0f, 0.04f, -0.02f);
            Renderer::drawSphere(0.155f, 10, 8);
            glPopMatrix();
            Renderer::drawBoxAt(0.0f, -0.10f, -0.12f, 0.24f, 0.34f, 0.11f);
            glPushMatrix();
            glTranslatef(0.0f, -0.04f, -0.17f);
            Renderer::drawSphere(0.085f, 8, 6);
            glPopMatrix();
        } else {
            glPushMatrix();
            glTranslatef(0.0f, 0.05f, -0.01f);
            Renderer::drawSphere(0.15f, 10, 8);
            glPopMatrix();
        }
        glPopMatrix();
    }

    glPopMatrix();

    if (showLabel && !hideHeadForFirstPerson) {
        const Color tagCol = style_.isFemale ? Color(1.0f, 0.78f, 0.86f, 1.0f) : Color(0.75f, 0.96f, 1.0f, 1.0f);
        Renderer::drawText3D(pos_ + Vec3(-0.35f, 1.92f * s, 0.0f), style_.name, tagCol, GLUT_BITMAP_HELVETICA_12);
    }
}
