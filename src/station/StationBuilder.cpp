#include "station/StationBuilder.h"

#include <cmath>

#include "core/Config.h"
#include "core/FrameState.h"
#include "core/GLHeaders.h"
#include "render/Renderer.h"
#include "render/Textures.h"
#include "station/Station.h"

StationBuilder::~StationBuilder() { shutdown(); }

void StationBuilder::initialize() {
    shutdown();
    buildExteriorList();
    buildInteriorList();
}

void StationBuilder::shutdown() {
    if (exteriorList_) { glDeleteLists(exteriorList_, 1); exteriorList_ = 0; }
    if (interiorList_) { glDeleteLists(interiorList_, 1); interiorList_ = 0; }
}

void StationBuilder::buildExteriorList() {
    exteriorList_ = glGenLists(1);
    glNewList(exteriorList_, GL_COMPILE);

    const float platY = Config::PLATFORM_Y;
    const float concY = Config::CONCOURSE_Y;
    const float roofY = Config::CANOPY_ROOF_Y;
    const float pLen = Config::PLATFORM_HALF_LEN * 2.0f;

    // 1. Massive twin station support columns down to street median & sidewalks
    Renderer::setMaterial(Color(0.80f, 0.81f, 0.79f, 1.0f), 0.12f, 14.0f);
    for (float z : {-42.0f, -24.0f, -8.0f, 8.0f, 24.0f, 42.0f}) {
        for (float side : {-1.0f, 1.0f}) {
            Renderer::drawTexturedBoxAt(side * 9.8f, platY * 0.5f, z, 1.4f, platY, 1.4f, TexId::CONCRETE, 1.0f, 3.0f);
        }
    }

    // 2. Elevated Platform Slabs (West = Southbound, East = Northbound)
    const float platW = Config::PLATFORM_OUTER_X - Config::PLATFORM_INNER_X;
    const float platCenterX = (Config::PLATFORM_INNER_X + Config::PLATFORM_OUTER_X) * 0.5f;
    for (float side : {-1.0f, 1.0f}) {
        Renderer::setMaterial(Color(0.86f, 0.87f, 0.86f, 1.0f), 0.2f, 22.0f);
        Renderer::drawTexturedBoxAt(side * platCenterX, platY - 0.35f, 0.0f, platW, 0.7f, pLen,
                                    TexId::STATION_TILE, 2.0f, 18.0f);

        // Iconic yellow tactile safety line along platform edge
        Renderer::setMaterial(Color(1.0f, 0.96f, 0.82f, 1.0f), 0.15f, 14.0f);
        Renderer::drawTexturedBoxAt(side * (Config::PLATFORM_INNER_X + 0.58f), platY + 0.015f, 0.0f,
                                    0.46f, 0.03f, pLen - 2.0f, TexId::TACTILE_LINE, 1.0f, 32.0f);

        // Outer glass-and-steel station facade cladding with open sky strip
        Renderer::setMaterial(Color(0.74f, 0.78f, 0.80f, 1.0f), 0.35f, 28.0f);
        Renderer::drawBoxAt(side * (Config::PLATFORM_OUTER_X + 0.15f), platY + 0.75f, 0.0f, 0.24f, 1.5f, pLen);

        // Sleek Dhaka MRT Line-6 V-shaped structural roof ribs & louvered sun-screen facade
        Renderer::setMaterial(Color(0.90f, 0.92f, 0.95f, 1.0f), 0.45f, 36.0f);
        for (float z = -45.0f; z <= 45.1f; z += 10.0f) {
            // Angled V-strut arms reaching up to support the curved wing canopy
            glPushMatrix();
            glTranslatef(side * (Config::PLATFORM_OUTER_X - 0.15f), (platY + roofY) * 0.5f, z);
            glRotatef(side * -14.0f, 0.0f, 0.0f, 1.0f);
            Renderer::drawBox(0.34f, roofY - platY + 0.4f, 0.36f);
            glPopMatrix();
        }
        // Horizontal architectural aluminum louver slats (iconic Dhaka Metro station exterior look)
        Renderer::setMaterial(Color(0.82f, 0.85f, 0.88f, 1.0f), 0.4f, 30.0f);
        for (float ly = platY + 2.0f; ly <= roofY - 1.6f; ly += 0.95f) {
            Renderer::drawBoxAt(side * (Config::PLATFORM_OUTER_X + 0.35f), ly, 0.0f, 0.14f, 0.22f, pLen - 4.0f);
        }
    }

    // 3. Signature Dhaka MRT Line-6 Curved Gull-Wing Corrugated Canopy Roof
    Renderer::setMaterial(Color(0.93f, 0.95f, 0.97f, 1.0f), 0.5f, 42.0f);
    for (float side : {-1.0f, 1.0f}) {
        // Outer curved wing eave
        glPushMatrix();
        glTranslatef(side * 8.2f, roofY + 0.15f, 0.0f);
        glRotatef(side * -11.0f, 0.0f, 0.0f, 1.0f);
        Renderer::drawTexturedBox(6.8f, 0.36f, pLen + 5.0f, 3.0f, 14.0f);
        glPopMatrix();
        // Inner arched vault wing
        glPushMatrix();
        glTranslatef(side * 3.4f, roofY + 0.92f, 0.0f);
        glRotatef(side * -5.0f, 0.0f, 0.0f, 1.0f);
        Renderer::drawTexturedBox(4.8f, 0.34f, pLen + 4.0f, 2.0f, 14.0f);
        glPopMatrix();
    }
    // Central translucent polycarbonate daylight skylight spine
    Renderer::setMaterial(Color(0.76f, 0.90f, 0.96f, 1.0f), 0.6f, 48.0f);
    Renderer::drawBoxAt(0.0f, roofY + 1.28f, 0.0f, 3.6f, 0.30f, pLen + 1.0f);

    // 4. Concourse Structural Box & Floor Slab (Y = 5.5)
    Renderer::setMaterial(Color(0.88f, 0.89f, 0.88f, 1.0f), 0.2f, 22.0f);
    Renderer::drawTexturedBoxAt(0.0f, concY - 0.35f, 0.0f,
                                Config::CONCOURSE_HALF_X * 2.0f, 0.7f, Config::CONCOURSE_HALF_Z * 2.0f,
                                TexId::STATION_TILE, 8.0f, 16.0f);

    // Concourse waist-high side parapet railings (open-air tropical ventilation like real Dhaka Metro)
    Renderer::setMaterial(Color(0.76f, 0.80f, 0.82f, 1.0f), 0.35f, 28.0f);
    Renderer::drawBoxAt(0.0f, concY + 0.65f, -Config::CONCOURSE_HALF_Z, Config::CONCOURSE_HALF_X * 2.0f, 1.3f, 0.25f);
    Renderer::drawBoxAt(0.0f, concY + 0.65f,  Config::CONCOURSE_HALF_Z, Config::CONCOURSE_HALF_X * 2.0f, 1.3f, 0.25f);
    for (float side : {-1.0f, 1.0f}) {
        // Leave opening at lz in [-24, -8] for street escalators!
        Renderer::drawBoxAt(side * Config::CONCOURSE_HALF_X, concY + 0.65f, 10.0f, 0.25f, 1.3f, 34.0f);
    }

    // 5. Street-Level Station Entry Portal Canopies (West & East sidewalk bay at +/-15.4)
    for (float side : {-1.0f, 1.0f}) {
        // Raised concrete pedestrian entry apron beneath the escalator (keeps road traffic clear)
        Renderer::setMaterial(Color(0.62f, 0.64f, 0.62f, 1.0f), 0.1f, 12.0f);
        Renderer::drawBoxAt(side * 16.2f, 0.11f, -18.0f, 5.2f, 0.22f, 22.0f);

        // Inclined structural escalator truss from street (z=-24, y=0) to concourse (z=-8, y=5.5)
        glPushMatrix();
        glTranslatef(side * 15.4f, concY * 0.5f - 0.25f, -16.0f);
        glRotatef(-18.97f, 1.0f, 0.0f, 0.0f);
        Renderer::setMaterial(Color(0.72f, 0.76f, 0.78f, 1.0f), 0.3f, 24.0f);
        Renderer::drawBox(3.4f, 0.55f, 17.2f);
        // Side glass balustrades
        Renderer::setMaterial(Color(0.45f, 0.72f, 0.82f, 1.0f), 0.5f, 40.0f);
        Renderer::drawBoxAt(-1.55f, 0.75f, 0.0f, 0.14f, 1.05f, 17.0f);
        Renderer::drawBoxAt( 1.55f, 0.75f, 0.0f, 0.14f, 1.05f, 17.0f);
        glPopMatrix();

        // Street-level covered entry arch
        Renderer::setMaterial(Color(0.92f, 0.93f, 0.93f, 1.0f), 0.25f, 24.0f);
        Renderer::drawBoxAt(side * 15.4f, 3.8f, -24.0f, 4.6f, 0.38f, 3.8f);
        Renderer::drawBoxAt(side * 13.3f, 1.9f, -24.0f, 0.32f, 3.8f, 0.32f);
        Renderer::drawBoxAt(side * 17.5f, 1.9f, -24.0f, 0.32f, 3.8f, 0.32f);
        // Iconic MRT Line-6 green entrance fascia band
        Renderer::setMaterial(Color(0.06f, 0.56f, 0.34f, 1.0f), 0.25f, 24.0f);
        Renderer::drawBoxAt(side * 15.4f, 3.55f, -25.85f, 4.6f, 0.52f, 0.16f);
        // Bangladesh red circle emblem on entrance pylon
        Renderer::setMaterial(Color(0.84f, 0.14f, 0.16f, 1.0f), 0.3f, 28.0f);
        Renderer::drawBoxAt(side * 13.8f, 3.55f, -25.95f, 0.42f, 0.42f, 0.08f);
    }

    glEndList();
}

