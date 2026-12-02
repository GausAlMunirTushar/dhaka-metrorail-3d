#pragma once

#include <vector>

#include "ticketing/AFCGate.h"
#include "utils/DataLoader.h"
#include "utils/MathUtils.h"

class StationBuilder;

// Represents one modular 3-level elevated MRT Line-6 station (Street -> Concourse -> Platform).
class Station {
public:
    void initialize(int index, const StationData& data);
    void update(float dt, float southboundDoorOpen, float northboundDoorOpen);
    void render(const StationBuilder& builder, bool detailed, bool showInnerSigns, float nightFactor,
                const std::string& southTrainEta, const std::string& northTrainEta) const;

    int getIndex() const { return index_; }
    const StationData& getData() const { return data_; }
    float getZ() const { return data_.z; }

    // Interactive anchor positions in world space
    Vec3 getTvmPosition() const;
    Vec3 getTicketCounterPosition() const;
    Vec3 getCustomerServicePosition() const;
    Vec3 getEntryGatePosition() const;
    Vec3 getExitGatePosition() const;
    Vec3 getStreetSpawnPosition() const;
    Vec3 getSouthPlatformPosition() const;
    Vec3 getNorthPlatformPosition() const;

    // Elevation query for seamless walking on street, escalators, concourse, and platforms
    bool sampleFloorY(float x, float z, float currentY, float& outY) const;
    bool isInsideConcourseFootprint(float x, float z) const;
    bool isInsideStationRange(float z) const;

    AFCGate& getEntryGate() { return entryGate_; }
    AFCGate& getExitGate() { return exitGate_; }
    const AFCGate& getEntryGate() const { return entryGate_; }
    const AFCGate& getExitGate() const { return exitGate_; }

    float getSouthPsdOpen() const { return southPsdOpen_; }
    float getNorthPsdOpen() const { return northPsdOpen_; }

private:
    int index_ = 0;
    StationData data_;
    AFCGate entryGate_;
    AFCGate exitGate_;
    float southPsdOpen_ = 0.0f;
    float northPsdOpen_ = 0.0f;
    float escalatorPhase_ = 0.0f;
};
