#pragma once

#include <array>

class Application;

// Centralized keyboard, mouse, drone flight, and modal UI input handler.
class InputManager {
public:
    void initialize(Application* app);

    void keyboard(unsigned char key, int x, int y);
    void keyboardUp(unsigned char key, int x, int y);
    void specialKeys(int key, int x, int y);
    void specialKeysUp(int key, int x, int y);
    void mouse(int button, int state, int x, int y);
    void mouseMotion(int x, int y);
    void mouseWheel(int wheel, int direction, int x, int y);

    void getMovementInputs(float& moveFwd, float& moveRight, bool& sprint, bool& jumpPressed);
    void updateDroneFlight(float dt);
    void releaseAll();

private:
    Application* app_ = nullptr;
    std::array<bool, 256> keys_{};
    bool up_ = false, down_ = false, left_ = false, right_ = false;
    bool pageUp_ = false, pageDown_ = false;
    bool shiftHeld_ = false;
    bool jumpQueued_ = false;
    bool dragging_ = false;
    int lastX_ = 0, lastY_ = 0;
};
