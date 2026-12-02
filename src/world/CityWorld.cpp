#include "world/CityWorld.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "core/GLHeaders.h"
#include "render/Renderer.h"
#include "render/Textures.h"

CityWorld::~CityWorld() { shutdown(); }

void CityWorld::initialize(const std::vector<StationData>& stations) {
    shutdown();
    chunks_.resize(stations.size());
    for (size_t i = 0; i < stations.size(); ++i) {
        chunks_[i].index = static_cast<int>(i);
        chunks_[i].zCenter = stations[i].z;
        chunks_[i].district = stations[i].district;
        buildChunkLists(chunks_[i], stations[i]);
    }

    // Spawn DENSE, lively real-life Dhaka street traffic across all 6 sub-lanes (480 vehicles!)
    // Outer lanes: Rickshaws, Green CNGs, Motorcycles; Middle/Inner lanes: BRTC Double-Deckers, City Buses, Cars, SUVs
    vehicles_.clear();
    const float laneX[6] = {-12.1f, -9.3f, -6.4f, 6.4f, 9.3f, 12.1f};
    const float laneDir[6] = {1.0f, 1.0f, 1.0f, -1.0f, -1.0f, -1.0f};
    const int totalVehicles = 480;
    vehicles_.reserve(static_cast<size_t>(totalVehicles));

    for (int i = 0; i < totalVehicles; ++i) {
        const int lane = i % 6;
        const float h1 = MathUtils::hash01(i, 11, 31);
        const float h2 = MathUtils::hash01(i, 23, 47);
        const float spacing = (Config::CORRIDOR_END_Z - Config::CORRIDOR_START_Z) / static_cast<float>(totalVehicles / 6);

        RoadVehicle v;
        v.x = laneX[lane] + (MathUtils::hash01(i, 3, 7) - 0.5f) * 0.45f;
        // Evenly spread with subtle jitter so vehicles don't pile into one spot
        v.z = Config::CORRIDOR_START_Z + static_cast<float>(i / 6) * spacing + h1 * (spacing * 0.55f);

        if (lane == 0 || lane == 5) {
            // Outer Dhaka slow lane: Colorful Cycle Rickshaws & Green CNGs
            if (h2 < 0.52f) {
                v.kind = RoadVehicleKind::RICKSHAW;
                v.speed = (3.8f + h1 * 1.4f) * laneDir[lane];
                const int rc = i % 4;
                v.color = (rc == 0) ? Color(0.88f, 0.14f, 0.22f, 1.0f)
                        : (rc == 1) ? Color(0.14f, 0.42f, 0.86f, 1.0f)
                        : (rc == 2) ? Color(0.92f, 0.68f, 0.10f, 1.0f)
                                    : Color(0.14f, 0.64f, 0.34f, 1.0f);
            } else if (h2 < 0.84f) {
                v.kind = RoadVehicleKind::CNG_AUTO;
                v.speed = (7.2f + h1 * 2.5f) * laneDir[lane];
                v.color = Color(0.06f, 0.58f, 0.26f, 1.0f); // iconic Dhaka green CNG
            } else {
                v.kind = RoadVehicleKind::MOTORCYCLE;
                v.speed = (10.5f + h1 * 3.5f) * laneDir[lane];
                v.color = (i % 2 == 0) ? Color(0.75f, 0.12f, 0.14f, 1.0f) : Color(0.14f, 0.18f, 0.24f, 1.0f);
            }
        } else if (lane == 1 || lane == 4) {
            // Middle lane: Iconic BRTC Red Double-Decker Buses, City Buses, Green CNGs
            if (h2 < 0.24f) {
                v.kind = RoadVehicleKind::BRTC_DOUBLE_DECKER;
                v.speed = (7.5f + h1 * 2.2f) * laneDir[lane];
                v.color = Color(0.84f, 0.10f, 0.12f, 1.0f); // iconic BRTC crimson red
            } else if (h2 < 0.56f) {
                v.kind = RoadVehicleKind::DHAKA_BUS;
                v.speed = (8.2f + h1 * 2.6f) * laneDir[lane];
                const int pal = i % 4;
                v.color = (pal == 0) ? Color(0.12f, 0.52f, 0.36f, 1.0f)
                        : (pal == 1) ? Color(0.16f, 0.38f, 0.74f, 1.0f)
                        : (pal == 2) ? Color(0.88f, 0.48f, 0.14f, 1.0f)
                                     : Color(0.72f, 0.16f, 0.26f, 1.0f);
            } else {
                v.kind = RoadVehicleKind::CNG_AUTO;
                v.speed = (8.8f + h1 * 2.8f) * laneDir[lane];
                v.color = Color(0.06f, 0.58f, 0.26f, 1.0f);
            }
        } else {
            // Inner fast lane: Sedans, SUVs, Motorcycles
            if (h2 < 0.52f) {
                v.kind = RoadVehicleKind::CAR;
                v.speed = (11.5f + h1 * 4.5f) * laneDir[lane];
                const int cc = i % 5;
                v.color = (cc == 0) ? Color(0.92f, 0.93f, 0.95f, 1.0f)
                        : (cc == 1) ? Color(0.16f, 0.20f, 0.26f, 1.0f)
                        : (cc == 2) ? Color(0.72f, 0.76f, 0.80f, 1.0f)
                        : (cc == 3) ? Color(0.68f, 0.16f, 0.18f, 1.0f)
                                    : Color(0.18f, 0.34f, 0.58f, 1.0f);
            } else if (h2 < 0.80f) {
                v.kind = RoadVehicleKind::SUV;
                v.speed = (11.0f + h1 * 4.0f) * laneDir[lane];
                v.color = (i % 2 == 0) ? Color(0.90f, 0.91f, 0.93f, 1.0f) : Color(0.15f, 0.17f, 0.20f, 1.0f);
            } else {
                v.kind = RoadVehicleKind::MOTORCYCLE;
                v.speed = (13.0f + h1 * 4.0f) * laneDir[lane];
                v.color = Color(0.16f, 0.20f, 0.26f, 1.0f);
            }
        }
        vehicles_.push_back(v);
    }

    // Spawn walking Dhaka footpath pedestrians along both sidewalks
    pedestrians_.clear();
    pedestrians_.reserve(140);
    for (int i = 0; i < 140; ++i) {
        StreetPedestrian p;
        const float side = (i & 1) ? 1.0f : -1.0f;
        p.x = side * (17.2f + MathUtils::hash01(i, 5, 9) * 2.2f);
        p.z = Config::CORRIDOR_START_Z + MathUtils::hash01(i, 13, 29) * (Config::CORRIDOR_END_Z - Config::CORRIDOR_START_Z);
        p.speed = ((i % 3 == 0) ? -1.0f : 1.0f) * (1.2f + MathUtils::hash01(i, 2, 17) * 0.7f);
        p.shirt = Color(0.20f + 0.70f * MathUtils::hash01(i, 1, 41),
                        0.20f + 0.65f * MathUtils::hash01(i, 2, 43),
                        0.22f + 0.65f * MathUtils::hash01(i, 3, 47), 1.0f);
        p.phase = MathUtils::hash01(i, 9, 11) * 6.28f;
        pedestrians_.push_back(p);
    }
}

