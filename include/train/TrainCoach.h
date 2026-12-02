#pragma once

#include <string>

#include "utils/MathUtils.h"

// Shared modular Dhaka MRT Line-6 coach geometry (instantiated 6 times per train).
// Features authentic stainless-steel white/green/red livery, open panoramic windows
// for live city views from inside, walkable interior with seats/poles/ceiling LEDs,
// roof HVAC + pantograph, bogies with rotating wheels, and animated sliding doors.
class TrainCoach {
public:
    ~TrainCoach();

    void initialize();
    void shutdown();

    void renderCoach(int carIndex, bool isFrontCab, bool isRearCab, bool hasPantograph,
                     float leftDoorOpen, float rightDoorOpen, float wheelAngleDeg,
                     float nightFactor, bool showInteriorText,
                     const std::string& destinationLabel,
                     const std::string& nextStationLabel) const;

private:
    void buildSharedBodyList();
    void drawCabEnd(float zSign, bool isHeadlight, float nightFactor) const;
    void drawSlidingDoors(float xSide, float openAmt) const;
    void drawBogie(float zOffset, float wheelAngleDeg) const;
    void drawPantograph() const;
    void drawNpcSilhouettes(int carIndex) const;

    unsigned int bodyList_ = 0;
};
