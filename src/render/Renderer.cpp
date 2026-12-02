#include "render/Renderer.h"

#include <cmath>

GLUquadric* Renderer::quad_ = nullptr;
float Renderer::frustum_[6][4] = {};

void Renderer::initialize() {
    quad_ = gluNewQuadric();
    gluQuadricNormals(quad_, GLU_SMOOTH);
    gluQuadricTexture(quad_, GL_TRUE);
}

void Renderer::shutdown() {
    if (quad_) {
        gluDeleteQuadric(quad_);
        quad_ = nullptr;
    }
}

void Renderer::setMaterial(const Color& c, float spec, float shininess, const Color& emissive) {
    glColor4f(c.r, c.g, c.b, c.a);
    const GLfloat sp[4] = {spec, spec, spec, 1.0f};
    const GLfloat em[4] = {emissive.r, emissive.g, emissive.b, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, sp);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, em);
}

void Renderer::resetEmissive() {
    const GLfloat zero[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, zero);
}

void Renderer::drawBox(float w, float h, float d) {
    drawTexturedBox(w, h, d, 1.0f, 1.0f);
}

void Renderer::drawBoxAt(float cx, float cy, float cz, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(cx, cy, cz);
    drawTexturedBox(w, h, d, 1.0f, 1.0f);
    glPopMatrix();
}

void Renderer::drawTexturedBox(float w, float h, float d, float tileU, float tileV) {
    const float hx = w * 0.5f, hy = h * 0.5f, hz = d * 0.5f;
    glBegin(GL_QUADS);
    // +Z front
    glNormal3f(0.0f, 0.0f, 1.0f);
    glTexCoord2f(0.0f, 0.0f);   glVertex3f(-hx, -hy, hz);
    glTexCoord2f(tileU, 0.0f);  glVertex3f(hx, -hy, hz);
    glTexCoord2f(tileU, tileV); glVertex3f(hx, hy, hz);
    glTexCoord2f(0.0f, tileV);  glVertex3f(-hx, hy, hz);
    // -Z back
    glNormal3f(0.0f, 0.0f, -1.0f);
    glTexCoord2f(0.0f, 0.0f);   glVertex3f(hx, -hy, -hz);
    glTexCoord2f(tileU, 0.0f);  glVertex3f(-hx, -hy, -hz);
    glTexCoord2f(tileU, tileV); glVertex3f(-hx, hy, -hz);
    glTexCoord2f(0.0f, tileV);  glVertex3f(hx, hy, -hz);
    // +X right
    glNormal3f(1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f);   glVertex3f(hx, -hy, hz);
    glTexCoord2f(tileU, 0.0f);  glVertex3f(hx, -hy, -hz);
    glTexCoord2f(tileU, tileV); glVertex3f(hx, hy, -hz);
    glTexCoord2f(0.0f, tileV);  glVertex3f(hx, hy, hz);
    // -X left
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f);   glVertex3f(-hx, -hy, -hz);
    glTexCoord2f(tileU, 0.0f);  glVertex3f(-hx, -hy, hz);
    glTexCoord2f(tileU, tileV); glVertex3f(-hx, hy, hz);
    glTexCoord2f(0.0f, tileV);  glVertex3f(-hx, hy, -hz);
    // +Y top
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f);   glVertex3f(-hx, hy, hz);
    glTexCoord2f(tileU, 0.0f);  glVertex3f(hx, hy, hz);
    glTexCoord2f(tileU, tileV); glVertex3f(hx, hy, -hz);
    glTexCoord2f(0.0f, tileV);  glVertex3f(-hx, hy, -hz);
    // -Y bottom
    glNormal3f(0.0f, -1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f);   glVertex3f(-hx, -hy, -hz);
    glTexCoord2f(tileU, 0.0f);  glVertex3f(hx, -hy, -hz);
    glTexCoord2f(tileU, tileV); glVertex3f(hx, -hy, hz);
    glTexCoord2f(0.0f, tileV);  glVertex3f(-hx, -hy, hz);
    glEnd();
}

void Renderer::drawTexturedBoxAt(float cx, float cy, float cz, float w, float h, float d,
                                 TexId tex, float tileU, float tileV) {
    Textures::bind(tex);
    glPushMatrix();
    glTranslatef(cx, cy, cz);
    drawTexturedBox(w, h, d, tileU, tileV);
    glPopMatrix();
    Textures::unbind();
}