void CityWorld::shutdown() {
    for (auto& c : chunks_) {
        if (c.staticDayList) { glDeleteLists(c.staticDayList, 1); c.staticDayList = 0; }
        if (c.facadeNightList) { glDeleteLists(c.facadeNightList, 1); c.facadeNightList = 0; }
        if (c.lodList) { glDeleteLists(c.lodList, 1); c.lodList = 0; }
    }
    chunks_.clear();
}

void CityWorld::update(float dt) {
    // Per-lane car-following spacing so fast cars/bikes never phase through slower buses or rickshaws!
    const size_t n = vehicles_.size();
    for (size_t i = 0; i < n; ++i) {
        RoadVehicle& v = vehicles_[i];
        const float dir = v.speed >= 0.0f ? 1.0f : -1.0f;
        const float myHalfLen = (v.kind == RoadVehicleKind::BRTC_DOUBLE_DECKER || v.kind == RoadVehicleKind::DHAKA_BUS) ? 5.2f : 2.4f;
        float effSpeed = v.speed;

        // Check nearest vehicle ahead in the same lane (vehicles are evenly striped across 6 lanes: i % 6)
        const size_t lane = i % 6;
        for (size_t j = lane; j < n; j += 6) {
            if (j == i) continue;
            const float dz = (vehicles_[j].z - v.z) * dir;
            if (dz > 0.0f && dz < 16.0f) {
                const float otherHalfLen = (vehicles_[j].kind == RoadVehicleKind::BRTC_DOUBLE_DECKER ||
                                            vehicles_[j].kind == RoadVehicleKind::DHAKA_BUS) ? 5.2f : 2.4f;
                const float safeGap = myHalfLen + otherHalfLen + 3.2f;
                if (dz < safeGap) {
                    const float slowMag = std::min(std::fabs(effSpeed), std::fabs(vehicles_[j].speed) * 0.85f);
                    effSpeed = dir * (dz < myHalfLen + otherHalfLen + 1.0f ? 0.0f : slowMag);
                }
            }
        }

        v.z += effSpeed * dt;
        if (v.z > Config::CORRIDOR_END_Z) v.z = Config::CORRIDOR_START_Z;
        if (v.z < Config::CORRIDOR_START_Z) v.z = Config::CORRIDOR_END_Z;
    }
    for (auto& p : pedestrians_) {
        p.z += p.speed * dt;
        p.phase += dt * 6.0f;
        if (p.z > Config::CORRIDOR_END_Z) p.z = Config::CORRIDOR_START_Z;
        if (p.z < Config::CORRIDOR_START_Z) p.z = Config::CORRIDOR_END_Z;
    }
}

