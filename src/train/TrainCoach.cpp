#include "train/TrainCoach.h"

#include <cmath>

#include "core/Config.h"
#include "core/GLHeaders.h"
#include "render/Renderer.h"

TrainCoach::~TrainCoach() { shutdown(); }

void TrainCoach::initialize() {
    shutdown();
    buildSharedBodyList();
}

void TrainCoach::shutdown() {
    if (bodyList_) {
        glDeleteLists(bodyList_, 1);
        bodyList_ = 0;
    }
}

void TrainCoach::buildSharedBodyList() {
    bodyList_ = glGenLists(1);
    glNewList(bodyList_, GL_COMPILE);

    const float L = Config::COACH_LENGTH;
    const float W = Config::COACH_WIDTH;
    const float H = Config::COACH_HEIGHT;
    const float halfW = W * 0.5f;
    const float halfL = L * 0.5f;

    // 1. Underframe chassis, VVVF inverter equipment boxes & non-slip interior floor
    Renderer::setMaterial(Color(0.20f, 0.22f, 0.25f, 1.0f), 0.3f, 22.0f);
    Renderer::drawBoxAt(0.0f, -0.28f, 0.0f, W - 0.14f, 0.44f, L - 0.12f);
    // Side underbody traction equipment cabinets (authentic metro under-car silhouette)
    Renderer::setMaterial(Color(0.32f, 0.35f, 0.38f, 1.0f), 0.35f, 26.0f);
    Renderer::drawBoxAt(-halfW + 0.34f, -0.46f,  0.0f, 0.55f, 0.42f, 4.6f);
    Renderer::drawBoxAt( halfW - 0.34f, -0.46f,  0.0f, 0.55f, 0.42f, 4.6f);
    Renderer::drawBoxAt(0.0f, -0.44f, -2.6f, 1.6f, 0.36f, 1.5f);
    Renderer::drawBoxAt(0.0f, -0.44f,  2.6f, 1.6f, 0.36f, 1.5f);

    // Interior floor
    Renderer::setMaterial(Color(0.74f, 0.77f, 0.80f, 1.0f), 0.18f, 16.0f);
    Renderer::drawBoxAt(0.0f, -0.02f, 0.0f, W - 0.22f, 0.06f, L - 0.18f);

    // 2. Curved Beveled Stainless-Steel Metro Roof & Streamlined Roof HVAC Fairings
    Renderer::setMaterial(Color(0.90f, 0.93f, 0.96f, 1.0f), 0.55f, 48.0f);
    Renderer::drawBoxAt(0.0f, H - 0.16f, 0.0f, W - 0.08f, 0.22f, L);
    Renderer::drawBoxAt(0.0f, H + 0.02f, 0.0f, W - 0.42f, 0.18f, L - 0.15f);
    Renderer::drawBoxAt(0.0f, H + 0.16f, 0.0f, W - 0.95f, 0.12f, L - 0.30f);

    // Low-profile white/silver HVAC shrouds along roof spine (Kawasaki-Mitsubishi style)
    Renderer::setMaterial(Color(0.84f, 0.87f, 0.90f, 1.0f), 0.45f, 36.0f);
    Renderer::drawBoxAt(0.0f, H + 0.34f, -3.3f, 1.68f, 0.28f, 3.6f);
    Renderer::drawBoxAt(0.0f, H + 0.34f,  3.3f, 1.68f, 0.28f, 3.6f);
    Renderer::setMaterial(Color(0.24f, 0.27f, 0.30f, 1.0f), 0.2f, 16.0f);
    Renderer::drawBoxAt(0.0f, H + 0.49f, -3.3f, 1.25f, 0.03f, 2.8f);
    Renderer::drawBoxAt(0.0f, H + 0.49f,  3.3f, 1.25f, 0.03f, 2.8f);

    // 3. Sidewalls with REAL open panoramic windows & doorway openings (doorways at z = +/-2.6, width 1.9 m)
    struct WallSeg { float z0, z1; };
    const WallSeg segs[3] = {{-halfL, -3.65f}, {-1.55f, 1.55f}, {3.65f, halfL}};

    for (float side : {-1.0f, 1.0f}) {
        const float xWall = side * (halfW - 0.07f);
        const float xStripe = side * (halfW + 0.012f);

        // Brushed stainless-steel upper header panel above windows & doors
        Renderer::setMaterial(Color(0.92f, 0.94f, 0.97f, 1.0f), 0.65f, 56.0f);
        Renderer::drawBoxAt(xWall, 2.74f, 0.0f, 0.14f, 0.94f, L);

        // Signature Dhaka MRT Line-6 continuous emerald-green top band + thin crimson accent
        Renderer::setMaterial(Color(0.02f, 0.52f, 0.32f, 1.0f), 0.45f, 36.0f);
        Renderer::drawBoxAt(xStripe, 2.52f, 0.0f, 0.028f, 0.26f, L - 0.06f);
        Renderer::setMaterial(Color(0.86f, 0.12f, 0.16f, 1.0f), 0.45f, 36.0f);
        Renderer::drawBoxAt(xStripe, 2.34f, 0.0f, 0.028f, 0.09f, L - 0.06f);

        for (const auto& s : segs) {
            const float len = s.z1 - s.z0;
            const float cz = (s.z0 + s.z1) * 0.5f;

            // Brushed stainless-steel lower side body
            Renderer::setMaterial(Color(0.90f, 0.93f, 0.96f, 1.0f), 0.65f, 56.0f);
            Renderer::drawBoxAt(xWall, 0.51f, cz, 0.14f, 1.02f, len);

            // Authentic Dhaka Metro bold red + green waist livery stripes
            Renderer::setMaterial(Color(0.86f, 0.12f, 0.16f, 1.0f), 0.45f, 36.0f);
            Renderer::drawBoxAt(xStripe, 0.86f, cz, 0.028f, 0.17f, len - 0.04f);
            Renderer::setMaterial(Color(0.02f, 0.54f, 0.33f, 1.0f), 0.45f, 36.0f);
            Renderer::drawBoxAt(xStripe, 0.60f, cz, 0.028f, 0.24f, len - 0.04f);

            // Gloss-black Japanese metro window-pillar mask around real see-through panoramic windows
            Renderer::setMaterial(Color(0.11f, 0.14f, 0.18f, 1.0f), 0.65f, 52.0f);
            Renderer::drawBoxAt(xWall, 1.63f, s.z0 + 0.16f, 0.14f, 1.24f, 0.30f);
            Renderer::drawBoxAt(xWall, 1.63f, s.z1 - 0.16f, 0.14f, 1.24f, 0.30f);
            Renderer::drawBoxAt(xStripe, 1.06f, cz, 0.025f, 0.10f, len);
            Renderer::drawBoxAt(xStripe, 2.22f, cz, 0.025f, 0.10f, len);
        }

        // Longitudinal stainless-steel & green interior bench seating
        for (const auto& s : segs) {
            const float len = (s.z1 - s.z0) - 0.25f;
            const float cz = (s.z0 + s.z1) * 0.5f;
            const bool priority = std::fabs(cz) > 4.0f;
            Renderer::setMaterial(priority ? Color(0.90f, 0.44f, 0.14f, 1.0f) : Color(0.14f, 0.56f, 0.44f, 1.0f),
                                  0.38f, 28.0f);
            Renderer::drawBoxAt(side * (halfW - 0.38f), 0.46f, cz, 0.46f, 0.09f, len);
            Renderer::drawBoxAt(side * (halfW - 0.18f), 0.78f, cz, 0.08f, 0.58f, len);
            Renderer::setMaterial(Color(0.72f, 0.76f, 0.80f, 1.0f), 0.55f, 42.0f);
            Renderer::drawBoxAt(side * (halfW - 0.36f), 0.23f, cz, 0.38f, 0.42f, len - 0.2f);
        }

        // Overhead stainless grab bars + hanging hand straps + vertical stanchions
        Renderer::setMaterial(Color(0.84f, 0.88f, 0.92f, 1.0f), 0.75f, 60.0f);
        Renderer::drawBoxAt(side * 0.62f, 2.24f, 0.0f, 0.045f, 0.045f, L - 1.4f);
        for (float hz = -5.6f; hz <= 5.61f; hz += 1.4f) {
            Renderer::drawBoxAt(side * 0.62f, 2.04f, hz, 0.028f, 0.34f, 0.028f);
            Renderer::setMaterial(Color(0.96f, 0.96f, 0.96f, 1.0f), 0.2f, 14.0f);
            Renderer::drawBoxAt(side * 0.62f, 1.85f, hz, 0.10f, 0.12f, 0.03f);
            Renderer::setMaterial(Color(0.84f, 0.88f, 0.92f, 1.0f), 0.75f, 60.0f);
        }
        for (float pz : {-3.6f, -1.6f, 1.6f, 3.6f}) {
            Renderer::drawBoxAt(side * 0.68f, 1.52f, pz, 0.055f, 3.0f, 0.055f);
        }
    }

    // Open walkthrough gangway end bulkheads + dark pleated bellows between coaches
    Renderer::setMaterial(Color(0.86f, 0.89f, 0.92f, 1.0f), 0.35f, 26.0f);
    for (float zEnd : {-halfL + 0.08f, halfL - 0.08f}) {
        Renderer::drawBoxAt(-1.05f, 1.6f, zEnd, 0.78f, 3.2f, 0.14f);
        Renderer::drawBoxAt( 1.05f, 1.6f, zEnd, 0.78f, 3.2f, 0.14f);
        Renderer::drawBoxAt( 0.0f,  2.75f, zEnd, 1.35f, 0.9f, 0.14f);
    }
    Renderer::setMaterial(Color(0.18f, 0.20f, 0.23f, 1.0f), 0.15f, 12.0f);
    Renderer::drawBoxAt(0.0f, 1.38f, -halfL - Config::COUPLER_GAP * 0.5f, 1.85f, 2.75f, Config::COUPLER_GAP + 0.08f);

    glEndList();
}

