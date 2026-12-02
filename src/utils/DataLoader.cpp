#include "utils/DataLoader.h"

#include <cstdlib>
#include <fstream>
#include <sstream>

std::string DataLoader::readTextFile(const std::string& path) {
    const std::string candidates[] = {path, "../" + path, "../../" + path};
    for (const auto& p : candidates) {
        std::ifstream f(p);
        if (f.is_open()) {
            std::ostringstream ss;
            ss << f.rdbuf();
            return ss.str();
        }
    }
    return {};
}

bool DataLoader::extractString(const std::string& text, const std::string& key, std::string& out) {
    const std::string pattern = "\"" + key + "\"";
    std::size_t pos = text.find(pattern);
    if (pos == std::string::npos) return false;
    pos = text.find(':', pos + pattern.size());
    if (pos == std::string::npos) return false;
    pos = text.find('"', pos + 1);
    if (pos == std::string::npos) return false;
    const std::size_t end = text.find('"', pos + 1);
    if (end == std::string::npos) return false;
    out = text.substr(pos + 1, end - pos - 1);
    return true;
}

bool DataLoader::extractFloat(const std::string& text, const std::string& key, float& out) {
    const std::string pattern = "\"" + key + "\"";
    std::size_t pos = text.find(pattern);
    if (pos == std::string::npos) return false;
    pos = text.find(':', pos + pattern.size());
    if (pos == std::string::npos) return false;
    char* endPtr = nullptr;
    const float val = std::strtof(text.c_str() + pos + 1, &endPtr);
    if (endPtr == text.c_str() + pos + 1) return false;
    out = val;
    return true;
}

bool DataLoader::extractInt(const std::string& text, const std::string& key, int& out) {
    float v = 0.0f;
    if (!extractFloat(text, key, v)) return false;
    out = static_cast<int>(v + (v >= 0.0f ? 0.5f : -0.5f));
    return true;
}

bool DataLoader::extractBool(const std::string& text, const std::string& key, bool& out) {
    const std::string pattern = "\"" + key + "\"";
    std::size_t pos = text.find(pattern);
    if (pos == std::string::npos) return false;
    pos = text.find(':', pos + pattern.size());
    if (pos == std::string::npos) return false;
    while (pos + 1 < text.size() && (text[pos + 1] == ' ' || text[pos + 1] == '\t')) ++pos;
    if (text.compare(pos + 1, 4, "true") == 0) {
        out = true;
        return true;
    }
    if (text.compare(pos + 1, 5, "false") == 0) {
        out = false;
        return true;
    }
    return false;
}

std::vector<StationData> DataLoader::defaultStations() {
    return {
        {1,  "UTN", "Uttara North",           "UTTARA",     "Diabari Lake & Depot Avenue",           0.0f,    true,  {0.10f, 0.56f, 0.34f, 1.0f}},
        {2,  "UTC", "Uttara Center",          "UTTARA",     "Uttara New Sector Blocks",              280.0f,  true,  {0.12f, 0.58f, 0.38f, 1.0f}},
        {3,  "UTS", "Uttara South",           "UTTARA",     "Uttara South Avenue",                   560.0f,  true,  {0.14f, 0.55f, 0.42f, 1.0f}},
        {4,  "PLB", "Pallabi",                "MIRPUR",     "Pallabi Residential Corridor",          840.0f,  true,  {0.08f, 0.52f, 0.46f, 1.0f}},
        {5,  "M11", "Mirpur 11",              "MIRPUR",     "Mirpur 11 Bazaar & Shops",              1120.0f, true,  {0.08f, 0.50f, 0.48f, 1.0f}},
        {6,  "M10", "Mirpur 10",              "MIRPUR_HUB", "Mirpur 10 Roundabout & Commercial Hub", 1400.0f, true,  {0.06f, 0.56f, 0.38f, 1.0f}},
        {7,  "KZP", "Kazipara",               "MIRPUR",     "Begum Rokeya Sarani Commercial Row",    1680.0f, true,  {0.10f, 0.50f, 0.42f, 1.0f}},
        {8,  "SWP", "Shewrapara",             "MIRPUR",     "Shewrapara Dense Apartments",           1960.0f, true,  {0.12f, 0.48f, 0.44f, 1.0f}},
        {9,  "AGR", "Agargaon",               "CIVIC",      "Agargaon Civic & Institutional District",2240.0f,true,  {0.10f, 0.46f, 0.54f, 1.0f}},
        {10, "BJS", "Bijoy Sarani",           "CIVIC",      "Bijoy Sarani Monumental Green Plaza",   2520.0f, true,  {0.14f, 0.48f, 0.52f, 1.0f}},
        {11, "FMG", "Farmgate",               "FARMGATE",   "Farmgate Bustling Transit Hub & Park",  2800.0f, true,  {0.78f, 0.22f, 0.20f, 1.0f}},
        {12, "KWB", "Karwan Bazar",           "COMMERCIAL", "Karwan Bazar Office & Media Towers",    3080.0f, true,  {0.16f, 0.44f, 0.58f, 1.0f}},
        {13, "SHB", "Shahbag",                "CULTURAL",   "Shahbag Cultural Square & Ramna Park",  3360.0f, true,  {0.18f, 0.54f, 0.30f, 1.0f}},
        {14, "DHK", "Dhaka University",       "CULTURAL",   "Dhaka University Heritage Campus & TSC",3640.0f, true,  {0.64f, 0.20f, 0.18f, 1.0f}},
        {15, "SEC", "Bangladesh Secretariat", "GOVERNMENT", "Secretariat Complex & Topkhana Avenue", 3920.0f, true,  {0.16f, 0.42f, 0.46f, 1.0f}},
        {16, "MTJ", "Motijheel",              "BUSINESS",   "Motijheel Financial District & Shapla", 4200.0f, true,  {0.08f, 0.48f, 0.36f, 1.0f}},
        {17, "KMP", "Kamalapur",              "EXTENSION",  "Future Extension (Not Operational)",    4480.0f, false, {0.55f, 0.45f, 0.15f, 1.0f}}
    };
}

