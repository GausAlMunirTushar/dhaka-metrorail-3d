#include "train/TrainController.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "core/Config.h"

const char* metroTrainStateName(MetroTrainState s) {
    switch (s) {
        case MetroTrainState::APPROACHING:   return "APPROACHING";
        case MetroTrainState::BRAKING:       return "BRAKING";
        case MetroTrainState::STOPPED:       return "STOPPED";
        case MetroTrainState::DOORS_OPEN:    return "DOORS_OPEN";
        case MetroTrainState::DWELL:         return "DWELL";
        case MetroTrainState::DOORS_CLOSING: return "DOORS_CLOSING";
        case MetroTrainState::DEPARTING:     return "DEPARTING";
        case MetroTrainState::CRUISING:      return "CRUISING";
    }
    return "?";
}

void TrainController::initialize(MetroTrain* train, const MetroRoute* route, TravelDirection dir,
                                 int startStationIndex, float offsetBehindMeters) {
    train_ = train;
    route_ = route;
    dir_ = dir;
    reset(startStationIndex, offsetBehindMeters);
}

void TrainController::reset(int startStationIndex, float offsetBehindMeters) {
    if (!train_ || !route_) return;
    const int opCount = route_->getOperationalCount();
    targetStation_ = MathUtils::clamp(startStationIndex, 0, opCount - 1);
    currentStation_ = targetStation_;

    const float stZ = route_->getStationZ(targetStation_);
    const float sign = (dir_ == TravelDirection::SOUTHBOUND) ? 1.0f : -1.0f;
    const float startZ = stZ - sign * offsetBehindMeters;

    train_->setDirection(dir_);
    train_->setCenterZ(startZ);
    train_->setSpeed(offsetBehindMeters > 20.0f ? Config::TRAIN_APPROACH_SPEED : 0.0f);
    train_->setDoorOpen(0.0f);
    train_->setBraking(false);

    state_ = offsetBehindMeters > 5.0f ? MetroTrainState::APPROACHING : MetroTrainState::DWELL;
    stateTimer_ = 0.0f;
    dwellRemaining_ = route_->getConfig().dwellSeconds;
    doorChimeEvent_ = false;
    arrivalChimeEvent_ = false;
    departureEvent_ = false;
}

float TrainController::distanceToTarget() const {
    if (!train_ || !route_) return 0.0f;
    const float targetZ = route_->getStationZ(targetStation_);
    const float sign = (dir_ == TravelDirection::SOUTHBOUND) ? 1.0f : -1.0f;
    return (targetZ - train_->getCenterZ()) * sign;
}

void TrainController::advanceTargetStation() {
    const int opCount = route_->getOperationalCount();
    if (dir_ == TravelDirection::SOUTHBOUND) {
        if (targetStation_ + 1 < opCount) {
            ++targetStation_;
        } else {
            // Smooth terminal reversal at Motijheel -> return toward Uttara North (never teleports boarded players!)
            dir_ = TravelDirection::NORTHBOUND;
            train_->setDirection(dir_);
            targetStation_ = std::max(0, opCount - 2);
        }
    } else {
        if (targetStation_ - 1 >= 0) {
            --targetStation_;
        } else {
            // Smooth terminal reversal at Uttara North -> return toward Motijheel
            dir_ = TravelDirection::SOUTHBOUND;
            train_->setDirection(dir_);
            targetStation_ = std::min(opCount - 1, 1);
        }
    }
}

void TrainController::advanceNow() {
    if (!train_ || !route_) return;
    if (state_ == MetroTrainState::DWELL) {
        dwellRemaining_ = 0.1f;
    } else if (state_ == MetroTrainState::CRUISING || state_ == MetroTrainState::APPROACHING) {
        const float dist = distanceToTarget();
        if (dist > 65.0f) {
            const float sign = (dir_ == TravelDirection::SOUTHBOUND) ? 1.0f : -1.0f;
            train_->setCenterZ(route_->getStationZ(targetStation_) - sign * 58.0f);
            train_->setSpeed(Config::TRAIN_APPROACH_SPEED);
            state_ = MetroTrainState::APPROACHING;
        }
    }
}