void TrainCoach::drawCabEnd(float zSign, bool isHeadlight, float nightFactor) const {
    const float z0 = zSign * (Config::COACH_LENGTH * 0.5f);
    const float halfW = Config::COACH_WIDTH * 0.5f;
    const float H = Config::COACH_HEIGHT;

    // Sleek raked aerodynamic Dhaka Metro Rail (Kawasaki-Mitsubishi) nose cone!
    const float zLow = z0 + zSign * 1.15f;   // protruding aerodynamic lower front nose
    const float zMid = z0 + zSign * 0.96f;   // windshield base
    const float zTop = z0 + zSign * 0.38f;   // swept-back upper roof brow

    auto drawSlopedPrism = [&](float y0, float y1, float za0, float za1, float w0, float w1, const Color& col, float spec) {
        Renderer::setMaterial(col, spec, 48.0f);
        const float x0 = w0 * 0.5f, x1 = w1 * 0.5f;
        glBegin(GL_QUADS);
        // Sloped front face
        glNormal3f(0.0f, 0.35f, zSign * 0.93f);
        glVertex3f(-x0, y0, za0); glVertex3f(x0, y0, za0);
        glVertex3f( x1, y1, za1); glVertex3f(-x1, y1, za1);
        // Left side fairing
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glVertex3f(-halfW, y0, z0);  glVertex3f(-x0, y0, za0);
        glVertex3f(-x1, y1, za1);    glVertex3f(-halfW, y1, z0);
        // Right side fairing
        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(x0, y0, za0);     glVertex3f(halfW, y0, z0);
        glVertex3f(halfW, y1, z0);   glVertex3f(x1, y1, za1);
        // Top cap
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(-halfW, y1, z0);  glVertex3f(halfW, y1, z0);
        glVertex3f(x1, y1, za1);     glVertex3f(-x1, y1, za1);
        glEnd();
    };

    // Lower bumper skirt & cowcatcher + Scharfenberg coupler
    drawSlopedPrism(-0.32f, 0.25f, z0 + zSign * 0.92f, zLow, Config::COACH_WIDTH - 0.30f, Config::COACH_WIDTH - 0.14f,
                    Color(0.22f, 0.25f, 0.28f, 1.0f), 0.35f);
    // Lower white aerodynamic front apron
    drawSlopedPrism(0.25f, 1.18f, zLow, zMid, Config::COACH_WIDTH - 0.14f, Config::COACH_WIDTH - 0.18f,
                    Color(0.95f, 0.97f, 0.98f, 1.0f), 0.65f);
    // Raked glossy black panoramic windshield visor
    drawSlopedPrism(1.18f, 2.52f, zMid, z0 + zSign * 0.56f, Config::COACH_WIDTH - 0.18f, Config::COACH_WIDTH - 0.26f,
                    Color(0.08f, 0.12f, 0.18f, 1.0f), 0.85f);
    // Swept aerodynamic upper white roof forehead
    drawSlopedPrism(2.52f, H + 0.06f, z0 + zSign * 0.56f, zTop, Config::COACH_WIDTH - 0.26f, Config::COACH_WIDTH - 0.60f,
                    Color(0.95f, 0.97f, 0.98f, 1.0f), 0.65f);

    // Coupler protrusion
    Renderer::setMaterial(Color(0.18f, 0.20f, 0.22f, 1.0f), 0.4f, 28.0f);
    Renderer::drawBoxAt(0.0f, -0.18f, zLow + zSign * 0.18f, 0.42f, 0.26f, 0.38f);

    // Iconic Dhaka MRT Line-6 Red & Green Front Nose Stripes
    Renderer::setMaterial(Color(0.88f, 0.12f, 0.16f, 1.0f), 0.45f, 36.0f);
    Renderer::drawBoxAt(0.0f, 0.98f, zMid + zSign * 0.06f, Config::COACH_WIDTH - 0.22f, 0.20f, 0.06f);
    Renderer::setMaterial(Color(0.02f, 0.56f, 0.34f, 1.0f), 0.45f, 36.0f);
    Renderer::drawBoxAt(0.0f, 0.72f, zMid + zSign * 0.10f, Config::COACH_WIDTH - 0.20f, 0.26f, 0.06f);

    // Glowing Amber Front Destination LED Board (inside top of windshield)
    Renderer::setMaterial(Color(1.0f, 0.72f, 0.14f, 1.0f), 0.2f, 12.0f, Color(0.92f, 0.58f, 0.08f, 1.0f));
    Renderer::drawBoxAt(0.0f, 2.34f, z0 + zSign * 0.63f, 1.52f, 0.24f, 0.05f);

    // Bright LED Headlights (white) or Taillights (crimson) recessed in black bezels
    const float emScale = isHeadlight ? (0.75f + 0.25f * nightFactor) : 0.90f;
    const Color lampCol = isHeadlight ? Color(1.0f, 0.98f, 0.88f, 1.0f) : Color(1.0f, 0.12f, 0.10f, 1.0f);
    Renderer::setMaterial(lampCol, 0.2f, 16.0f, lampCol.scaled(emScale));
    Renderer::drawBoxAt(-0.96f, 0.45f, zLow - zSign * 0.03f, 0.46f, 0.22f, 0.08f);
    Renderer::drawBoxAt( 0.96f, 0.45f, zLow - zSign * 0.03f, 0.46f, 0.22f, 0.08f);
    Renderer::resetEmissive();
}

