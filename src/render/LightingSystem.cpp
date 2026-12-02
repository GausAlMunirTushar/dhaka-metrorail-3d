#include "render/LightingSystem.h"

#include <cmath>

#include "core/Config.h"
#include "core/GLHeaders.h"

void LightingSystem::initialize() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);
    reset();
}

void LightingSystem::reset() {
    targetMode_ = TimeOfDay::DAY;
    nightFactor_ = 0.0f;
    sunsetFactor_ = 0.0f;
}

void LightingSystem::setMode(TimeOfDay mode) { targetMode_ = mode; }

void LightingSystem::cycleMode() {
    if (targetMode_ == TimeOfDay::DAY) targetMode_ = TimeOfDay::SUNSET;
    else if (targetMode_ == TimeOfDay::SUNSET) targetMode_ = TimeOfDay::NIGHT;
    else targetMode_ = TimeOfDay::DAY;
}

void LightingSystem::snapToTarget() {
    nightFactor_ = (targetMode_ == TimeOfDay::NIGHT) ? 1.0f : (targetMode_ == TimeOfDay::SUNSET ? 0.35f : 0.0f);
    sunsetFactor_ = (targetMode_ == TimeOfDay::SUNSET) ? 1.0f : 0.0f;
}

void LightingSystem::update(float dt) {
    const float targetNight = (targetMode_ == TimeOfDay::NIGHT) ? 1.0f : (targetMode_ == TimeOfDay::SUNSET ? 0.35f : 0.0f);
    const float targetSunset = (targetMode_ == TimeOfDay::SUNSET) ? 1.0f : 0.0f;
    const float rate = 1.0f - std::exp(-2.2f * dt);
    nightFactor_ += (targetNight - nightFactor_) * rate;
    sunsetFactor_ += (targetSunset - sunsetFactor_) * rate;
}

const char* LightingSystem::getModeName() const {
    switch (targetMode_) {
        case TimeOfDay::DAY: return "DAY";
        case TimeOfDay::SUNSET: return "GOLDEN SUNSET";
        case TimeOfDay::NIGHT: return "DHAKA NIGHT";
    }
    return "DAY";
}

Color LightingSystem::getSkyColor() const {
    const Color daySky(0.54f, 0.76f, 0.94f, 1.0f);
    const Color sunsetSky(0.86f, 0.50f, 0.32f, 1.0f);
    const Color nightSky(0.04f, 0.06f, 0.13f, 1.0f);
    Color c = Color::lerp(daySky, nightSky, nightFactor_);
    c = Color::lerp(c, sunsetSky, sunsetFactor_ * 0.85f);
    return c;
}

void LightingSystem::apply(const Vec3& focusStationPos, const Vec3& trainHeadPos, const Vec3& trainHeadDir) const {
    const Color sky = getSkyColor();
    glClearColor(sky.r, sky.g, sky.b, 1.0f);

    // Global ambient
    const float ambR = MathUtils::lerp(0.36f, 0.11f, nightFactor_) + 0.08f * sunsetFactor_;
    const float ambG = MathUtils::lerp(0.38f, 0.12f, nightFactor_) + 0.02f * sunsetFactor_;
    const float ambB = MathUtils::lerp(0.42f, 0.18f, nightFactor_) - 0.04f * sunsetFactor_;
    const GLfloat globalAmb[4] = {ambR, ambG, ambB, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmb);

    // GL_LIGHT0: Sun / Sunset / Moon directional light
    const float sunY = MathUtils::lerp(0.82f, 0.24f, sunsetFactor_);
    const GLfloat sunPos[4] = {0.48f, sunY, -0.35f, 0.0f};
    const Color dayDiff(0.98f, 0.96f, 0.90f, 1.0f);
    const Color sunDiff(1.00f, 0.68f, 0.40f, 1.0f);
    const Color moonDiff(0.24f, 0.30f, 0.45f, 1.0f);
    Color diff = Color::lerp(dayDiff, moonDiff, nightFactor_);
    diff = Color::lerp(diff, sunDiff, sunsetFactor_ * 0.85f);

    const GLfloat l0Amb[4] = {0.10f, 0.10f, 0.12f, 1.0f};
    const GLfloat l0Diff[4] = {diff.r, diff.g, diff.b, 1.0f};
    const GLfloat l0Spec[4] = {diff.r * 0.5f, diff.g * 0.5f, diff.b * 0.5f, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, sunPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, l0Amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, l0Diff);
    glLightfv(GL_LIGHT0, GL_SPECULAR, l0Spec);

    // GL_LIGHT1 & GL_LIGHT2: Warm station concourse & platform canopy point lights
    const float lampStrength = 0.28f + 0.72f * MathUtils::clamp(nightFactor_ + 0.45f * sunsetFactor_, 0.0f, 1.0f);
    const GLfloat concoursePos[4] = {focusStationPos.x, Config::CONCOURSE_Y + 4.2f, focusStationPos.z, 1.0f};
    const GLfloat platformPos[4] = {focusStationPos.x, Config::CANOPY_ROOF_Y - 1.2f, focusStationPos.z, 1.0f};
    const GLfloat warmDiff[4] = {0.95f * lampStrength, 0.88f * lampStrength, 0.72f * lampStrength, 1.0f};
    const GLfloat zeroAmb[4] = {0.0f, 0.0f, 0.0f, 1.0f};

    glEnable(GL_LIGHT1);
    glLightfv(GL_LIGHT1, GL_POSITION, concoursePos);
    glLightfv(GL_LIGHT1, GL_AMBIENT, zeroAmb);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, warmDiff);
    glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.022f);
    glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.0012f);

    glEnable(GL_LIGHT2);
    glLightfv(GL_LIGHT2, GL_POSITION, platformPos);
    glLightfv(GL_LIGHT2, GL_AMBIENT, zeroAmb);
    glLightfv(GL_LIGHT2, GL_DIFFUSE, warmDiff);
    glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT2, GL_LINEAR_ATTENUATION, 0.015f);
    glLightf(GL_LIGHT2, GL_QUADRATIC_ATTENUATION, 0.0006f);

    // GL_LIGHT3: Active Metro Train LED Headlight spotlight
    if (nightFactor_ > 0.15f) {
        glEnable(GL_LIGHT3);
        const GLfloat hPos[4] = {trainHeadPos.x, trainHeadPos.y + 1.8f, trainHeadPos.z, 1.0f};
        const GLfloat hDir[3] = {trainHeadDir.x, -0.08f, trainHeadDir.z};
        const GLfloat hDiff[4] = {1.0f * nightFactor_, 0.96f * nightFactor_, 0.85f * nightFactor_, 1.0f};
        glLightfv(GL_LIGHT3, GL_POSITION, hPos);
        glLightfv(GL_LIGHT3, GL_SPOT_DIRECTION, hDir);
        glLightf(GL_LIGHT3, GL_SPOT_CUTOFF, 34.0f);
        glLightf(GL_LIGHT3, GL_SPOT_EXPONENT, 12.0f);
        glLightfv(GL_LIGHT3, GL_DIFFUSE, hDiff);
        glLightf(GL_LIGHT3, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(GL_LIGHT3, GL_LINEAR_ATTENUATION, 0.014f);
    } else {
        glDisable(GL_LIGHT3);
    }

    // Distance atmospheric fog (Dhaka horizon haze)
    glEnable(GL_FOG);
    const GLfloat fogColor[4] = {sky.r, sky.g, sky.b, 1.0f};
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogf(GL_FOG_START, 380.0f);
    glFogf(GL_FOG_END, 1450.0f);
}