void StationBuilder::buildInteriorList() {
    interiorList_ = glGenLists(1);
    glNewList(interiorList_, GL_COMPILE);

    const float concY = Config::CONCOURSE_Y;
    const float platY = Config::PLATFORM_Y;

    // --- Concourse Facilities (Y = 5.5) ---
    // 1. Ticket Office / Counter Booth (West side, unpaid zone)
    Renderer::setMaterial(Color(0.92f, 0.94f, 0.95f, 1.0f), 0.25f, 24.0f);
    Renderer::drawBoxAt(-9.8f, concY + 1.4f, -13.5f, 3.6f, 2.8f, 2.2f);
    Renderer::setMaterial(Color(0.06f, 0.54f, 0.36f, 1.0f), 0.3f, 28.0f);
    Renderer::drawBoxAt(-9.8f, concY + 2.65f, -12.35f, 3.7f, 0.45f, 0.18f);
    Renderer::setMaterial(Color(0.32f, 0.58f, 0.72f, 1.0f), 0.6f, 48.0f);
    Renderer::drawBoxAt(-9.8f, concY + 1.55f, -12.38f, 2.6f, 1.15f, 0.08f);

    // 2. Three Rapid Pass TVM / AVM Kiosks (X = -7.3, -6.3, -5.3, Z = -13.5)
    for (float kx : {-7.3f, -6.3f, -5.3f}) {
        Renderer::setMaterial(Color(0.14f, 0.24f, 0.34f, 1.0f), 0.35f, 30.0f);
        Renderer::drawBoxAt(kx, concY + 1.05f, -13.5f, 0.76f, 2.1f, 0.72f);
        Renderer::setMaterial(Color(0.06f, 0.58f, 0.38f, 1.0f), 0.3f, 28.0f);
        Renderer::drawBoxAt(kx, concY + 1.98f, -13.12f, 0.76f, 0.22f, 0.06f);
        // Glowing interactive touch screen
        Renderer::setMaterial(Color(0.25f, 0.88f, 0.96f, 1.0f), 0.5f, 40.0f, Color(0.12f, 0.45f, 0.52f, 1.0f));
        Renderer::drawBoxAt(kx, concY + 1.38f, -13.12f, 0.52f, 0.42f, 0.05f);
        Renderer::resetEmissive();
    }

    // 3. Customer Service & Excess Fare Desk (East side, unpaid zone)
    Renderer::setMaterial(Color(0.92f, 0.93f, 0.94f, 1.0f), 0.25f, 24.0f);
    Renderer::drawBoxAt(7.8f, concY + 1.35f, -13.5f, 3.8f, 2.7f, 2.2f);
    Renderer::setMaterial(Color(0.12f, 0.42f, 0.66f, 1.0f), 0.3f, 28.0f);
    Renderer::drawBoxAt(7.8f, concY + 2.55f, -12.35f, 3.9f, 0.42f, 0.16f);

    // 4. Illuminated MRT Line-6 Route & Fare Map Board (Center unpaid concourse)
    Renderer::setMaterial(Color(0.16f, 0.18f, 0.22f, 1.0f), 0.3f, 24.0f);
    Renderer::drawBoxAt(0.0f, concY + 1.6f, -17.5f, 4.4f, 2.2f, 0.22f);
    Renderer::setMaterial(Color(0.95f, 0.97f, 0.98f, 1.0f), 0.2f, 16.0f, Color(0.22f, 0.24f, 0.26f, 1.0f));
    Renderer::drawBoxAt(0.0f, concY + 1.65f, -17.36f, 4.0f, 1.75f, 0.05f);
    // Green MRT Line-6 line graphic across board
    Renderer::setMaterial(Color(0.06f, 0.62f, 0.36f, 1.0f), 0.2f, 16.0f, Color(0.04f, 0.28f, 0.14f, 1.0f));
    Renderer::drawBoxAt(0.0f, concY + 1.65f, -17.32f, 3.5f, 0.14f, 0.04f);
    Renderer::resetEmissive();

    // 5. AFC Gate Glass Partition Line (across Z = -2.0, leaving Entry [-3.8..-1.4] & Exit [1.4..3.8] lanes)
    Renderer::setMaterial(Color(0.68f, 0.72f, 0.75f, 1.0f), 0.45f, 36.0f);
    Renderer::drawBoxAt(-9.8f, concY + 0.65f, Config::AFC_LINE_Z_OFFSET, 12.2f, 1.3f, 0.16f);
    Renderer::drawBoxAt( 9.8f, concY + 0.65f, Config::AFC_LINE_Z_OFFSET, 12.2f, 1.3f, 0.16f);
    Renderer::drawBoxAt( 0.0f, concY + 0.65f, Config::AFC_LINE_Z_OFFSET, 2.6f, 1.3f, 0.16f);

    // AFC Gate Stainless Housings (Entry at X = -2.6, Exit at X = +2.6)
    for (float gx : {-3.6f, -1.6f, 1.6f, 3.6f}) {
        Renderer::setMaterial(Color(0.76f, 0.79f, 0.82f, 1.0f), 0.55f, 44.0f);
        Renderer::drawBoxAt(gx, concY + 0.52f, Config::AFC_LINE_Z_OFFSET, 0.34f, 1.04f, 1.45f);
        // Blue Rapid Pass tap card pad on top
        Renderer::setMaterial(Color(0.10f, 0.44f, 0.82f, 1.0f), 0.4f, 32.0f, Color(0.04f, 0.18f, 0.36f, 1.0f));
        Renderer::drawBoxAt(gx, concY + 1.06f, Config::AFC_LINE_Z_OFFSET - 0.38f, 0.24f, 0.04f, 0.28f);
        Renderer::resetEmissive();
    }

    // 6. Concourse -> Platform Escalator Trusses (Paid zone, Z = +4 .. +20, X = +/-7.1)
    for (float side : {-1.0f, 1.0f}) {
        glPushMatrix();
        glTranslatef(side * 7.1f, (concY + platY) * 0.5f - 0.25f, 12.0f);
        glRotatef(-22.87f, 1.0f, 0.0f, 0.0f);
        Renderer::setMaterial(Color(0.70f, 0.74f, 0.77f, 1.0f), 0.3f, 24.0f);
        Renderer::drawBox(3.4f, 0.55f, 17.4f);
        Renderer::setMaterial(Color(0.45f, 0.72f, 0.82f, 1.0f), 0.5f, 40.0f);
        Renderer::drawBoxAt(-1.55f, 0.75f, 0.0f, 0.14f, 1.05f, 17.0f);
        Renderer::drawBoxAt( 1.55f, 0.75f, 0.0f, 0.14f, 1.05f, 17.0f);
        glPopMatrix();
    }

    // --- Platform Furniture (Y = 12.25) ---
    for (float side : {-1.0f, 1.0f}) {
        // Stainless-steel waiting benches
        for (float bz : {-32.0f, -14.0f, 26.0f, 38.0f}) {
            Renderer::setMaterial(Color(0.68f, 0.73f, 0.76f, 1.0f), 0.55f, 48.0f);
            Renderer::drawBoxAt(side * 7.8f, platY + 0.48f, bz, 0.65f, 0.10f, 3.2f);
            Renderer::drawBoxAt(side * 8.08f, platY + 0.82f, bz, 0.10f, 0.65f, 3.2f);
            Renderer::drawBoxAt(side * 7.8f, platY + 0.24f, bz - 1.2f, 0.5f, 0.48f, 0.12f);
            Renderer::drawBoxAt(side * 7.8f, platY + 0.24f, bz + 1.2f, 0.5f, 0.48f, 0.12f);
        }

        // Overhead hanging station name sign boards & PID housings
        for (float sz : {-24.0f, 0.0f, 28.0f}) {
            Renderer::setMaterial(Color(0.06f, 0.52f, 0.34f, 1.0f), 0.25f, 24.0f);
            Renderer::drawBoxAt(side * 6.4f, platY + 3.45f, sz, 3.6f, 0.78f, 0.18f);
            // Hanger rods to canopy
            Renderer::setMaterial(Color(0.45f, 0.48f, 0.52f, 1.0f), 0.4f, 32.0f);
            Renderer::drawBoxAt(side * 5.0f, platY + 4.8f, sz, 0.08f, 2.2f, 0.08f);
            Renderer::drawBoxAt(side * 7.8f, platY + 4.8f, sz, 0.08f, 2.2f, 0.08f);
        }
    }

    glEndList();
}