void TrainCoach::drawSlidingDoors(float xSide, float openAmt) const {
    const float slide = openAmt * 0.92f;
    for (float dz : {-2.6f, 2.6f}) {
        for (float leaf : {-1.0f, 1.0f}) {
            const float z = dz + leaf * (0.48f + slide);
            Renderer::setMaterial(Color(0.88f, 0.92f, 0.95f, 1.0f), 0.65f, 52.0f);
            Renderer::drawBoxAt(xSide, 0.52f, z, 0.08f, 1.04f, 0.92f);
            // Continuous red/green stripe across closed sliding doors
            const float xs = xSide + (xSide > 0 ? 0.048f : -0.048f);
            Renderer::setMaterial(Color(0.86f, 0.12f, 0.16f, 1.0f), 0.4f, 32.0f);
            Renderer::drawBoxAt(xs, 0.86f, z, 0.02f, 0.17f, 0.88f);
            Renderer::setMaterial(Color(0.02f, 0.54f, 0.33f, 1.0f), 0.4f, 32.0f);
            Renderer::drawBoxAt(xs, 0.60f, z, 0.02f, 0.24f, 0.88f);

            // Tinted upper door window pane
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            Renderer::setMaterial(Color(0.22f, 0.42f, 0.55f, 0.38f), 0.7f, 52.0f);
            Renderer::drawBoxAt(xSide, 1.62f, z, 0.05f, 1.18f, 0.78f);
            glDisable(GL_BLEND);
        }
    }
}