void Renderer::drawCylinder(float baseR, float topR, float height, int slices) {
    if (!quad_) return;
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f); // align cylinder along +Y
    gluCylinder(quad_, baseR, topR, height, slices, 1);
    glPopMatrix();
}

void Renderer::drawSphere(float radius, int slices, int stacks) {
    if (!quad_) return;
    gluSphere(quad_, radius, slices, stacks);
}

void Renderer::drawQuadXZ(float x0, float z0, float x1, float z1, float y,
                          float u0, float v0, float u1, float v1) {
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(u0, v0); glVertex3f(x0, y, z0);
    glTexCoord2f(u0, v1); glVertex3f(x0, y, z1);
    glTexCoord2f(u1, v1); glVertex3f(x1, y, z1);
    glTexCoord2f(u1, v0); glVertex3f(x1, y, z0);
    glEnd();
}

void Renderer::drawText3D(const Vec3& pos, const std::string& text, const Color& color, void* font) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glColor4f(color.r, color.g, color.b, color.a);
    glRasterPos3f(pos.x, pos.y, pos.z);
    void* f = font ? font : GLUT_BITMAP_HELVETICA_12;
    for (char c : text) glutBitmapCharacter(f, c);
    glPopAttrib();
}

void Renderer::drawText2D(float x, float y, const std::string& text, void* font) {
    glRasterPos2f(x, y);
    void* f = font ? font : GLUT_BITMAP_HELVETICA_12;
    for (char c : text) glutBitmapCharacter(f, c);
}

void Renderer::drawRect2D(float x, float y, float w, float h, const Color& fill, const Color& border) {
    glColor4f(fill.r, fill.g, fill.b, fill.a);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();

    if (border.a > 0.01f) {
        glColor4f(border.r, border.g, border.b, border.a);
        glBegin(GL_LINE_LOOP);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
        glEnd();
    }
}

void Renderer::extractFrustum() {
    float proj[16], modl[16], clip[16];
    glGetFloatv(GL_PROJECTION_MATRIX, proj);
    glGetFloatv(GL_MODELVIEW_MATRIX, modl);
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            clip[i * 4 + j] = modl[i * 4 + 0] * proj[0 * 4 + j] +
                              modl[i * 4 + 1] * proj[1 * 4 + j] +
                              modl[i * 4 + 2] * proj[2 * 4 + j] +
                              modl[i * 4 + 3] * proj[3 * 4 + j];
        }
    }
    auto setPlane = [&](int p, float a, float b, float c, float d) {
        const float len = std::sqrt(a * a + b * b + c * c);
        const float inv = len > 1e-6f ? 1.0f / len : 1.0f;
        frustum_[p][0] = a * inv;
        frustum_[p][1] = b * inv;
        frustum_[p][2] = c * inv;
        frustum_[p][3] = d * inv;
    };
    setPlane(0, clip[3] - clip[0], clip[7] - clip[4], clip[11] - clip[8],  clip[15] - clip[12]); // right
    setPlane(1, clip[3] + clip[0], clip[7] + clip[4], clip[11] + clip[8],  clip[15] + clip[12]); // left
    setPlane(2, clip[3] + clip[1], clip[7] + clip[5], clip[11] + clip[9],  clip[15] + clip[13]); // bottom
    setPlane(3, clip[3] - clip[1], clip[7] - clip[5], clip[11] - clip[9],  clip[15] - clip[13]); // top
    setPlane(4, clip[3] - clip[2], clip[7] - clip[6], clip[11] - clip[10], clip[15] - clip[14]); // far
    setPlane(5, clip[3] + clip[2], clip[7] + clip[6], clip[11] + clip[10], clip[15] + clip[14]); // near
}

bool Renderer::boxInFrustum(float x0, float y0, float z0, float x1, float y1, float z1) {
    for (int i = 0; i < 6; ++i) {
        const float px = frustum_[i][0] > 0.0f ? x1 : x0;
        const float py = frustum_[i][1] > 0.0f ? y1 : y0;
        const float pz = frustum_[i][2] > 0.0f ? z1 : z0;
        if (frustum_[i][0] * px + frustum_[i][1] * py + frustum_[i][2] * pz + frustum_[i][3] < 0.0f) {
            return false;
        }
    }
    return true;
}
