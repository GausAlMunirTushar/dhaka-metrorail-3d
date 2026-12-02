#pragma once

#include <string>
#include <vector>

#include "utils/DataLoader.h"
#include "utils/MathUtils.h"

enum class RoadVehicleKind {
    BRTC_DOUBLE_DECKER = 0,
    DHAKA_BUS,
    CNG_AUTO,
    CAR,
    SUV,
    MOTORCYCLE,
    RICKSHAW
};

struct RoadVehicle {
    RoadVehicleKind kind = RoadVehicleKind::CAR;
    float x = 0.0f;
    float z = 0.0f;
    float speed = 10.0f; // positive = +Z, negative = -Z
    Color color{0.8f, 0.2f, 0.2f, 1.0f};
};

struct StreetPedestrian {
    float x = 0.0f;
    float z = 0.0f;
    float speed = 1.4f;
    Color shirt{0.2f, 0.4f, 0.6f, 1.0f};
    float phase = 0.0f;
};

// Manages the dense, recognizable Dhaka urban corridor: 17 district chunks (LOD display lists
// with frustum culling), mosques/towers/landmarks, footpaths/shops/billboards, zebra crossings,
// street pedestrians, and dense BRTC double-decker bus / CNG / rickshaw / car traffic.
class CityWorld {
public:
    ~CityWorld();

    void initialize(const std::vector<StationData>& stations);
    void shutdown();
    void update(float dt);
    void render(const Vec3& cameraPos, float nightFactor) const;

private:
    struct CityChunk {
        int index = 0;
        float zCenter = 0.0f;
        std::string district;
        unsigned int staticDayList = 0;
        unsigned int facadeNightList = 0;
        unsigned int lodList = 0;
    };

    void buildChunkLists(CityChunk& chunk, const StationData& st);
    void drawBuilding(float cx, float cz, float w, float h, float d, const Color& tint,
                      bool heritageBrick, bool nightFacade, bool detailed, bool hasBillboard) const;
    void drawMosque(float x, float z) const;
    void drawTree(float x, float z, float scale) const;
    void drawStreetLamp(float x, float z, bool faceRight) const;
    void drawRoadsideStall(float x, float z, const Color& awning) const;
    void drawDistrictLandmark(const StationData& st) const;
    void drawVehicle(const RoadVehicle& v, float nightFactor) const;
    void drawPedestrian(const StreetPedestrian& p) const;

    std::vector<CityChunk> chunks_;
    std::vector<RoadVehicle> vehicles_;
    std::vector<StreetPedestrian> pedestrians_;
};