void StationBuilder::renderEscalatorSteps(float xCenter, float z0, float y0, float z1, float y1,
                                          float width, float phase) const {
    const int steps = 16;
    Renderer::setMaterial(Color(0.32f, 0.35f, 0.38f, 1.0f), 0.35f, 26.0f);
    for (int i = 0; i < steps; ++i) {
        const float t = (static_cast<float>(i) + phase) / static_cast<float>(steps);
        const float z = MathUtils::lerp(z0, z1, t);
        const float y = MathUtils::lerp(y0, y1, t);
        Renderer::drawBoxAt(xCenter, y + 0.08f, z, width, 0.14f, 0.52f);
    }
}

void StationBuilder::renderDynamicElements(const Station& station, float nightFactor,
                                           const std::string& southEta, const std::string& northEta) const {
    const float concY = Config::CONCOURSE_Y;
    const float platY = Config::PLATFORM_Y;
    const StationData& d = station.getData();

    // 1. Animated escalator steps (street->concourse & concourse->platform)
    const float escPhase = std::fmod(FrameState::get().simTime * 0.85f, 1.0f);
    renderEscalatorSteps(-15.4f, -24.0f, Config::GROUND_Y, -8.0f, concY, 2.7f, escPhase);
    renderEscalatorSteps( 15.4f, -24.0f, Config::GROUND_Y, -8.0f, concY, 2.7f, escPhase);
    renderEscalatorSteps(-7.1f, 4.0f, concY, 20.0f, platY, 2.7f, escPhase);
    renderEscalatorSteps( 7.1f, 4.0f, concY, 20.0f, platY, 2.7f, escPhase);

    // 2. Animated AFC Gate Flaps & Red/Green Status LEDs
    auto drawGateFlaps = [&](const AFCGate& gate, float cx) {
        const float open = gate.getOpenAmount();
        const float flapSlide = open * 0.56f;
        const bool rejected = gate.getRejectFlash() > 0.0f;
        const bool accepted = gate.getAcceptFlash() > 0.0f || open > 0.2f;

        // Status LED
        const Color ledCol = rejected ? Color(1.0f, 0.15f, 0.12f, 1.0f)
                           : (accepted ? Color(0.15f, 1.0f, 0.42f, 1.0f)
                                       : Color(0.95f, 0.65f, 0.15f, 1.0f));
        Renderer::setMaterial(ledCol, 0.2f, 12.0f, ledCol.scaled(0.85f));
        Renderer::drawBoxAt(cx - 1.0f, concY + 1.08f, Config::AFC_LINE_Z_OFFSET - 0.65f, 0.26f, 0.12f, 0.08f);
        Renderer::drawBoxAt(cx + 1.0f, concY + 1.08f, Config::AFC_LINE_Z_OFFSET - 0.65f, 0.26f, 0.12f, 0.08f);
        Renderer::resetEmissive();

        // Motorized acrylic barrier flaps
        Renderer::setMaterial(Color(0.86f, 0.18f, 0.22f, 0.85f), 0.4f, 32.0f);
        Renderer::drawBoxAt(cx - 0.42f - flapSlide, concY + 0.58f, Config::AFC_LINE_Z_OFFSET, 0.72f, 0.68f, 0.06f);
        Renderer::drawBoxAt(cx + 0.42f + flapSlide, concY + 0.58f, Config::AFC_LINE_Z_OFFSET, 0.72f, 0.68f, 0.06f);
    };
    drawGateFlaps(station.getEntryGate(), -2.6f);
    drawGateFlaps(station.getExitGate(),   2.6f);

    // 3. Synchronized Half-Height Platform Screen Doors (PSDs) along both platforms
    auto drawPsdLine = [&](float xEdge, float openAmt) {
        const float doorSlide = openAmt * 1.15f;
        for (int c = 0; c < Config::NUM_COACHES; ++c) {
            const float carCenterZ = (static_cast<float>(c) - 2.5f) * (Config::COACH_LENGTH + Config::COUPLER_GAP);
            // Fixed glass panels between doorways
            Renderer::setMaterial(Color(0.76f, 0.84f, 0.88f, 1.0f), 0.45f, 38.0f);
            Renderer::drawBoxAt(xEdge, platY + 0.72f, carCenterZ - 5.2f, 0.12f, 1.44f, 3.8f);
            Renderer::drawBoxAt(xEdge, platY + 0.72f, carCenterZ,        0.12f, 1.44f, 3.6f);
            Renderer::drawBoxAt(xEdge, platY + 0.72f, carCenterZ + 5.2f, 0.12f, 1.44f, 3.8f);

            // Sliding PSD door leaves at +/- 2.6m of each coach
            Renderer::setMaterial(Color(0.08f, 0.54f, 0.36f, 1.0f), 0.35f, 30.0f);
            for (float dz : {-2.6f, 2.6f}) {
                Renderer::drawBoxAt(xEdge, platY + 0.70f, carCenterZ + dz - 0.55f - doorSlide, 0.10f, 1.38f, 1.05f);
                Renderer::drawBoxAt(xEdge, platY + 0.70f, carCenterZ + dz + 0.55f + doorSlide, 0.10f, 1.38f, 1.05f);
            }
        }
    };
    drawPsdLine(-Config::PLATFORM_INNER_X, station.getSouthPsdOpen());
    drawPsdLine( Config::PLATFORM_INNER_X, station.getNorthPsdOpen());

    // 4. Illuminated Canopy & Concourse LED Strips (glow softly at sunset & night)
    const float glow = 0.25f + 0.75f * nightFactor;
    Renderer::setMaterial(Color(1.0f, 0.97f, 0.88f, 1.0f), 0.1f, 8.0f,
                          Color(0.95f * glow, 0.92f * glow, 0.80f * glow, 1.0f));
    for (float lz = -36.0f; lz <= 36.1f; lz += 18.0f) {
        Renderer::drawBoxAt(-6.2f, Config::CANOPY_ROOF_Y - 0.25f, lz, 0.35f, 0.12f, 7.5f);
        Renderer::drawBoxAt( 6.2f, Config::CANOPY_ROOF_Y - 0.25f, lz, 0.35f, 0.12f, 7.5f);
    }
    for (float lz = -18.0f; lz <= 18.1f; lz += 12.0f) {
        Renderer::drawBoxAt(0.0f, Config::VIADUCT_DECK_Y - 1.95f, lz, 8.5f, 0.10f, 0.35f);
    }
    Renderer::resetEmissive();

    // 5. Iconic Giant Green-and-White Dhaka Metro Exterior Station Signboards (both sides)
    const float signEm = 0.20f + 0.55f * nightFactor;
    Renderer::setMaterial(Color(0.03f, 0.52f, 0.32f, 1.0f), 0.25f, 24.0f,
                          Color(0.02f * signEm, 0.38f * signEm, 0.22f * signEm, 1.0f));
    Renderer::drawBoxAt(-Config::PLATFORM_OUTER_X - 0.45f, Config::CANOPY_ROOF_Y - 0.45f, 0.0f, 0.22f, 1.35f, 92.0f);
    Renderer::drawBoxAt( Config::PLATFORM_OUTER_X + 0.45f, Config::CANOPY_ROOF_Y - 0.45f, 0.0f, 0.22f, 1.35f, 92.0f);
    // Crisp red Bangladesh accent trim along bottom of station sign fascia
    Renderer::setMaterial(Color(0.86f, 0.14f, 0.16f, 1.0f), 0.25f, 24.0f,
                          Color(0.45f * signEm, 0.06f * signEm, 0.08f * signEm, 1.0f));
    Renderer::drawBoxAt(-Config::PLATFORM_OUTER_X - 0.48f, Config::CANOPY_ROOF_Y - 1.22f, 0.0f, 0.24f, 0.22f, 92.0f);
    Renderer::drawBoxAt( Config::PLATFORM_OUTER_X + 0.48f, Config::CANOPY_ROOF_Y - 1.22f, 0.0f, 0.24f, 0.22f, 92.0f);
    Renderer::resetEmissive();

    // High-visibility 3D station titles on street entrance, outer canopy, and both platforms
    const std::string title = "MRT-6 | " + std::to_string(d.id) + ". " + d.name + " (" + d.code + ")";
    Renderer::drawText3D(Vec3(-15.8f, 4.45f, -26.2f), title, Color(1.0f, 1.0f, 1.0f, 1.0f), GLUT_BITMAP_HELVETICA_18);
    Renderer::drawText3D(Vec3(-Config::PLATFORM_OUTER_X - 1.4f, Config::CANOPY_ROOF_Y + 0.65f, 0.0f),
                         title, Color(1.0f, 0.98f, 0.85f, 1.0f), GLUT_BITMAP_HELVETICA_18);
    Renderer::drawText3D(Vec3( Config::PLATFORM_OUTER_X + 1.4f, Config::CANOPY_ROOF_Y + 0.65f, 0.0f),
                         title, Color(1.0f, 0.98f, 0.85f, 1.0f), GLUT_BITMAP_HELVETICA_18);
    Renderer::drawText3D(Vec3(-7.6f, concY + 2.5f, -13.1f), "TVM / RAPID PASS [E]", Color(0.5f, 1.0f, 0.85f, 1.0f));
    Renderer::drawText3D(Vec3(-3.4f, concY + 1.85f, Config::AFC_LINE_Z_OFFSET), "ENTRY AFC [E]", Color(0.4f, 1.0f, 0.5f, 1.0f));
    Renderer::drawText3D(Vec3( 1.9f, concY + 1.85f, Config::AFC_LINE_Z_OFFSET), "EXIT AFC [E]", Color(1.0f, 0.78f, 0.35f, 1.0f));
    Renderer::drawText3D(Vec3(-8.4f, platY + 3.55f, 0.0f), d.name + "  |  To Motijheel: " + southEta,
                         Color(1.0f, 0.96f, 0.75f, 1.0f), GLUT_BITMAP_HELVETICA_12);
    Renderer::drawText3D(Vec3( 4.6f, platY + 3.55f, 0.0f), d.name + "  |  To Uttara North: " + northEta,
                         Color(1.0f, 0.96f, 0.75f, 1.0f), GLUT_BITMAP_HELVETICA_12);
}

