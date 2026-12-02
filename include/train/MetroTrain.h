#pragma once

#include <string>

#include "core/Config.h"
#include "route/MetroRoute.h"
#include "train/TrainCoach.h"
#include "utils/MathUtils.h"

// Six-car Dhaka Metro MRT Line-6 train consist positioned along MetroRoute.
class MetroTrain {
public:
    void initialize(TravelDirection direction, float initialCenterZ);
    void shutdown();
    void update(float dt);
    void render(const Vec3& cameraPos, float nightFactor, const std::string& nextStationName) const;

    void setDirection(TravelDirection dir) { dir_ = dir; }
    void setCenterZ(float z) { centerZ_ = z; }
    void setSpeed(float s) { speed_ = s; }
    void setDoorOpen(float open) { doorOpen_ = MathUtils::clamp(open, 0.0f, 1.0f); }
    void setBraking(bool b) { braking_ = b; }

    TravelDirection getDirection() const { return dir_; }
    float getTrackX() const { return dir_ == TravelDirection::SOUTHBOUND ? Config::SOUTHBOUND_TRACK_X : Config::NORTHBOUND_TRACK_X; }
    float getCenterZ() const { return centerZ_; }
    float getHeadZ() const { return centerZ_ + (dir_ == TravelDirection::SOUTHBOUND ? 1.0f : -1.0f) * (Config::TRAIN_TOTAL_LENGTH * 0.5f); }
    float getSpeed() const { return speed_; }
    float getDoorOpen() const { return doorOpen_; }
    bool isBraking() const { return braking_; }
    float getDirectionSign() const { return dir_ == TravelDirection::SOUTHBOUND ? 1.0f : -1.0f; }

    Vec3 getHeadPosition() const { return {getTrackX(), Config::TRAIN_FLOOR_Y, getHeadZ()}; }
    Vec3 getCenterPosition() const { return {getTrackX(), Config::TRAIN_FLOOR_Y, centerZ_}; }
    Vec3 getForwardDir() const { return {0.0f, 0.0f, getDirectionSign()}; }

    // Checks whether a world-space point is aligned with an open coach doorway on this train
    bool isNearOpenDoorway(const Vec3& pos) const;
    // Interior walkable bounds (in world coordinates)
    void clampInsideInterior(Vec3& pos) const;

private:
    TrainCoach coachModel_;
    TravelDirection dir_ = TravelDirection::SOUTHBOUND;
    float centerZ_ = 0.0f;
    float speed_ = 0.0f;
    float doorOpen_ = 0.0f;
    float wheelAngleDeg_ = 0.0f;
    bool braking_ = false;
};
