#pragma once

#include <string>

#include "route/MetroRoute.h"
#include "train/MetroTrain.h"

// PRD Section 11 exact train operational state machine.
enum class MetroTrainState {
    APPROACHING = 0,
    BRAKING,
    STOPPED,
    DOORS_OPEN,
    DWELL,
    DOORS_CLOSING,
    DEPARTING,
    CRUISING
};

const char* metroTrainStateName(MetroTrainState s);

// Drives a 6-car MetroTrain along all 16 operational stations with smooth
// acceleration, braking, exact platform door alignment, dwell, and turn-around.
class TrainController {
public:
    void initialize(MetroTrain* train, const MetroRoute* route, TravelDirection dir, int startStationIndex,
                    float offsetBehindMeters);
    void update(float dt);
    void reset(int startStationIndex, float offsetBehindMeters);

    // Convenience helper (T key): skip waiting/dwell or bring approaching train closer
    void advanceNow();

    MetroTrainState getState() const { return state_; }
    int getTargetStationIndex() const { return targetStation_; }
    int getCurrentStationIndex() const { return currentStation_; }
    float getDwellRemaining() const { return state_ == MetroTrainState::DWELL ? dwellRemaining_ : 0.0f; }
    bool areDoorsOpenAt(int stationIdx) const;
    float getDoorOpenAt(int stationIdx) const;
    std::string formatEtaForStation(int stationIdx) const;
    std::string getNextStationName() const;
    bool consumeDoorChimeEvent();
    bool consumeArrivalChimeEvent();
    bool consumeDepartureEvent();

private:
    void advanceTargetStation();
    float distanceToTarget() const;

    MetroTrain* train_ = nullptr;
    const MetroRoute* route_ = nullptr;
    TravelDirection dir_ = TravelDirection::SOUTHBOUND;
    MetroTrainState state_ = MetroTrainState::APPROACHING;

    int currentStation_ = 0;
    int targetStation_ = 0;
    float stateTimer_ = 0.0f;
    float dwellRemaining_ = 0.0f;
    bool doorChimeEvent_ = false;
    bool arrivalChimeEvent_ = false;
    bool departureEvent_ = false;
};
