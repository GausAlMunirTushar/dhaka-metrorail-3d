#include "render/Textures.h"

#include <cmath>
#include <vector>

#include "utils/MathUtils.h"

GLuint Textures::ids_[static_cast<int>(TexId::COUNT)] = {};

GLuint Textures::uploadRGBA(int w, int h, const unsigned char* rgba) {
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGBA, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    return id;
}

void Textures::initialize() {
    auto make = [](int w, int h, auto fn) -> GLuint {
        std::vector<unsigned char> buf(static_cast<size_t>(w) * static_cast<size_t>(h) * 4);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                unsigned char r = 255, g = 255, b = 255, a = 255;
                fn(x, y, w, h, r, g, b, a);
                const size_t idx = (static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)) * 4;
                buf[idx] = r;
                buf[idx + 1] = g;
                buf[idx + 2] = b;
                buf[idx + 3] = a;
            }
        }
        return uploadRGBA(w, h, buf.data());
    };

    // 1. Dhaka Asphalt with lane dashes
    ids_[static_cast<int>(TexId::ASPHALT)] = make(128, 128, [](int x, int y, int w, int h, unsigned char& r, unsigned char& g, unsigned char& b, unsigned char&) {
        const float n = (MathUtils::hash01(x, y, 1) - 0.5f) * 22.0f;
        int base = static_cast<int>(54.0f + n);
        // Dashed lane divider in middle
        if (std::abs(x - w / 2) <= 2 && (y % (h / 2)) < (h / 4)) {
            r = 225; g = 222; b = 205;
            return;
        }
        // Subtle yellow road edge
        if (x < 3 || x > w - 4) {
            r = 215; g = 180; b = 52;
            return;
        }
        r = g = b = static_cast<unsigned char>(MathUtils::clamp(base, 30, 85));
    });

    // 2. Precast Viaduct Concrete with girder panel seams
    ids_[static_cast<int>(TexId::CONCRETE)] = make(128, 128, [](int x, int y, int, int, unsigned char& r, unsigned char& g, unsigned char& b, unsigned char&) {
        const float n = (MathUtils::hash01(x, y, 2) - 0.5f) * 16.0f;
        const float streak = (MathUtils::hash01(x / 3, 7, 2) - 0.5f) * 10.0f;
        int v = static_cast<int>(178.0f + n + streak);
        if (y % 64 == 0 || x % 64 == 0) v -= 24;
        v = MathUtils::clamp(v, 115, 215);
        r = static_cast<unsigned char>(v);
        g = static_cast<unsigned char>(v - 2);
        b = static_cast<unsigned char>(v - 6);
    });

    // 3. Station Concourse & Platform Polished Tiles
    ids_[static_cast<int>(TexId::STATION_TILE)] = make(128, 128, [](int x, int y, int, int, unsigned char& r, unsigned char& g, unsigned char& b, unsigned char&) {
        const int gx = x % 32, gy = y % 32;
        const int checker = ((x / 32) + (y / 32)) & 1;
        const float n = (MathUtils::hash01(x, y, 3) - 0.5f) * 8.0f;
        int v = (checker ? 214 : 204) + static_cast<int>(n);
        if (gx == 0 || gy == 0) v -= 32;
        v = MathUtils::clamp(v, 140, 238);
        r = static_cast<unsigned char>(v);
        g = static_cast<unsigned char>(v);
        b = static_cast<unsigned char>(MathUtils::clamp(v - 4, 130, 235));
    });

    // 4. Yellow Tactile Platform Safety Strip
    ids_[static_cast<int>(TexId::TACTILE_LINE)] = make(64, 64, [](int x, int y, int, int, unsigned char& r, unsigned char& g, unsigned char& b, unsigned char&) {
        const int dx = (x % 16) - 8, dy = (y % 16) - 8;
        const bool bump = (dx * dx + dy * dy) < 16;
        r = bump ? 248 : 220;
        g = bump ? 205 : 176;
        b = bump ? 35 : 22;
    });

    // 5. Dhaka High-Rise Building Window Facade (Day)
    ids_[static_cast<int>(TexId::FACADE_DAY)] = make(128, 128, [](int x, int y, int, int, unsigned char& r, unsigned char& g, unsigned char& b, unsigned char&) {
        const int wx = x % 32, wy = y % 32;
        const bool isWindow = (wx >= 5 && wx <= 26 && wy >= 6 && wy <= 24);
        if (isWindow) {
            const float shade = 0.78f + 0.22f * static_cast<float>(wy) / 24.0f;
            const bool frame = (wx == 15 || wx == 16);
            if (frame) {
                r = 165; g = 172; b = 178;
            } else {
                r = static_cast<unsigned char>(66 * shade);
                g = static_cast<unsigned char>(105 * shade);
                b = static_cast<unsigned char>(136 * shade);
            }
        } else {
            const float n = (MathUtils::hash01(x, y, 5) - 0.5f) * 14.0f;
            int v = static_cast<int>(210.0f + n);
            if (wy == 2 || wy == 3) v -= 20; // floor slab band
            v = MathUtils::clamp(v, 165, 235);
            r = static_cast<unsigned char>(v);
            g = static_cast<unsigned char>(v - 4);
            b = static_cast<unsigned char>(v - 10);
        }
    });

    // 6. Dhaka Building Facade (Night — warm lit apartment & office windows)
    ids_[static_cast<int>(TexId::FACADE_NIGHT)] = make(128, 128, [](int x, int y, int, int, unsigned char& r, unsigned char& g, unsigned char& b, unsigned char&) {
        const int cellX = x / 32, cellY = y / 32;
        const int wx = x % 32, wy = y % 32;
        const bool isWindow = (wx >= 5 && wx <= 26 && wy >= 6 && wy <= 24);
        if (isWindow) {
            const float litChance = MathUtils::hash01(cellX, cellY, 99);
            if (litChance > 0.42f) {
                const bool warm = litChance > 0.65f;
                r = warm ? 255 : 210;
                g = warm ? 215 : 235;
                b = warm ? 130 : 255;
            } else {
                r = 18; g = 24; b = 36;
            }
        } else {
            r = 34; g = 38; b = 46;
        }
    });

    // 7. Heritage Red Brick (Dhaka University / Shahbag / Secretariat)
    ids_[static_cast<int>(TexId::BRICK_HERITAGE)] = make(128, 128, [](int x, int y, int, int, unsigned char& r, unsigned char& g, unsigned char& b, unsigned char&) {
        const int row = y / 16;
        const int bx = (x + (row % 2) * 16) % 32;
        const int by = y % 16;
        if (bx < 2 || by < 2) {
            r = 185; g = 175; b = 160;
        } else {
            const float v = (MathUtils::hash01(x / 8, row, 7) - 0.5f) * 28.0f;
            r = static_cast<unsigned char>(MathUtils::clamp(158 + static_cast<int>(v), 120, 195));
            g = static_cast<unsigned char>(MathUtils::clamp(64 + static_cast<int>(v * 0.5f), 42, 95));
            b = static_cast<unsigned char>(MathUtils::clamp(50 + static_cast<int>(v * 0.4f), 32, 75));
        }
    });

    // 8. Dhaka Ground-Floor Shopfront & Shutter Texture
    ids_[static_cast<int>(TexId::SHOPFRONT)] = make(128, 128, [](int x, int y, int, int, unsigned char& r, unsigned char& g, unsigned char& b, unsigned char&) {
        if (y > 96) {
            // Colorful signboard fascia
            const int band = (x / 64) & 1;
            r = band ? 22 : 190;
            g = band ? 128 : 42;
            b = band ? 84 : 45;
        } else if (y > 84) {
            // Striped awning
            const bool stripe = ((x / 8) & 1) != 0;
            r = stripe ? 235 : 30;
            g = stripe ? 235 : 140;
            b = stripe ? 235 : 95;
        } else if (x % 64 < 6 || x % 64 > 58) {
            r = 175; g = 175; b = 172;
        } else {
            // Lit glass display / shop interior
            const float glow = 0.72f + 0.25f * static_cast<float>(y) / 84.0f;
            r = static_cast<unsigned char>(215 * glow);
            g = static_cast<unsigned char>(205 * glow);
            b = static_cast<unsigned char>(175 * glow);
        }
    });

    // 9. Tropical Grass / Park Ground (Uttara, Bijoy Sarani, Ramna/Shahbag)
    ids_[static_cast<int>(TexId::GRASS)] = make(128, 128, [](int x, int y, int, int, unsigned char& r, unsigned char& g, unsigned char& b, unsigned char&) {
        const float n = (MathUtils::hash01(x, y, 9) - 0.5f) * 28.0f;
        r = static_cast<unsigned char>(MathUtils::clamp(66 + static_cast<int>(n * 0.6f), 40, 98));
        g = static_cast<unsigned char>(MathUtils::clamp(124 + static_cast<int>(n), 82, 165));
        b = static_cast<unsigned char>(MathUtils::clamp(52 + static_cast<int>(n * 0.5f), 32, 82));
    });

    // 10. Corrugated Metro Canopy Metal Roof
    ids_[static_cast<int>(TexId::METAL_ROOF)] = make(128, 128, [](int x, int y, int, int, unsigned char& r, unsigned char& g, unsigned char& b, unsigned char&) {
        const float rib = std::sin(static_cast<float>(x) * 0.49f) * 16.0f;
        const float seam = (y % 64 < 2) ? -18.0f : 0.0f;
        int v = static_cast<int>(212.0f + rib + seam);
        v = MathUtils::clamp(v, 165, 242);
        r = static_cast<unsigned char>(v - 4);
        g = static_cast<unsigned char>(v);
        b = static_cast<unsigned char>(MathUtils::clamp(v + 6, 170, 248));
    });

    glBindTexture(GL_TEXTURE_2D, 0);
}

void Textures::shutdown() {
    glDeleteTextures(static_cast<int>(TexId::COUNT), ids_);
    for (int i = 0; i < static_cast<int>(TexId::COUNT); ++i) ids_[i] = 0;
}

void Textures::bind(TexId id) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, ids_[static_cast<int>(id)]);
}

void Textures::unbind() {
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
}

GLuint Textures::get(TexId id) {
    return ids_[static_cast<int>(id)];
}
