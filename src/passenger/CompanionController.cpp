#include "passenger/CompanionController.h"

#include <cmath>

#include "core/Config.h"
#include "passenger/PlayerController.h"
#include "train/MetroTrain.h"

void CompanionController::reset(const Vec3& playerPos) {
    trail_.clear();
    for (int i = 0; i < 24; ++i) {
        trail_.push_back(playerPos + Vec3(0.0f, 0.0f, -0.15f * static_cast<float>(i)));
    }
}

void CompanionController::update(float dt, PlayerController& player,
                                 const MetroTrain& southTrain, const MetroTrain& northTrain) {
    const int activeIdx = player.getActiveIndex();
    const Vec3 leaderPos = player.getPosition();

    // If riding onboard the train, place both companions inside the exact same coach right beside the player!
    if (player.isOnTrain()) {
        const MetroTrain& tr = (player.getBoardedTrainSlot() == 0) ? southTrain : northTrain;
        const Vec3 local = player.getLocalTrainOffset();
        const bool playerSeated = player.isSeated();
        int compSlot = 0;

        for (int i = 0; i < 3; ++i) {
            if (i == activeIdx) continue;
            PassengerAvatar& comp = player.getAvatar(i);
            const float zOff = (compSlot == 0) ? -1.15f : 1.15f;
            float xOff = (compSlot == 0) ? -0.82f : 0.82f;
            if (playerSeated) {
                // Sit beside player on the bench looking out at Dhaka city
                const float side = local.x < 0.0f ? -1.0f : 1.0f;
                xOff = side * (Config::COACH_WIDTH * 0.5f - 0.50f);
                comp.setSeated(true);
                comp.setYaw(side < 0.0f ? 90.0f : -90.0f);
            } else {
                comp.setSeated(false);
                comp.setYaw(player.getYaw());
            }

            Vec3 desired(tr.getTrackX() + xOff, Config::TRAIN_FLOOR_Y, tr.getCenterZ() + local.z + zOff);
            tr.clampInsideInterior(desired);
            const Vec3 cur = comp.getPosition();
            const Vec3 next = cur + (desired - cur) * MathUtils::clamp(dt * 8.0f, 0.0f, 1.0f);
            comp.setPosition(next);
            comp.updateAnimation(dt, comp.isSeated() ? 0.0f : (desired - cur).lengthXZ() * 2.5f);
            ++compSlot;
        }
        trail_.clear();
        return;
    }

    // On foot: record breadcrumb trail whenever leader moves >= 0.25 m
    if (trail_.empty() || (leaderPos - trail_.front()).length() > 0.25f) {
        trail_.push_front(leaderPos);
        if (trail_.size() > 64) trail_.pop_back();
    }

    int compSlot = 0;
    for (int i = 0; i < 3; ++i) {
        if (i == activeIdx) continue;
        PassengerAvatar& comp = player.getAvatar(i);
        comp.setSeated(false);

        const size_t targetIdx = static_cast<size_t>(compSlot == 0 ? 5 : 10);
        Vec3 target = trail_.empty()
                          ? (leaderPos + Vec3(compSlot == 0 ? -0.8f : 0.8f, 0.0f, -1.2f))
                          : trail_[std::min(targetIdx, trail_.size() - 1)];

        // Slight side offset so Afia & Bulbul don't overlap each other
        const float sideJitter = (compSlot == 0) ? -0.48f : 0.48f;
        target.x += sideJitter;

        const Vec3 cur = comp.getPosition();
        Vec3 delta = target - cur;
        const float horizDist = delta.lengthXZ();
        Vec3 next = cur;
        float speed = 0.0f;

        if (horizDist > 12.0f) {
            // Re-sync cleanly after teleport or station switch
            next = target;
        } else if (horizDist > 0.35f) {
            const float step = std::min(horizDist, (Config::PLAYER_RUN_SPEED * 0.92f) * dt);
            next.x += (delta.x / horizDist) * step;
            next.z += (delta.z / horizDist) * step;
            next.y += (target.y - cur.y) * MathUtils::clamp(dt * 10.0f, 0.0f, 1.0f);
            speed = dt > 1e-4f ? step / dt : 0.0f;
            comp.setYaw(MathUtils::toDegrees(std::atan2(delta.x, delta.z)));
        } else {
            next.y += (target.y - cur.y) * MathUtils::clamp(dt * 10.0f, 0.0f, 1.0f);
        }

        comp.setPosition(next);
        comp.updateAnimation(dt, speed);
        ++compSlot;
    }
}