void CityWorld::drawBuilding(float cx, float cz, float w, float h, float d, const Color& tint,
                             bool heritageBrick, bool nightFacade, bool detailed, bool hasBillboard) const {
    if (nightFacade) {
        Renderer::setMaterial(Color(1.0f, 0.98f, 0.92f, 1.0f), 0.1f, 8.0f, Color(0.65f, 0.58f, 0.44f, 1.0f));
        const float u = std::max(1.0f, w / 7.5f);
        const float v = std::max(1.0f, (h - 3.6f) / 7.0f);
        Renderer::drawTexturedBoxAt(cx, 3.6f + (h - 3.6f) * 0.5f, cz, w + 0.14f, std::max(1.0f, h - 3.6f), d + 0.14f,
                                    TexId::FACADE_NIGHT, u, v);
        Renderer::resetEmissive();
        return;
    }

    if (!detailed) {
        Renderer::setMaterial(tint.scaled(0.86f), 0.1f, 10.0f);
        Renderer::drawBoxAt(cx, h * 0.5f, cz, w, h, d);
        return;
    }

    // Ground-floor Dhaka commercial shopfront podium (0..3.8 m)
    const float podiumH = std::min(3.8f, h * 0.35f);
    if (!heritageBrick && h > 8.0f) {
        Renderer::setMaterial(Color(0.95f, 0.94f, 0.92f, 1.0f), 0.15f, 16.0f);
        Renderer::drawTexturedBoxAt(cx, podiumH * 0.5f, cz, w + 0.38f, podiumH, d + 0.38f,
                                    TexId::SHOPFRONT, std::max(1.0f, w / 5.5f), 1.0f);
    }

    // Main apartment/office tower
    const float towerBase = (!heritageBrick && h > 8.0f) ? podiumH : 0.0f;
    const float towerH = std::max(2.0f, h - towerBase);
    Renderer::setMaterial(tint, 0.22f, 22.0f);
    Renderer::drawTexturedBoxAt(cx, towerBase + towerH * 0.5f, cz, w, towerH, d,
                                heritageBrick ? TexId::BRICK_HERITAGE : TexId::FACADE_DAY,
                                std::max(1.0f, w / 7.5f), std::max(1.0f, towerH / 7.0f));

    // Authentic Dhaka exterior concrete balcony ledges facing the avenue
    if (!heritageBrick && std::fabs(cx) < 42.0f && h > 14.0f) {
        const float faceX = cx + (cx < 0.0f ? w * 0.5f + 0.45f : -w * 0.5f - 0.45f);
        Renderer::setMaterial(tint.scaled(0.88f), 0.12f, 12.0f);
        for (float by = 6.5f; by < h - 2.0f; by += 6.2f) {
            Renderer::drawBoxAt(faceX, by, cz, 0.95f, 1.05f, d * 0.58f);
        }
    }

    // Roof parapet, staircase room, iconic Dhaka rooftop water tank & optional neon billboard
    Renderer::setMaterial(Color(0.68f, 0.70f, 0.72f, 1.0f), 0.15f, 14.0f);
    Renderer::drawBoxAt(cx, h + 0.35f, cz, w + 0.2f, 0.7f, d + 0.2f);
    Renderer::drawBoxAt(cx - w * 0.20f, h + 1.5f, cz - d * 0.18f, w * 0.28f, 2.2f, d * 0.28f);

    // Blue or black Dhaka plastic rooftop water tank
    Renderer::setMaterial((static_cast<int>(std::fabs(cz)) & 1) ? Color(0.08f, 0.32f, 0.64f, 1.0f)
                                                                : Color(0.14f, 0.15f, 0.17f, 1.0f), 0.3f, 22.0f);
    glPushMatrix();
    glTranslatef(cx + w * 0.22f, h + 0.7f, cz + d * 0.15f);
    Renderer::drawCylinder(0.85f, 0.85f, 1.65f, 10);
    glPopMatrix();

    if (hasBillboard) {
        const float bx = cx + (cx < 0.0f ? w * 0.42f : -w * 0.42f);
        const Color bbCol = (static_cast<int>(std::fabs(cz)) % 3 == 0) ? Color(0.08f, 0.58f, 0.36f, 1.0f)
                          : (static_cast<int>(std::fabs(cz)) % 3 == 1) ? Color(0.86f, 0.18f, 0.20f, 1.0f)
                                                                       : Color(0.14f, 0.44f, 0.82f, 1.0f);
        Renderer::setMaterial(bbCol, 0.3f, 24.0f, bbCol.scaled(0.32f));
        Renderer::drawBoxAt(bx, h + 3.4f, cz, 0.45f, 4.2f, std::min(d * 0.85f, 12.0f));
        Renderer::resetEmissive();
    }
}

void CityWorld::drawMosque(float x, float z) const {
    // Classic Dhaka neighborhood mosque with white-and-emerald dome & tall minaret
    Renderer::setMaterial(Color(0.94f, 0.95f, 0.93f, 1.0f), 0.25f, 22.0f);
    Renderer::drawBoxAt(x, 6.0f, z, 14.0f, 12.0f, 14.0f);
    Renderer::setMaterial(Color(0.06f, 0.56f, 0.34f, 1.0f), 0.35f, 28.0f);
    Renderer::drawBoxAt(x, 11.8f, z, 14.4f, 0.8f, 14.4f);
    // Central dome
    glPushMatrix();
    glTranslatef(x, 12.4f, z);
    Renderer::drawSphere(4.2f, 12, 10);
    glPopMatrix();
    // Minaret tower
    Renderer::setMaterial(Color(0.95f, 0.96f, 0.94f, 1.0f), 0.25f, 22.0f);
    glPushMatrix();
    glTranslatef(x + (x < 0 ? 5.8f : -5.8f), 0.0f, z + 5.8f);
    Renderer::drawCylinder(1.1f, 0.85f, 24.0f, 10);
    Renderer::setMaterial(Color(0.06f, 0.56f, 0.34f, 1.0f), 0.35f, 28.0f);
    glTranslatef(0.0f, 24.2f, 0.0f);
    Renderer::drawSphere(1.15f, 10, 8);
    glPopMatrix();
}

void CityWorld::drawTree(float x, float z, float scale) const {
    Renderer::setMaterial(Color(0.42f, 0.28f, 0.18f, 1.0f), 0.05f, 6.0f);
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    Renderer::drawCylinder(0.24f * scale, 0.15f * scale, 2.8f * scale, 8);
    Renderer::setMaterial(Color(0.15f, 0.46f, 0.20f, 1.0f), 0.08f, 10.0f);
    glTranslatef(0.0f, 3.3f * scale, 0.0f);
    Renderer::drawSphere(1.85f * scale, 10, 8);
    glTranslatef(0.75f * scale, -0.35f * scale, 0.55f * scale);
    Renderer::drawSphere(1.25f * scale, 8, 6);
    glPopMatrix();
}

