#pragma once

#include <string>
#include <vector>

#include "utils/DataLoader.h"
#include "utils/MathUtils.h"

enum class TravelDirection {
    SOUTHBOUND = 0, // Uttara North -> Motijheel (+Z, West track X = -2.15)
    NORTHBOUND      // Motijheel -> Uttara North (-Z, East track X = +2.15)
};

inline const char* directionName(TravelDirection dir) {
    return dir == TravelDirection::SOUTHBOUND ? "Uttara North -> Motijheel" : "Motijheel -> Uttara North";
}

// Single source of truth for the MRT Line-6 elevated corridor, 16 operational stations,
// locked Kamalapur extension stub, precast viaduct piers, tracks, and 1500V DC catenary.
class MetroRoute {
public:
    ~MetroRoute();

    void initialize(const LoadedMetroData& data);
    void shutdown();
    void render(const Vec3& cameraPos) const;

    const std::vector<StationData>& getStations() const { return stations_; }
    int getOperationalCount() const { return operationalCount_; }
    const StationData& getStation(int idx) const;
    int findNearestStationIndex(float z) const;
    float getStationZ(int idx) const;
    float getTrackX(TravelDirection dir) const;
    const RouteConfigData& getConfig() const { return cfg_; }

    float getFirstOperationalZ() const;
    float getLastOperationalZ() const;

private:
    void buildDisplayLists();
    void drawViaductSegmentGeometry() const;
    void drawPierGeometry() const;
    void drawCatenaryPortalGeometry() const;
    void renderKamalapurStub() const;

    std::vector<StationData> stations_;
    RouteConfigData cfg_;
    int operationalCount_ = 16;

    unsigned int segmentList_ = 0;
    unsigned int pierList_ = 0;
    unsigned int catenaryList_ = 0;
};