void StationBuilder::renderStation(const Station& station, bool detailed, float nightFactor,
                                   const std::string& southEta, const std::string& northEta) const {
    const float z = station.getZ();
    if (!Renderer::boxInFrustum(-18.0f, 0.0f, z - 56.0f, 18.0f, Config::CANOPY_ROOF_Y + 3.0f, z + 56.0f)) {
        return;
    }

    glPushMatrix();
    glTranslatef(0.0f, 0.0f, z);
    glCallList(exteriorList_);
    if (detailed) {
        glCallList(interiorList_);
        renderDynamicElements(station, nightFactor, southEta, northEta);
    } else {
        // Distant LOD: green & red Dhaka Metro fascia + floating station name badge (so ALL 16 stations are readable!)
        Renderer::setMaterial(Color(0.03f, 0.52f, 0.32f, 1.0f), 0.2f, 20.0f);
        Renderer::drawBoxAt(-Config::PLATFORM_OUTER_X - 0.45f, Config::CANOPY_ROOF_Y - 0.45f, 0.0f, 0.22f, 1.35f, 92.0f);
        Renderer::drawBoxAt( Config::PLATFORM_OUTER_X + 0.45f, Config::CANOPY_ROOF_Y - 0.45f, 0.0f, 0.22f, 1.35f, 92.0f);
        Renderer::setMaterial(Color(0.86f, 0.14f, 0.16f, 1.0f), 0.2f, 20.0f);
        Renderer::drawBoxAt(-Config::PLATFORM_OUTER_X - 0.48f, Config::CANOPY_ROOF_Y - 1.22f, 0.0f, 0.24f, 0.22f, 92.0f);
        Renderer::drawBoxAt( Config::PLATFORM_OUTER_X + 0.48f, Config::CANOPY_ROOF_Y - 1.22f, 0.0f, 0.24f, 0.22f, 92.0f);
        const auto& sd = station.getData();
        Renderer::drawText3D(Vec3(0.0f, Config::CANOPY_ROOF_Y + 2.8f, 0.0f),
                             std::to_string(sd.id) + ". " + sd.name, Color(0.95f, 1.0f, 0.85f, 1.0f),
                             GLUT_BITMAP_HELVETICA_18);
    }
    glPopMatrix();
}