void CityWorld::drawStreetLamp(float x, float z, bool faceRight) const {
    const float dir = faceRight ? 1.0f : -1.0f;
    Renderer::setMaterial(Color(0.36f, 0.40f, 0.44f, 1.0f), 0.45f, 32.0f);
    Renderer::drawBoxAt(x, 3.6f, z, 0.18f, 7.2f, 0.18f);
    Renderer::drawBoxAt(x + dir * 1.1f, 7.1f, z, 2.2f, 0.14f, 0.14f);
    Renderer::setMaterial(Color(1.0f, 0.94f, 0.74f, 1.0f), 0.2f, 16.0f, Color(0.55f, 0.48f, 0.30f, 1.0f));
    Renderer::drawBoxAt(x + dir * 1.95f, 6.95f, z, 0.65f, 0.16f, 0.32f);
    Renderer::resetEmissive();
}

void CityWorld::drawRoadsideStall(float x, float z, const Color& awning) const {
    // Classic Dhaka sidewalk tea-stall / passenger bus shelter
    Renderer::setMaterial(Color(0.76f, 0.74f, 0.70f, 1.0f), 0.15f, 12.0f);
    Renderer::drawBoxAt(x, 1.15f, z, 1.8f, 2.3f, 3.4f);
    Renderer::setMaterial(awning, 0.25f, 18.0f);
    Renderer::drawBoxAt(x, 2.45f, z, 2.4f, 0.25f, 3.9f);
}

void CityWorld::drawDistrictLandmark(const StationData& st) const {
    const float z = st.z;
    if (st.district == "UTTARA") {
        // Diabari Lake water basin on the West side
        Renderer::setMaterial(Color(0.16f, 0.44f, 0.62f, 1.0f), 0.65f, 52.0f);
        Renderer::drawQuadXZ(-180.0f, z - 120.0f, -54.0f, z + 120.0f, 0.08f);
        for (float tz = z - 105.0f; tz <= z + 105.0f; tz += 22.0f) {
            drawTree(-48.0f, tz, 1.35f);
        }
    } else if (st.district == "MIRPUR_HUB") {
        // Mirpur 10 bustling hub: mosque + bright commercial billboards + bus shelters
        drawMosque(-52.0f, z + 64.0f);
        drawRoadsideStall(-19.0f, z - 54.0f, Color(0.08f, 0.56f, 0.36f, 1.0f));
        drawRoadsideStall( 19.0f, z + 54.0f, Color(0.86f, 0.20f, 0.18f, 1.0f));
    } else if (st.district == "CIVIC") {
        Renderer::setMaterial(Color(0.24f, 0.54f, 0.26f, 1.0f), 0.1f, 10.0f);
        Renderer::drawQuadXZ(-95.0f, z - 100.0f, -24.0f, z + 100.0f, 0.06f);
        Renderer::setMaterial(Color(0.92f, 0.93f, 0.94f, 1.0f), 0.3f, 26.0f);
        Renderer::drawBoxAt(-58.0f, 4.5f, z - 45.0f, 26.0f, 9.0f, 38.0f);
        for (float tz = z - 90.0f; tz <= z + 90.0f; tz += 24.0f) {
            drawTree(-26.0f, tz, 1.25f);
        }
    } else if (st.district == "FARMGATE") {
        Renderer::setMaterial(Color(0.20f, 0.50f, 0.22f, 1.0f), 0.1f, 10.0f);
        Renderer::drawQuadXZ(22.0f, z - 110.0f, 88.0f, z - 20.0f, 0.06f);
        for (float tz = z - 96.0f; tz <= z - 32.0f; tz += 18.0f) {
            drawTree(34.0f, tz, 1.3f);
            drawTree(56.0f, tz + 7.0f, 1.2f);
        }
        // Iconic Farmgate pedestrian footover bridge
        Renderer::setMaterial(Color(0.75f, 0.78f, 0.80f, 1.0f), 0.35f, 28.0f);
        Renderer::drawBoxAt(0.0f, 6.2f, z + 82.0f, 36.0f, 0.55f, 3.0f);
        Renderer::drawBoxAt(-17.5f, 3.1f, z + 82.0f, 1.2f, 6.2f, 3.0f);
        Renderer::drawBoxAt( 17.5f, 3.1f, z + 82.0f, 1.2f, 6.2f, 3.0f);
    } else if (st.district == "CULTURAL") {
        // Shahbag / Dhaka University: Ramna greenery + heritage red-brick Curzon-style domed hall
        Renderer::setMaterial(Color(0.18f, 0.48f, 0.20f, 1.0f), 0.08f, 8.0f);
        Renderer::drawQuadXZ(22.0f, z - 125.0f, 145.0f, z + 125.0f, 0.06f);
        for (int t = 0; t < 16; ++t) {
            const float tx = 28.0f + MathUtils::hash01(t, st.id, 3) * 85.0f;
            const float tz = z - 110.0f + MathUtils::hash01(t, st.id, 7) * 220.0f;
            drawTree(tx, tz, 1.25f + MathUtils::hash01(t, 2, 5) * 0.55f);
        }
        drawBuilding(-44.0f, z - 55.0f, 28.0f, 18.0f, 44.0f, Color(0.88f, 0.72f, 0.65f, 1.0f), true, false, true, false);
        Renderer::setMaterial(Color(0.92f, 0.90f, 0.86f, 1.0f), 0.3f, 24.0f);
        glPushMatrix();
        glTranslatef(-44.0f, 18.5f, z - 55.0f);
        Renderer::drawSphere(5.5f, 12, 8);
        glPopMatrix();
    } else if (st.district == "BUSINESS") {
        // Motijheel: Shapla Chattar landmark sculpture & Bangladesh Bank style tall tower
        Renderer::setMaterial(Color(0.16f, 0.48f, 0.24f, 1.0f), 0.1f, 10.0f);
        glPushMatrix();
        glTranslatef(-36.0f, 0.1f, z + 55.0f);
        Renderer::drawCylinder(10.0f, 10.0f, 0.7f, 16);
        Renderer::setMaterial(Color(0.95f, 0.95f, 0.96f, 1.0f), 0.4f, 32.0f, Color(0.18f, 0.20f, 0.22f, 1.0f));
        glTranslatef(0.0f, 3.2f, 0.0f);
        Renderer::drawSphere(3.4f, 12, 10);
        Renderer::resetEmissive();
        glPopMatrix();
    }
}