void LightingSystem::renderSky(const Vec3& cameraPos) const {
    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glDepthMask(GL_FALSE);

    const Color horizon = getSkyColor();
    const Color zenith = Color::lerp(
        Color::lerp(Color(0.22f, 0.48f, 0.84f, 1.0f), Color(0.01f, 0.02f, 0.07f, 1.0f), nightFactor_),
        Color(0.26f, 0.22f, 0.46f, 1.0f), sunsetFactor_ * 0.75f);

    glPushMatrix();
    glTranslatef(cameraPos.x, cameraPos.y - 30.0f, cameraPos.z);

    // Smooth gradient sky dome (2 rings)
    const float R = 1800.0f;
    const int slices = 24;
    auto ring = [&](float y0, float r0, const Color& c0, float y1, float r1, const Color& c1) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= slices; ++i) {
            const float a = 2.0f * MathUtils::PI * static_cast<float>(i) / static_cast<float>(slices);
            const float ca = std::cos(a), sa = std::sin(a);
            glColor3f(c0.r, c0.g, c0.b);
            glVertex3f(r0 * ca, y0, r0 * sa);
            glColor3f(c1.r, c1.g, c1.b);
            glVertex3f(r1 * ca, y1, r1 * sa);
        }
        glEnd();
    };
    const Color mid = Color::lerp(horizon, zenith, 0.48f);
    ring(-80.0f, R, horizon, 320.0f, R * 0.92f, mid);
    ring(320.0f, R * 0.92f, mid, 1100.0f, 80.0f, zenith);

    // Sun or Moon disc
    const Vec3 celestial = (nightFactor_ > 0.65f)
        ? Vec3(580.0f, 620.0f, -450.0f)
        : Vec3(680.0f, MathUtils::lerp(660.0f, 165.0f, sunsetFactor_), -480.0f);
    glTranslatef(celestial.x, celestial.y, celestial.z);
    if (nightFactor_ > 0.65f) glColor3f(0.88f, 0.92f, 1.0f);
    else if (sunsetFactor_ > 0.4f) glColor3f(1.0f, 0.62f, 0.25f);
    else glColor3f(1.0f, 0.96f, 0.80f);
    glutSolidSphere(nightFactor_ > 0.65f ? 32.0 : 48.0, 14, 12);

    glPopMatrix();

    // Subtle stars at night
    if (nightFactor_ > 0.45f) {
        glPushMatrix();
        glTranslatef(cameraPos.x, cameraPos.y, cameraPos.z);
        glPointSize(2.0f);
        glBegin(GL_POINTS);
        const float starA = (nightFactor_ - 0.45f) / 0.55f;
        glColor3f(0.85f * starA, 0.90f * starA, 1.0f * starA);
        for (int i = 0; i < 140; ++i) {
            const float az = MathUtils::hash01(i, 1, 77) * 2.0f * MathUtils::PI;
            const float el = 0.18f + MathUtils::hash01(i, 2, 77) * 1.15f;
            const float sr = 1500.0f;
            glVertex3f(sr * std::cos(el) * std::cos(az), sr * std::sin(el), sr * std::cos(el) * std::sin(az));
        }
        glEnd();
        glPopMatrix();
    }

    glDepthMask(GL_TRUE);
    glPopAttrib();
}