void TrainController::update(float dt) {
    if (!train_ || !route_) return;
    const RouteConfigData& cfg = route_->getConfig();
    float v = train_->getSpeed();
    const float dist = distanceToTarget();
    const float brakeDist = (v * v) / (2.0f * cfg.braking);

    switch (state_) {
        case MetroTrainState::CRUISING:
            train_->setBraking(false);
            v = std::min(cfg.cruiseSpeed, v + cfg.acceleration * dt);
            train_->setSpeed(v);
            train_->update(dt);
            if (distanceToTarget() <= brakeDist + 45.0f) {
                state_ = MetroTrainState::APPROACHING;
            }
            break;

        case MetroTrainState::APPROACHING: {
            const float desiredV = std::min(cfg.cruiseSpeed,
                                            std::sqrt(std::max(0.0f, 2.0f * cfg.braking * 0.85f * std::max(0.0f, dist))));
            if (v > desiredV + 0.3f) {
                train_->setBraking(true);
                v = std::max(0.0f, v - cfg.braking * dt);
                state_ = MetroTrainState::BRAKING;
            } else {
                train_->setBraking(false);
                v = std::min(cfg.approachSpeed, v + cfg.acceleration * dt);
            }
            train_->setSpeed(v);
            train_->update(dt);
            if (distanceToTarget() <= brakeDist + 6.0f) {
                state_ = MetroTrainState::BRAKING;
            }
            break;
        }

        case MetroTrainState::BRAKING: {
            train_->setBraking(true);
            const float rem = distanceToTarget();
            if (rem <= 0.15f) {
                train_->setCenterZ(route_->getStationZ(targetStation_));
                train_->setSpeed(0.0f);
                train_->setBraking(false);
                currentStation_ = targetStation_;
                state_ = MetroTrainState::STOPPED;
                stateTimer_ = 0.0f;
                arrivalChimeEvent_ = true;
            } else {
                // Smooth deceleration right onto the exact platform door alignment marker
                const float reqDecel = (v * v) / (2.0f * std::max(rem, 0.25f));
                const float decel = MathUtils::clamp(reqDecel, cfg.braking * 0.55f, cfg.braking * 1.65f);
                v = std::max(0.6f, v - decel * dt);
                train_->setSpeed(v);
                train_->update(dt);
                if (distanceToTarget() <= 0.12f) {
                    train_->setCenterZ(route_->getStationZ(targetStation_));
                    train_->setSpeed(0.0f);
                    train_->setBraking(false);
                    currentStation_ = targetStation_;
                    state_ = MetroTrainState::STOPPED;
                    stateTimer_ = 0.0f;
                    arrivalChimeEvent_ = true;
                }
            }
            break;
        }

        case MetroTrainState::STOPPED:
            stateTimer_ += dt;
            if (stateTimer_ >= 0.7f) {
                state_ = MetroTrainState::DOORS_OPEN;
                stateTimer_ = 0.0f;
            }
            break;

        case MetroTrainState::DOORS_OPEN: {
            const float open = std::min(1.0f, train_->getDoorOpen() + dt / std::max(0.4f, cfg.doorCycleSeconds));
            train_->setDoorOpen(open);
            if (open >= 1.0f) {
                state_ = MetroTrainState::DWELL;
                dwellRemaining_ = cfg.dwellSeconds;
            }
            break;
        }

        case MetroTrainState::DWELL:
            dwellRemaining_ = std::max(0.0f, dwellRemaining_ - dt);
            if (dwellRemaining_ <= 0.0f) {
                state_ = MetroTrainState::DOORS_CLOSING;
                doorChimeEvent_ = true;
            }
            break;

        case MetroTrainState::DOORS_CLOSING: {
            const float open = std::max(0.0f, train_->getDoorOpen() - dt / std::max(0.4f, cfg.doorCycleSeconds));
            train_->setDoorOpen(open);
            if (open <= 0.0f) {
                advanceTargetStation();
                state_ = MetroTrainState::DEPARTING;
                stateTimer_ = 0.0f;
                departureEvent_ = true;
            }
            break;
        }

        case MetroTrainState::DEPARTING:
            train_->setBraking(false);
            v = std::min(cfg.cruiseSpeed, v + cfg.acceleration * dt);
            train_->setSpeed(v);
            train_->update(dt);
            stateTimer_ += dt;
            if (v >= cfg.approachSpeed || stateTimer_ > 5.0f) {
                state_ = MetroTrainState::CRUISING;
            }
            break;
    }
}

bool TrainController::areDoorsOpenAt(int stationIdx) const {
    return currentStation_ == stationIdx && train_ && train_->getDoorOpen() > 0.55f &&
           (state_ == MetroTrainState::DOORS_OPEN || state_ == MetroTrainState::DWELL || state_ == MetroTrainState::DOORS_CLOSING);
}

float TrainController::getDoorOpenAt(int stationIdx) const {
    if (currentStation_ == stationIdx && train_ &&
        (state_ == MetroTrainState::DOORS_OPEN || state_ == MetroTrainState::DWELL || state_ == MetroTrainState::DOORS_CLOSING)) {
        return train_->getDoorOpen();
    }
    return 0.0f;
}

std::string TrainController::formatEtaForStation(int stationIdx) const {
    if (!train_ || !route_) return "--";
    if (currentStation_ == stationIdx &&
        (state_ == MetroTrainState::STOPPED || state_ == MetroTrainState::DOORS_OPEN ||
         state_ == MetroTrainState::DWELL || state_ == MetroTrainState::DOORS_CLOSING)) {
        return "BOARDING";
    }
    const float stZ = route_->getStationZ(stationIdx);
    const float sign = (dir_ == TravelDirection::SOUTHBOUND) ? 1.0f : -1.0f;
    float d = (stZ - train_->getCenterZ()) * sign;
    if (d < -10.0f) {
        // Wrap distance around the full corridor loop
        d += static_cast<float>(route_->getOperationalCount()) * Config::STATION_SPACING;
    }
    const float etaSec = std::max(1.0f, d / std::max(10.0f, route_->getConfig().cruiseSpeed * 0.72f));
    char buf[32];
    if (etaSec < 60.0f) std::snprintf(buf, sizeof(buf), "%ds", static_cast<int>(etaSec));
    else std::snprintf(buf, sizeof(buf), "%dm %02ds", static_cast<int>(etaSec) / 60, static_cast<int>(etaSec) % 60);
    return buf;
}

std::string TrainController::getNextStationName() const {
    if (!route_) return "";
    return route_->getStation(targetStation_).name;
}

bool TrainController::consumeDoorChimeEvent() {
    const bool v = doorChimeEvent_;
    doorChimeEvent_ = false;
    return v;
}

bool TrainController::consumeArrivalChimeEvent() {
    const bool v = arrivalChimeEvent_;
    arrivalChimeEvent_ = false;
    return v;
}

bool TrainController::consumeDepartureEvent() {
    const bool v = departureEvent_;
    departureEvent_ = false;
    return v;
}