void CityWorld::buildChunkLists(CityChunk& chunk, const StationData& st) {
    const float z0 = st.z - Config::STATION_SPACING * 0.5f;
    const float z1 = st.z + Config::STATION_SPACING * 0.5f;
    const bool isBusiness = (st.district == "BUSINESS" || st.district == "COMMERCIAL");
    const bool isCultural = (st.district == "CULTURAL");
    const bool isUttara = (st.district == "UTTARA");

    struct BldgSpec {
        float cx, cz, w, h, d;
        Color tint;
        bool heritage;
        bool billboard;
    };
    std::vector<BldgSpec> buildings;
    buildings.reserve(72);

    // Dense 3-row-deep real Dhaka cityscape flanking BOTH sides of the MRT corridor!
    for (int sideIdx = 0; sideIdx < 2; ++sideIdx) {
        const float side = (sideIdx == 0) ? -1.0f : 1.0f;
        for (int row = 0; row < 3; ++row) {
            const float xBase = side * (row == 0 ? 31.0f : (row == 1 ? 66.0f : 108.0f));
            const int count = (row == 2) ? 7 : 10;
            const float zStep = Config::STATION_SPACING / static_cast<float>(count);
            for (int k = 0; k < count; ++k) {
                const float z = z0 + zStep * 0.5f + static_cast<float>(k) * zStep;
                if (isUttara && side < 0.0f && row >= 1) continue;
                if (isCultural && side > 0.0f) continue;
                if (st.district == "FARMGATE" && side > 0.0f && z < st.z - 15.0f) continue;
                if (st.district == "CIVIC" && side < 0.0f && row == 1) continue;

                const float r1 = MathUtils::hash01(st.id * 31 + k, row * 7 + sideIdx, 101);
                const float r2 = MathUtils::hash01(st.id * 17 + k, row * 13 + sideIdx, 202);
                const float r3 = MathUtils::hash01(st.id * 29 + k, row * 5 + sideIdx, 303);

                const float w = (row == 2 ? 18.0f : 14.0f) + r1 * 10.0f;
                const float d = (row == 2 ? 22.0f : 16.0f) + r2 * 9.0f;
                float minH = isBusiness ? 30.0f : (st.district == "FARMGATE" || st.district == "MIRPUR_HUB" ? 20.0f : 13.0f);
                float maxH = isBusiness ? 82.0f : (st.district == "FARMGATE" || st.district == "MIRPUR_HUB" ? 48.0f : 34.0f);
                if (row >= 1) maxH *= 1.12f;
                const float h = minH + r3 * (maxH - minH);

                // Authentic colorful Dhaka urban facades (warm sandstone, cream, terracotta, pale mint, blue office glass)
                Color tint(0.86f, 0.84f, 0.80f, 1.0f);
                if (isBusiness && r2 > 0.40f) tint = Color(0.66f, 0.78f, 0.88f, 1.0f);
                else if (r1 < 0.22f) tint = Color(0.92f, 0.82f, 0.70f, 1.0f);
                else if (r1 < 0.44f) tint = Color(0.82f, 0.87f, 0.84f, 1.0f);
                else if (r1 < 0.66f) tint = Color(0.90f, 0.76f, 0.72f, 1.0f);
                else if (r1 < 0.84f) tint = Color(0.74f, 0.82f, 0.88f, 1.0f);
                else tint = Color(0.88f, 0.85f, 0.72f, 1.0f);

                const bool brick = (isCultural || st.district == "GOVERNMENT") && (r2 < 0.45f);
                const bool bb = (row == 0 && r3 > 0.72f && !brick);
                buildings.push_back({xBase + side * (r2 * 4.0f), z, w, h, d, tint, brick, bb});
            }
        }
    }

    // 1. Detailed Day Chunk List
    chunk.staticDayList = glGenLists(1);
    glNewList(chunk.staticDayList, GL_COMPILE);

    // Real Dhaka paved urban city base ground (dense urban concrete/earth rather than rural lawn!)
    Renderer::setMaterial(Color(0.46f, 0.48f, 0.45f, 1.0f), 0.05f, 6.0f);
    Textures::bind(TexId::CONCRETE);
    Renderer::drawQuadXZ(-650.0f, z0, 650.0f, z1, -0.05f, 0.0f, 0.0f, 45.0f, 16.0f);
    Textures::unbind();

    // Dual-carriageway Dhaka asphalt avenues flanking viaduct median
    Renderer::setMaterial(Color(0.92f, 0.92f, 0.92f, 1.0f), 0.15f, 16.0f);
    Textures::bind(TexId::ASPHALT);
    Renderer::drawQuadXZ(-Config::ROAD_OUTER_X, z0, -Config::ROAD_INNER_X, z1, 0.01f, 0.0f, 0.0f, 1.0f, 18.0f);
    Renderer::drawQuadXZ( Config::ROAD_INNER_X, z0,  Config::ROAD_OUTER_X, z1, 0.01f, 0.0f, 0.0f, 1.0f, 18.0f);
    Textures::unbind();

    // White Zebra Crosswalk stripes near every station entrance
    Renderer::setMaterial(Color(0.94f, 0.94f, 0.92f, 1.0f), 0.1f, 8.0f);
    for (float xz = -14.8f; xz <= -5.4f; xz += 1.5f) {
        Renderer::drawQuadXZ(xz, st.z - 33.0f, xz + 0.75f, st.z - 28.5f, 0.03f);
        Renderer::drawQuadXZ(-xz - 0.75f, st.z - 33.0f, -xz, st.z - 28.5f, 0.03f);
    }

    // Central raised road median under viaduct with green tropical hedge divider
    Renderer::setMaterial(Color(0.68f, 0.69f, 0.68f, 1.0f), 0.1f, 10.0f);
    Renderer::drawBoxAt(0.0f, 0.12f, st.z, Config::ROAD_INNER_X * 2.0f, 0.24f, Config::STATION_SPACING);
    Renderer::setMaterial(Color(0.18f, 0.48f, 0.22f, 1.0f), 0.08f, 8.0f);
    Renderer::drawBoxAt(0.0f, 0.42f, st.z, 1.8f, 0.48f, Config::STATION_SPACING);

    // Concrete Sidewalks (realistic urban footpath tone)
    Renderer::setMaterial(Color(0.60f, 0.62f, 0.60f, 1.0f), 0.1f, 12.0f);
    for (float side : {-1.0f, 1.0f}) {
        const float swX = (Config::ROAD_OUTER_X + Config::SIDEWALK_OUTER_X) * 0.5f;
        const float swW = Config::SIDEWALK_OUTER_X - Config::ROAD_OUTER_X;
        Renderer::drawBoxAt(side * swX, 0.10f, st.z, swW, 0.20f, Config::STATION_SPACING);
    }

    // Streetlamps, roadside Dhaka tea-stalls/shelters & sidewalk trees
    for (float lz = z0 + 14.0f; lz < z1 - 10.0f; lz += 35.0f) {
        if (std::fabs(lz - st.z) > 34.0f) {
            drawStreetLamp(-Config::ROAD_OUTER_X - 0.6f, lz, true);
            drawStreetLamp( Config::ROAD_OUTER_X + 0.6f, lz, false);
            drawTree(-Config::SIDEWALK_OUTER_X + 0.9f, lz + 11.0f, 0.95f);
            drawTree( Config::SIDEWALK_OUTER_X - 0.9f, lz + 11.0f, 0.95f);
        }
    }
    if ((st.id & 1) == 0 && !isCultural) {
        drawMosque(58.0f, st.z + 78.0f);
    }
    drawRoadsideStall(-19.2f, st.z + 62.0f, Color(0.12f, 0.48f, 0.78f, 1.0f));
    drawRoadsideStall( 19.2f, st.z - 62.0f, Color(0.08f, 0.56f, 0.36f, 1.0f));

    drawDistrictLandmark(st);

    for (const auto& b : buildings) {
        drawBuilding(b.cx, b.cz, b.w, b.h, b.d, b.tint, b.heritage, false, true, b.billboard);
    }

    glEndList();

    // 2. Night Lit-Window Facade List
    chunk.facadeNightList = glGenLists(1);
    glNewList(chunk.facadeNightList, GL_COMPILE);
    for (const auto& b : buildings) {
        if (!b.heritage) {
            drawBuilding(b.cx, b.cz, b.w, b.h, b.d, b.tint, false, true, true, false);
        }
    }
    glEndList();

    // 3. Distant LOD Silhouette List
    chunk.lodList = glGenLists(1);
    glNewList(chunk.lodList, GL_COMPILE);
    Renderer::setMaterial(Color(0.38f, 0.40f, 0.40f, 1.0f), 0.05f, 6.0f);
    Renderer::drawQuadXZ(-650.0f, z0, 650.0f, z1, -0.05f);
    Renderer::setMaterial(Color(0.24f, 0.25f, 0.26f, 1.0f), 0.08f, 8.0f);
    Renderer::drawQuadXZ(-Config::ROAD_OUTER_X, z0, Config::ROAD_OUTER_X, z1, 0.01f);
    for (const auto& b : buildings) {
        drawBuilding(b.cx, b.cz, b.w, b.h, b.d, b.tint, false, false, false, false);
    }
    glEndList();
}

