#pragma once

#include <string>

#include "render/Textures.h"
#include "utils/MathUtils.h"

// Fixed-pipeline 3D primitives, frustum culling, and 2D HUD helpers.
class Renderer {
public:
    static void initialize();
    static void shutdown();

    static void setMaterial(const Color& c, float spec = 0.25f, float shininess = 24.0f,
                            const Color& emissive = Color(0.0f, 0.0f, 0.0f, 1.0f));
    static void resetEmissive();

    // Geometry centered at (0,0,0) with full dimensions (w, h, d)
    static void drawBox(float w, float h, float d);
    static void drawBoxAt(float cx, float cy, float cz, float w, float h, float d);
    static void drawTexturedBox(float w, float h, float d, float tileU = 1.0f, float tileV = 1.0f);
    static void drawTexturedBoxAt(float cx, float cy, float cz, float w, float h, float d,
                                  TexId tex, float tileU = 1.0f, float tileV = 1.0f);
    static void drawCylinder(float baseR, float topR, float height, int slices = 12);
    static void drawSphere(float radius, int slices = 12, int stacks = 10);
    static void drawQuadXZ(float x0, float z0, float x1, float z1, float y,
                           float u0 = 0.0f, float v0 = 0.0f, float u1 = 1.0f, float v1 = 1.0f);

    // 3D world-space sign text (bitmap text projected at 3D anchor)
    static void drawText3D(const Vec3& pos, const std::string& text, const Color& color,
                           void* font = nullptr);

    // 2D orthographic HUD text & panels
    static void drawText2D(float x, float y, const std::string& text, void* font = nullptr);
    static void drawRect2D(float x, float y, float w, float h, const Color& fill,
                           const Color& border = Color(0.0f, 0.0f, 0.0f, 0.0f));

    // Frustum culling (call extractFrustum() after camera & projection are applied)
    static void extractFrustum();
    static bool boxInFrustum(float x0, float y0, float z0, float x1, float y1, float z1);

private:
    static GLUquadric* quad_;
    static float frustum_[6][4];
};