void TrainCoach::drawBogie(float zOffset, float wheelAngleDeg) const {
    const float yAxle = -(Config::TRAIN_FLOOR_Y - Config::RAIL_TOP_Y) + Config::WHEEL_RADIUS;
    const float halfG = Config::TRACK_GAUGE * 0.5f;

    glPushMatrix();
    glTranslatef(0.0f, yAxle, zOffset);
    Renderer::setMaterial(Color(0.20f, 0.22f, 0.25f, 1.0f), 0.35f, 26.0f);
    Renderer::drawBoxAt(0.0f, 0.06f, 0.0f, 2.05f, 0.34f, 2.45f);

    for (float az : {-0.95f, 0.95f}) {
        Renderer::drawBoxAt(0.0f, 0.0f, az, 1.72f, 0.14f, 0.14f);
        for (float wx : {-halfG, halfG}) {
            glPushMatrix();
            glTranslatef(wx, 0.0f, az);
            glRotatef(wheelAngleDeg, 1.0f, 0.0f, 0.0f);
            Renderer::setMaterial(Color(0.40f, 0.44f, 0.48f, 1.0f), 0.65f, 52.0f);
            glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
            Renderer::drawCylinder(Config::WHEEL_RADIUS, Config::WHEEL_RADIUS, 0.14f, 12);
            glPopMatrix();
        }
    }
    glPopMatrix();
}