void CityWorld::drawVehicle(const RoadVehicle& v, float nightFactor) const {
    const float dir = v.speed >= 0.0f ? 1.0f : -1.0f;
    glPushMatrix();
    glTranslatef(v.x, 0.0f, v.z);
    if (dir < 0.0f) glRotatef(180.0f, 0.0f, 1.0f, 0.0f);

    auto drawWheels = [](float wx, float wz, float r) {
        Renderer::setMaterial(Color(0.10f, 0.11f, 0.12f, 1.0f), 0.2f, 14.0f);
        for (float sx : {-wx, wx}) {
            for (float sz : {-wz, wz}) {
                Renderer::drawBoxAt(sx, r, sz, 0.24f, r * 2.0f, r * 2.0f);
            }
        }
    };

    float halfL = 2.0f;
    switch (v.kind) {
        case RoadVehicleKind::BRTC_DOUBLE_DECKER:
            halfL = 4.9f;
            // Iconic Dhaka BRTC Crimson Red Double-Decker Bus!
            Renderer::setMaterial(v.color, 0.4f, 30.0f);
            Renderer::drawBoxAt(0.0f, 2.25f, 0.0f, 2.52f, 3.85f, 9.8f);
            // White center stripe & roof cap
            Renderer::setMaterial(Color(0.95f, 0.95f, 0.95f, 1.0f), 0.3f, 24.0f);
            Renderer::drawBoxAt(0.0f, 2.25f, 0.0f, 2.58f, 0.24f, 9.85f);
            Renderer::drawBoxAt(0.0f, 4.22f, 0.0f, 2.46f, 0.16f, 9.6f);
            // Lower & Upper deck dark windows
            Renderer::setMaterial(Color(0.14f, 0.22f, 0.28f, 1.0f), 0.65f, 48.0f);
            Renderer::drawBoxAt(0.0f, 1.55f, 0.0f, 2.58f, 0.78f, 8.8f);
            Renderer::drawBoxAt(0.0f, 3.35f, 0.0f, 2.58f, 0.85f, 9.0f);
            // Front yellow destination board
            Renderer::setMaterial(Color(0.98f, 0.80f, 0.18f, 1.0f), 0.2f, 12.0f);
            Renderer::drawBoxAt(0.0f, 2.28f, 4.92f, 1.5f, 0.26f, 0.06f);
            drawWheels(1.22f, 3.1f, 0.48f);
            break;

        case RoadVehicleKind::DHAKA_BUS:
            halfL = 4.6f;
            Renderer::setMaterial(v.color, 0.35f, 28.0f);
            Renderer::drawBoxAt(0.0f, 1.60f, 0.0f, 2.45f, 2.45f, 9.2f);
            Renderer::setMaterial(Color(0.94f, 0.94f, 0.94f, 1.0f), 0.3f, 24.0f);
            Renderer::drawBoxAt(0.0f, 2.86f, 0.0f, 2.38f, 0.16f, 9.0f);
            Renderer::drawBoxAt(0.0f, 1.38f, 0.0f, 2.50f, 0.22f, 9.25f);
            Renderer::setMaterial(Color(0.16f, 0.24f, 0.30f, 1.0f), 0.6f, 44.0f);
            Renderer::drawBoxAt(0.0f, 2.08f, 0.0f, 2.50f, 0.82f, 8.2f);
            drawWheels(1.18f, 2.8f, 0.45f);
            break;

        case RoadVehicleKind::CNG_AUTO:
            halfL = 1.32f;
            // Iconic Dhaka Emerald-Green 3-Wheeler CNG Auto-Rickshaw!
            Renderer::setMaterial(v.color, 0.4f, 30.0f);
            Renderer::drawBoxAt(0.0f, 0.68f, -0.05f, 1.34f, 0.82f, 2.45f);
            // Rounded front nose & windshield frame
            Renderer::drawBoxAt(0.0f, 0.85f, 1.12f, 1.10f, 0.92f, 0.42f);
            Renderer::setMaterial(Color(0.14f, 0.22f, 0.26f, 1.0f), 0.6f, 44.0f);
            Renderer::drawBoxAt(0.0f, 1.35f, 0.96f, 1.05f, 0.55f, 0.10f);
            // Dark green canvas hood + protective side grille
            Renderer::setMaterial(Color(0.04f, 0.36f, 0.18f, 1.0f), 0.2f, 16.0f);
            Renderer::drawBoxAt(0.0f, 1.56f, -0.15f, 1.30f, 0.55f, 2.05f);
            // Yellow Dhaka CNG registration stripe
            Renderer::setMaterial(Color(0.96f, 0.82f, 0.14f, 1.0f), 0.2f, 14.0f);
            Renderer::drawBoxAt(0.0f, 0.48f, -1.29f, 0.65f, 0.18f, 0.05f);
            // 3 wheels (1 front, 2 rear)
            Renderer::setMaterial(Color(0.10f, 0.10f, 0.12f, 1.0f), 0.2f, 12.0f);
            Renderer::drawBoxAt(0.0f, 0.24f, 1.15f, 0.20f, 0.48f, 0.48f);
            Renderer::drawBoxAt(-0.66f, 0.24f, -0.85f, 0.20f, 0.48f, 0.48f);
            Renderer::drawBoxAt( 0.66f, 0.24f, -0.85f, 0.20f, 0.48f, 0.48f);
            break;

        case RoadVehicleKind::CAR:
            halfL = 2.15f;
            Renderer::setMaterial(v.color, 0.6f, 48.0f);
            Renderer::drawBoxAt(0.0f, 0.65f, 0.0f, 1.78f, 0.72f, 4.3f);
            Renderer::drawBoxAt(0.0f, 1.22f, -0.22f, 1.52f, 0.58f, 2.15f);
            Renderer::setMaterial(Color(0.15f, 0.22f, 0.30f, 1.0f), 0.7f, 52.0f);
            Renderer::drawBoxAt(0.0f, 1.22f, -0.22f, 1.56f, 0.46f, 1.92f);
            drawWheels(0.88f, 1.32f, 0.32f);
            break;

        case RoadVehicleKind::SUV:
            halfL = 2.35f;
            Renderer::setMaterial(v.color, 0.6f, 48.0f);
            Renderer::drawBoxAt(0.0f, 0.78f, 0.0f, 1.94f, 0.88f, 4.7f);
            Renderer::drawBoxAt(0.0f, 1.48f, -0.30f, 1.78f, 0.68f, 2.85f);
            Renderer::setMaterial(Color(0.12f, 0.18f, 0.25f, 1.0f), 0.7f, 52.0f);
            Renderer::drawBoxAt(0.0f, 1.48f, -0.30f, 1.82f, 0.54f, 2.55f);
            drawWheels(0.95f, 1.45f, 0.38f);
            break;

        case RoadVehicleKind::MOTORCYCLE:
            halfL = 0.95f;
            Renderer::setMaterial(v.color, 0.5f, 36.0f);
            Renderer::drawBoxAt(0.0f, 0.58f, 0.0f, 0.46f, 0.64f, 1.85f);
            Renderer::setMaterial(Color(0.18f, 0.30f, 0.56f, 1.0f), 0.15f, 12.0f);
            Renderer::drawBoxAt(0.0f, 1.24f, -0.10f, 0.44f, 0.68f, 0.38f);
            // Rider helmet
            Renderer::setMaterial(Color(0.92f, 0.92f, 0.94f, 1.0f), 0.5f, 36.0f);
            glPushMatrix();
            glTranslatef(0.0f, 1.70f, -0.05f);
            Renderer::drawSphere(0.17f, 8, 6);
            glPopMatrix();
            break;

        case RoadVehicleKind::RICKSHAW:
            halfL = 1.20f;
            // Iconic Colorful Bangladesh Cycle Rickshaw!
            // Vibrant folded canopy hood + bright yellow/green painted backrest
            Renderer::setMaterial(v.color, 0.28f, 18.0f);
            Renderer::drawBoxAt(0.0f, 1.42f, -0.45f, 1.18f, 0.98f, 1.15f);
            Renderer::setMaterial(Color(0.98f, 0.80f, 0.14f, 1.0f), 0.25f, 16.0f);
            Renderer::drawBoxAt(0.0f, 0.72f, -0.42f, 1.12f, 0.46f, 1.15f);
            // Front bicycle frame & handlebar
            Renderer::setMaterial(Color(0.24f, 0.26f, 0.28f, 1.0f), 0.4f, 24.0f);
            Renderer::drawBoxAt(0.0f, 0.65f, 0.55f, 0.12f, 0.75f, 1.0f);
            Renderer::drawBoxAt(0.0f, 1.02f, 0.95f, 0.72f, 0.08f, 0.08f);
            // 3 tall thin cycle wheels
            Renderer::drawBoxAt(0.0f, 0.38f, 0.95f, 0.08f, 0.76f, 0.76f);
            Renderer::drawBoxAt(-0.62f, 0.38f, -0.50f, 0.08f, 0.76f, 0.76f);
            Renderer::drawBoxAt( 0.62f, 0.38f, -0.50f, 0.08f, 0.76f, 0.76f);
            // Rickshaw puller
            Renderer::setMaterial(Color(0.24f, 0.48f, 0.72f, 1.0f), 0.1f, 10.0f);
            Renderer::drawBoxAt(0.0f, 1.18f, 0.58f, 0.40f, 0.66f, 0.32f);
            Renderer::setMaterial(Color(0.70f, 0.52f, 0.40f, 1.0f), 0.1f, 10.0f);
            glPushMatrix();
            glTranslatef(0.0f, 1.62f, 0.62f);
            Renderer::drawSphere(0.14f, 8, 6);
            glPopMatrix();
            break;
    }

    if (nightFactor > 0.2f) {
        Renderer::setMaterial(Color(1.0f, 0.96f, 0.78f, 1.0f), 0.1f, 8.0f, Color(1.0f, 0.95f, 0.70f, 1.0f));
        Renderer::drawBoxAt(0.0f, 0.72f, halfL + 0.05f, 0.95f, 0.22f, 0.06f);
        Renderer::setMaterial(Color(1.0f, 0.12f, 0.10f, 1.0f), 0.1f, 8.0f, Color(0.95f, 0.10f, 0.08f, 1.0f));
        Renderer::drawBoxAt(0.0f, 0.72f, -halfL - 0.05f, 0.95f, 0.22f, 0.06f);
        Renderer::resetEmissive();
    }

    glPopMatrix();
}

