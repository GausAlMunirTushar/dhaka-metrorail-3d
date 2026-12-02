#pragma once

#include <string>

#include "utils/DataLoader.h"

class Station;

// Builds shared modular display lists for Dhaka MRT Line-6 3-level stations so all
// 16 operational stations share geometry cleanly and render at high FPS.
class StationBuilder {
public:
    ~StationBuilder();

    void initialize();
    void shutdown();

    void renderStation(const Station& station, bool detailed, bool showInnerSigns, float nightFactor,
                       const std::string& southEta, const std::string& northEta) const;

private:
    void buildExteriorList();
    void buildInteriorList();
    void renderDynamicElements(const Station& station, bool showInnerSigns, float nightFactor,
                               const std::string& southEta, const std::string& northEta) const;
    void renderEscalatorSteps(float xCenter, float z0, float y0, float z1, float y1,
                              float width, float phase) const;

    unsigned int exteriorList_ = 0;
    unsigned int interiorList_ = 0;
};