void TrainCoach::drawPantograph() const {
    const float roofTop = Config::COACH_HEIGHT + 0.22f;
    const float wireLocalY = Config::CATENARY_WIRE_Y - Config::TRAIN_FLOOR_Y;
    const float midY = (roofTop + wireLocalY) * 0.5f;

    Renderer::setMaterial(Color(0.76f, 0.20f, 0.18f, 1.0f), 0.45f, 36.0f);
    Renderer::drawBoxAt(0.0f, roofTop + 0.08f, 0.0f, 1.25f, 0.16f, 1.15f);
    glPushMatrix();
    glTranslatef(0.0f, (roofTop + midY) * 0.5f, 0.35f);
    glRotatef(-36.0f, 1.0f, 0.0f, 0.0f);
    Renderer::drawBox(0.09f, 0.09f, 1.15f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, (midY + wireLocalY) * 0.5f, 0.35f);
    glRotatef(36.0f, 1.0f, 0.0f, 0.0f);
    Renderer::drawBox(0.09f, 0.09f, 1.15f);
    glPopMatrix();

    Renderer::setMaterial(Color(0.28f, 0.30f, 0.34f, 1.0f), 0.55f, 40.0f);
    Renderer::drawBoxAt(0.0f, wireLocalY - 0.03f, 0.0f, 1.55f, 0.08f, 0.18f);
}

void TrainCoach::drawNpcSilhouettes(int carIndex) const {
    const float seatZ[4] = {-5.4f, -0.5f, 0.8f, 5.2f};
    for (int i = 0; i < 4; ++i) {
        if (((carIndex + i) & 1) == 0 && i == 2) continue;
        const float side = (i % 2 == 0) ? -1.0f : 1.0f;
        const float x = side * (Config::COACH_WIDTH * 0.5f - 0.42f);
        const float z = seatZ[i];
        const float h = MathUtils::hash01(carIndex, i, 55);
        const Color shirt(0.22f + 0.55f * h, 0.30f + 0.40f * MathUtils::hash01(carIndex, i, 66),
                          0.35f + 0.45f * MathUtils::hash01(carIndex, i, 77), 1.0f);
        Renderer::setMaterial(shirt, 0.15f, 12.0f);
        Renderer::drawBoxAt(x, 0.86f, z, 0.34f, 0.54f, 0.38f);
        Renderer::setMaterial(Color(0.78f, 0.62f, 0.50f, 1.0f), 0.15f, 12.0f);
        glPushMatrix();
        glTranslatef(x, 1.30f, z);
        Renderer::drawSphere(0.14f, 8, 6);
        glPopMatrix();
    }
}

void TrainCoach::renderCoach(int carIndex, bool isFrontCab, bool isRearCab, bool hasPantograph,
                             float leftDoorOpen, float rightDoorOpen, float wheelAngleDeg,
                             float nightFactor, bool showInteriorText,
                             const std::string& destinationLabel,
                             const std::string& nextStationLabel) const {
    glCallList(bodyList_);

    // Bright interior ceiling LED strips
    const float ceilEm = 0.55f + 0.45f * nightFactor;
    Renderer::setMaterial(Color(0.98f, 0.99f, 1.0f, 1.0f), 0.1f, 8.0f,
                          Color(ceilEm, ceilEm, ceilEm * 0.96f, 1.0f));
    Renderer::drawBoxAt(-0.48f, Config::COACH_HEIGHT - 0.25f, 0.0f, 0.14f, 0.05f, Config::COACH_LENGTH - 1.2f);
    Renderer::drawBoxAt( 0.48f, Config::COACH_HEIGHT - 0.25f, 0.0f, 0.14f, 0.05f, Config::COACH_LENGTH - 1.2f);
    Renderer::resetEmissive();

    drawSlidingDoors(-Config::COACH_WIDTH * 0.5f + 0.02f, leftDoorOpen);
    drawSlidingDoors( Config::COACH_WIDTH * 0.5f - 0.02f, rightDoorOpen);

    if (isFrontCab) drawCabEnd( 1.0f, true, nightFactor);
    if (isRearCab)  drawCabEnd(-1.0f, false, nightFactor);
    if (hasPantograph) drawPantograph();

    drawBogie(-4.5f, wheelAngleDeg);
    drawBogie( 4.5f, wheelAngleDeg);
    drawNpcSilhouettes(carIndex);

    if (showInteriorText && (carIndex == 2 || carIndex == 3)) {
        Renderer::drawText3D(Vec3(-1.30f, 2.38f, 2.6f), "BOUND FOR: " + destinationLabel + " | NEXT: " + nextStationLabel,
                             Color(0.35f, 1.0f, 0.65f, 1.0f));
    }
}