LoadedMetroData DataLoader::loadAll(const std::string& dataDir) {
    LoadedMetroData data;

    // 1. stations.json
    const std::string stJson = readTextFile(dataDir + "/stations.json");
    if (!stJson.empty()) {
        extractInt(stJson, "default_start_index", data.defaultStartIndex);
        extractInt(stJson, "default_dest_index", data.defaultDestIndex);

        const std::size_t arrStart = stJson.find("\"stations\"");
        if (arrStart != std::string::npos) {
            std::size_t pos = stJson.find('[', arrStart);
            const std::size_t arrEnd = stJson.find(']', pos);
            while (pos != std::string::npos && pos < arrEnd) {
                const std::size_t objStart = stJson.find('{', pos);
                if (objStart == std::string::npos || objStart > arrEnd) break;
                const std::size_t objEnd = stJson.find('}', objStart);
                if (objEnd == std::string::npos || objEnd > arrEnd) break;
                const std::string obj = stJson.substr(objStart, objEnd - objStart + 1);

                StationData s;
                extractInt(obj, "id", s.id);
                extractString(obj, "code", s.code);
                extractString(obj, "name", s.name);
                extractString(obj, "district", s.district);
                extractString(obj, "landmark", s.landmark);
                extractFloat(obj, "z", s.z);
                extractBool(obj, "operational", s.operational);
                extractFloat(obj, "r", s.accent.r);
                extractFloat(obj, "g", s.accent.g);
                extractFloat(obj, "b", s.accent.b);
                if (!s.name.empty()) data.stations.push_back(s);
                pos = objEnd + 1;
            }
        }
    }
    if (data.stations.size() < 16) {
        data.stations = defaultStations();
    }

    // 2. route_line6.json
    const std::string rtJson = readTextFile(dataDir + "/route_line6.json");
    if (!rtJson.empty()) {
        extractString(rtJson, "corridor_name", data.route.corridorName);
        extractFloat(rtJson, "station_spacing_m", data.route.stationSpacing);
        extractFloat(rtJson, "cruise_speed_mps", data.route.cruiseSpeed);
        extractFloat(rtJson, "station_approach_speed_mps", data.route.approachSpeed);
        extractFloat(rtJson, "acceleration_mps2", data.route.acceleration);
        extractFloat(rtJson, "braking_mps2", data.route.braking);
        extractFloat(rtJson, "dwell_seconds", data.route.dwellSeconds);
        extractFloat(rtJson, "door_cycle_seconds", data.route.doorCycleSeconds);
    }

    // 3. fare_matrix.json
    const std::string frJson = readTextFile(dataDir + "/fare_matrix.json");
    if (!frJson.empty()) {
        extractBool(frJson, "is_demo_fare", data.fare.isDemoFare);
        extractString(frJson, "note", data.fare.note);
        extractString(frJson, "currency", data.fare.currency);
        extractInt(frJson, "minimum_entry_balance", data.fare.minEntryBalance);
        extractInt(frJson, "base_fare", data.fare.baseFare);
        extractInt(frJson, "per_station_step", data.fare.perStationStep);
        extractInt(frJson, "max_demo_fare", data.fare.maxDemoFare);
        extractInt(frJson, "initial_demo_balance", data.fare.initialDemoBalance);
    }

    return data;
}