void CityWorld::drawPedestrian(const StreetPedestrian& p) const {
    const float bob = std::fabs(std::sin(p.phase)) * 0.05f;
    glPushMatrix();
    glTranslatef(p.x, 0.20f + bob, p.z);
    Renderer::setMaterial(Color(0.18f, 0.20f, 0.24f, 1.0f), 0.1f, 8.0f);
    Renderer::drawBoxAt(0.0f, 0.42f, 0.0f, 0.30f, 0.76f, 0.22f);
    Renderer::setMaterial(p.shirt, 0.15f, 12.0f);
    Renderer::drawBoxAt(0.0f, 1.08f, 0.0f, 0.38f, 0.62f, 0.24f);
    Renderer::setMaterial(Color(0.76f, 0.58f, 0.46f, 1.0f), 0.15f, 12.0f);
    glTranslatef(0.0f, 1.54f, 0.0f);
    Renderer::drawSphere(0.13f, 8, 6);
    glPopMatrix();
}

void CityWorld::render(const Vec3& cameraPos, float nightFactor) const {
    for (const auto& c : chunks_) {
        const float dist = std::fabs(c.zCenter - cameraPos.z);
        if (dist > Config::CHUNK_VISIBLE_RADIUS) continue;
        const float halfS = Config::STATION_SPACING * 0.5f;
        if (!Renderer::boxInFrustum(-180.0f, -2.0f, c.zCenter - halfS, 180.0f, 100.0f, c.zCenter + halfS)) {
            continue;
        }
        if (dist <= Config::CHUNK_DETAIL_RADIUS) {
            glCallList(c.staticDayList);
            if (nightFactor > 0.28f) {
                glCallList(c.facadeNightList);
            }
        } else {
            glCallList(c.lodList);
        }
    }

    // Dense Dhaka road traffic below the viaduct
    for (const auto& v : vehicles_) {
        if (std::fabs(v.z - cameraPos.z) > 460.0f) continue;
        if (!Renderer::boxInFrustum(v.x - 3.0f, 0.0f, v.z - 6.0f, v.x + 3.0f, 5.0f, v.z + 6.0f)) continue;
        drawVehicle(v, nightFactor);
    }

    // Walking footpath pedestrians near camera
    for (const auto& p : pedestrians_) {
        if (std::fabs(p.z - cameraPos.z) > 190.0f) continue;
        if (!Renderer::boxInFrustum(p.x - 1.0f, 0.0f, p.z - 1.0f, p.x + 1.0f, 2.2f, p.z + 1.0f)) continue;
        drawPedestrian(p);
    }
}
