#pragma once

#include <string>

#include "input/InputManager.h"
#include "render/Camera.h"
#include "render/LightingSystem.h"
#include "simulation/GameManager.h"
#include "simulation/SoundSystem.h"
#include "ui/HUD.h"

struct LaunchOptions {
    int startStation = -1;
    int view = 2; // default Third-Person showing Tushar, Afia & Bulbul
    bool night = false;
    bool sunset = false;
    bool mute = false;
    bool hideHud = false;
    bool log = false;
    bool testWalk = false; // --test-walk: hold forward to verify smooth escalator climb
    float speed = 1.0f;
    float exitAfter = 0.0f;
    std::string screenshotPath;
    float captureAfter = 2.0f;
};

// Top-level application owning GLUT window, main loop, delta time, and all subsystems.
class Application {
public:
    static Application& getInstance();

    void initialize(int argc, char** argv);
    void run();
    void update(float dt);
    void render();
    void shutdown();

    void resetAll();
    void requestExit();
    void requestScreenshot(const std::string& path);
    void setPaused(bool p) { paused_ = p; }
    bool isPaused() const { return paused_; }
    void cycleSimSpeed();

    Camera& getCamera() { return camera_; }
    LightingSystem& getLighting() { return lighting_; }
    GameManager& getGame() { return game_; }
    SoundSystem& getSound() { return sound_; }
    HUD& getHUD() { return hud_; }

private:
    Application() = default;
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    void parseArguments(int argc, char** argv);
    void initOpenGL();
    void registerCallbacks();
    void saveScreenshot(const std::string& path) const;

    static void onDisplay();
    static void onReshape(int w, int h);
    static void onIdle();
    static void onKeyboard(unsigned char k, int x, int y);
    static void onKeyboardUp(unsigned char k, int x, int y);
    static void onSpecial(int k, int x, int y);
    static void onSpecialUp(int k, int x, int y);
    static void onMouse(int b, int s, int x, int y);
    static void onMotion(int x, int y);
    static void onMouseWheel(int w, int d, int x, int y);

    Camera camera_;
    LightingSystem lighting_;
    GameManager game_;
    SoundSystem sound_;
    InputManager input_;
    HUD hud_;
    LaunchOptions options_;

    int width_ = 1360;
    int height_ = 820;
    int lastTimeMs_ = 0;
    float runTime_ = 0.0f;
    float simTime_ = 0.0f;
    float fps_ = 60.0f;
    float fpsAccum_ = 0.0f;
    int fpsFrames_ = 0;
    float logTimer_ = 0.0f;
    int speedIndex_ = 0;
    bool paused_ = false;

    std::string pendingScreenshot_;
    bool screenshotRequested_ = false;
    bool captured_ = false;
    int screenshotCounter_ = 0;
};
