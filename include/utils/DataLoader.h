#pragma once

#include <string>
#include <vector>

#include "utils/MathUtils.h"

struct StationData {
    int id = 1;
    std::string code;
    std::string name;
    std::string district;
    std::string landmark;
    float z = 0.0f;
    bool operational = true;
    Color accent{0.08f, 0.54f, 0.36f, 1.0f};
};

struct RouteConfigData {
    std::string corridorName = "Dhaka MRT Line-6 Elevated Viaduct";
    float stationSpacing = 280.0f;
    float cruiseSpeed = 24.0f;
    float approachSpeed = 11.0f;
    float acceleration = 1.85f;
    float braking = 2.25f;
    float dwellSeconds = 10.0f;
    float doorCycleSeconds = 1.5f;
};

struct FareConfigData {
    bool isDemoFare = true;
    std::string note = "Educational demo fare table (not official DMTCL tariff)";
    std::string currency = "BDT (Demo)";
    int minEntryBalance = 20;
    int baseFare = 20;
    int perStationStep = 5;
    int maxDemoFare = 100;
    int initialDemoBalance = 50;
    std::vector<int> topupPresets = {50, 100, 200};
};

struct LoadedMetroData {
    int defaultStartIndex = 0;  // Uttara North
    int defaultDestIndex = 15;  // Motijheel
    std::vector<StationData> stations;
    RouteConfigData route;
    FareConfigData fare;
};

class DataLoader {
public:
    static LoadedMetroData loadAll(const std::string& dataDir = "data");

private:
    static std::string readTextFile(const std::string& path);
    static bool extractString(const std::string& text, const std::string& key, std::string& out);
    static bool extractFloat(const std::string& text, const std::string& key, float& out);
    static bool extractInt(const std::string& text, const std::string& key, int& out);
    static bool extractBool(const std::string& text, const std::string& key, bool& out);
    static std::vector<StationData> defaultStations();
};
