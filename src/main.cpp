// Dhaka Metro Rail 3D Interactive City & MRT Line-6 Simulator
// C++17 / OpenGL Fixed Pipeline / FreeGLUT / GLU / CMake

#include "core/Application.h"

int main(int argc, char** argv) {
    Application& app = Application::getInstance();
    app.initialize(argc, argv);
    app.run();
    app.shutdown();
    return 0;
}
