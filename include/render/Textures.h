#pragma once

#include "core/GLHeaders.h"

enum class TexId : int {
    ASPHALT = 0,
    CONCRETE,
    STATION_TILE,
    TACTILE_LINE,
    FACADE_DAY,
    FACADE_NIGHT,
    BRICK_HERITAGE,
    SHOPFRONT,
    GRASS,
    METAL_ROOF,
    COUNT
};

// Procedurally generated OpenGL textures (no external image assets required).
class Textures {
public:
    static void initialize();
    static void shutdown();
    static void bind(TexId id);
    static void unbind();
    static GLuint get(TexId id);

private:
    static GLuint uploadRGBA(int w, int h, const unsigned char* rgba);
    static GLuint ids_[static_cast<int>(TexId::COUNT)];
};
