#include "route/MetroRoute.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "core/FrameState.h"
#include "core/GLHeaders.h"
#include "render/Renderer.h"
#include "render/Textures.h"

MetroRoute::~MetroRoute() { shutdown(); }

void MetroRoute::initialize(const LoadedMetroData& data) {
    stations_ = data.stations;
    cfg_ = data.route;
    operationalCount_ = 0;
    for (const auto& s : stations_) {
        if (s.operational) ++operationalCount_;
    }
    if (operationalCount_ <= 0) operationalCount_ = static_cast<int>(stations_.size());
    buildDisplayLists();
}

void MetroRoute::shutdown() {
    if (segmentList_) { glDeleteLists(segmentList_, 1); segmentList_ = 0; }
    if (pierList_) { glDeleteLists(pierList_, 1); pierList_ = 0; }
    if (catenaryList_) { glDeleteLists(catenaryList_, 1); catenaryList_ = 0; }
}

const StationData& MetroRoute::getStation(int idx) const {
    const int clamped = MathUtils::clamp(idx, 0, static_cast<int>(stations_.size()) - 1);
    return stations_[static_cast<size_t>(clamped)];
}

int MetroRoute::findNearestStationIndex(float z) const {
    int best = 0;
    float bestDist = 1e9f;
    for (int i = 0; i < operationalCount_; ++i) {
        const float d = std::fabs(stations_[static_cast<size_t>(i)].z - z);
        if (d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

float MetroRoute::getStationZ(int idx) const { return getStation(idx).z; }

float MetroRoute::getTrackX(TravelDirection dir) const {
    return dir == TravelDirection::SOUTHBOUND ? Config::SOUTHBOUND_TRACK_X : Config::NORTHBOUND_TRACK_X;
}

float MetroRoute::getFirstOperationalZ() const { return getStation(0).z; }
float MetroRoute::getLastOperationalZ() const { return getStation(operationalCount_ - 1).z; }

void MetroRoute::buildDisplayLists() {
    shutdown();

    segmentList_ = glGenLists(1);
    glNewList(segmentList_, GL_COMPILE);
    drawViaductSegmentGeometry();
    glEndList();

    pierList_ = glGenLists(1);
    glNewList(pierList_, GL_COMPILE);
    drawPierGeometry();
    glEndList();

    catenaryList_ = glGenLists(1);
    glNewList(catenaryList_, GL_COMPILE);
    drawCatenaryPortalGeometry();
    glEndList();
}

void MetroRoute::drawViaductSegmentGeometry() const {
    constexpr float SEG_LEN = 28.0f;
    const float deckY = Config::VIADUCT_DECK_Y;

    // Precast concrete U-girder / box girder viaduct deck
    Renderer::setMaterial(Color(0.84f, 0.84f, 0.82f, 1.0f), 0.12f, 16.0f);
    Renderer::drawTexturedBoxAt(0.0f, deckY - 0.55f, 0.0f, Config::VIADUCT_HALF_W * 2.0f, 1.1f, SEG_LEN,
                                TexId::CONCRETE, 2.0f, 4.0f);
    // Lower tapered box spine underneath the deck
    Renderer::setMaterial(Color(0.75f, 0.75f, 0.73f, 1.0f), 0.10f, 12.0f);
    Renderer::drawTexturedBoxAt(0.0f, deckY - 1.45f, 0.0f, 4.8f, 0.9f, SEG_LEN, TexId::CONCRETE, 1.0f, 3.0f);

    // Side acoustic parapet walls (classic Dhaka MRT Line-6 precast curved-lip noise barriers)
    Renderer::setMaterial(Color(0.88f, 0.89f, 0.88f, 1.0f), 0.15f, 18.0f);
    for (float side : {-1.0f, 1.0f}) {
        Renderer::drawBoxAt(side * (Config::VIADUCT_HALF_W - 0.18f), deckY + 0.62f, 0.0f, 0.28f, 1.24f, SEG_LEN);
        // Subtle green architectural accent band along outer viaduct edge
        Renderer::setMaterial(Color(0.08f, 0.52f, 0.34f, 1.0f), 0.2f, 24.0f);
        Renderer::drawBoxAt(side * (Config::VIADUCT_HALF_W + 0.02f), deckY - 0.15f, 0.0f, 0.08f, 0.28f, SEG_LEN);
        Renderer::setMaterial(Color(0.88f, 0.89f, 0.88f, 1.0f), 0.15f, 18.0f);
    }

    // Center cable trough & emergency walkway
    Renderer::setMaterial(Color(0.62f, 0.63f, 0.64f, 1.0f), 0.1f, 10.0f);
    Renderer::drawBoxAt(0.0f, deckY + 0.14f, 0.0f, 0.85f, 0.28f, SEG_LEN);

    // Concrete slab tracks & steel rails for both Southbound and Northbound tracks
    const float halfG = Config::TRACK_GAUGE * 0.5f;
    for (float tx : {Config::SOUTHBOUND_TRACK_X, Config::NORTHBOUND_TRACK_X}) {
        // Plinth slab
        Renderer::setMaterial(Color(0.66f, 0.66f, 0.64f, 1.0f), 0.1f, 8.0f);
        Renderer::drawBoxAt(tx, deckY + 0.06f, 0.0f, 2.2f, 0.12f, SEG_LEN);

        // Two steel running rails
        Renderer::setMaterial(Color(0.45f, 0.48f, 0.52f, 1.0f), 0.55f, 48.0f);
        Renderer::drawBoxAt(tx - halfG, Config::RAIL_TOP_Y - 0.06f, 0.0f, 0.09f, 0.13f, SEG_LEN);
        Renderer::drawBoxAt(tx + halfG, Config::RAIL_TOP_Y - 0.06f, 0.0f, 0.09f, 0.13f, SEG_LEN);

        // Overhead 1500V DC contact wire & messenger cable
        Renderer::setMaterial(Color(0.22f, 0.24f, 0.26f, 1.0f), 0.2f, 16.0f);
        Renderer::drawBoxAt(tx, Config::CATENARY_WIRE_Y, 0.0f, 0.045f, 0.045f, SEG_LEN);
        Renderer::drawBoxAt(tx, Config::CATENARY_WIRE_Y + 0.72f, 0.0f, 0.035f, 0.035f, SEG_LEN);
    }
}

void MetroRoute::drawPierGeometry() const {
    const float deckBottom = Config::VIADUCT_DECK_Y - 1.9f;
    // Iconic Dhaka MRT Line-6 precast concrete pier + flared hammerhead pier cap
    Renderer::setMaterial(Color(0.80f, 0.80f, 0.78f, 1.0f), 0.10f, 12.0f);
    // Road median plinth base with yellow/black hazard curb
    Renderer::drawBoxAt(0.0f, 0.45f, 0.0f, 3.0f, 0.9f, 3.4f);
    // Main vertical octagonal-feel shaft
    Renderer::drawTexturedBoxAt(0.0f, deckBottom * 0.5f, 0.0f, 2.2f, deckBottom - 1.1f, 2.0f,
                                TexId::CONCRETE, 1.0f, 2.0f);
    // Flared T-head pier cap supporting viaduct bearings
    Renderer::drawBoxAt(0.0f, deckBottom - 0.55f, 0.0f, 5.8f, 1.1f, 2.25f);
    // Green/white MRT Line-6 pier number collar band
    Renderer::setMaterial(Color(0.06f, 0.52f, 0.34f, 1.0f), 0.15f, 20.0f);
    Renderer::drawBoxAt(0.0f, 3.8f, 0.0f, 2.28f, 0.65f, 2.08f);
}

void MetroRoute::drawCatenaryPortalGeometry() const {
    const float baseY = Config::VIADUCT_DECK_Y + 0.1f;
    const float topY = Config::CATENARY_WIRE_Y + 1.15f;
    const float mastH = topY - baseY;

    Renderer::setMaterial(Color(0.56f, 0.60f, 0.64f, 1.0f), 0.45f, 36.0f);
    // Center H-beam catenary mast with double cantilever arms (authentic Line-6 OCS)
    Renderer::drawBoxAt(0.0f, baseY + mastH * 0.5f, 0.0f, 0.24f, mastH, 0.24f);
    // Upper horizontal cantilever bar
    Renderer::drawBoxAt(0.0f, Config::CATENARY_WIRE_Y + 0.72f, 0.0f, 5.1f, 0.11f, 0.11f);
    // Lower steady arm
    Renderer::drawBoxAt(0.0f, Config::CATENARY_WIRE_Y + 0.12f, 0.0f, 4.7f, 0.08f, 0.08f);
    // Porcelain insulators
    Renderer::setMaterial(Color(0.38f, 0.22f, 0.18f, 1.0f), 0.4f, 28.0f);
    for (float tx : {Config::SOUTHBOUND_TRACK_X, Config::NORTHBOUND_TRACK_X}) {
        Renderer::drawBoxAt(tx, Config::CATENARY_WIRE_Y + 0.72f, 0.0f, 0.18f, 0.24f, 0.18f);
    }
}

void MetroRoute::renderKamalapurStub() const {
    if (stations_.size() <= static_cast<size_t>(operationalCount_)) return;
    const StationData& kmp = stations_[static_cast<size_t>(operationalCount_)];
    const float zEnd = kmp.z;
    const float deckY = Config::VIADUCT_DECK_Y;

    // Construction barricade & warning stripe across the viaduct at Kamalapur future extension
    Renderer::setMaterial(Color(0.95f, 0.72f, 0.08f, 1.0f), 0.2f, 16.0f);
    Renderer::drawBoxAt(0.0f, deckY + 1.0f, zEnd - 10.0f, 8.2f, 1.4f, 0.45f);
    Renderer::setMaterial(Color(0.82f, 0.14f, 0.12f, 1.0f), 0.2f, 16.0f);
    Renderer::drawBoxAt(0.0f, deckY + 1.7f, zEnd - 10.0f, 8.2f, 0.35f, 0.5f);

    // Construction tower crane silhouette for real-life authenticity
    Renderer::setMaterial(Color(0.92f, 0.68f, 0.12f, 1.0f), 0.2f, 18.0f);
    Renderer::drawBoxAt(18.0f, 21.0f, zEnd + 6.0f, 1.6f, 42.0f, 1.6f);
    Renderer::drawBoxAt(4.0f, 41.5f, zEnd + 6.0f, 34.0f, 1.2f, 1.2f);
    Renderer::setMaterial(Color(0.35f, 0.35f, 0.38f, 1.0f), 0.1f, 10.0f);
    Renderer::drawBoxAt(26.0f, 41.5f, zEnd + 6.0f, 6.0f, 2.0f, 2.0f);

    Renderer::drawText3D(Vec3(-6.5f, deckY + 3.2f, zEnd - 10.0f),
                         "KAMALAPUR - FUTURE EXTENSION (NOT OPERATIONAL)",
                         Color(1.0f, 0.85f, 0.20f, 1.0f), GLUT_BITMAP_HELVETICA_18);
}

void MetroRoute::render(const Vec3& cameraPos) const {
    constexpr float SEG_LEN = 28.0f;
    const float minZ = std::max(Config::CORRIDOR_START_Z, cameraPos.z - Config::CHUNK_VISIBLE_RADIUS);
    const float maxZ = std::min(Config::CORRIDOR_END_Z, cameraPos.z + Config::CHUNK_VISIBLE_RADIUS);

    const int i0 = static_cast<int>(std::floor(minZ / SEG_LEN));
    const int i1 = static_cast<int>(std::ceil(maxZ / SEG_LEN));

    for (int i = i0; i <= i1; ++i) {
        const float z = static_cast<float>(i) * SEG_LEN;
        if (!Renderer::boxInFrustum(-6.0f, 0.0f, z - SEG_LEN * 0.6f, 6.0f, Config::CANOPY_ROOF_Y, z + SEG_LEN * 0.6f)) {
            continue;
        }
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, z);
        glCallList(segmentList_);

        // Skip central piers directly inside station concourse hall (stations have dual side columns)
        bool inStationConcourse = false;
        for (int s = 0; s < operationalCount_; ++s) {
            if (std::fabs(z - stations_[static_cast<size_t>(s)].z) < 28.0f) {
                inStationConcourse = true;
                break;
            }
        }
        if (!inStationConcourse) {
            glCallList(pierList_);
        }
        if ((i & 1) == 0) {
            glCallList(catenaryList_);
        }
        glPopMatrix();
    }

    if (cameraPos.z > Config::CORRIDOR_END_Z - Config::CHUNK_VISIBLE_RADIUS) {
        renderKamalapurStub();
    }
}
