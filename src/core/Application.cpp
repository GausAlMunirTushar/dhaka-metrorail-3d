#include "core/Application.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

#include "core/Config.h"
#include "core/FrameState.h"
#include "core/GLHeaders.h"
#include "render/Renderer.h"
#include "render/Textures.h"
#include "utils/DataLoader.h"

Application& Application::getInstance() {
    static Application instance;
    return instance;
}

void Application::initialize(int argc, char** argv) {
    parseArguments(argc, argv);

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH | GLUT_MULTISAMPLE);
    glutInitWindowSize(Config::WINDOW_WIDTH, Config::WINDOW_HEIGHT);
    glutInitWindowPosition(40, 30);
    glutCreateWindow(Config::WINDOW_TITLE);
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    width_ = Config::WINDOW_WIDTH;
    height_ = Config::WINDOW_HEIGHT;

    initOpenGL();
    Renderer::initialize();
    Textures::initialize();
    lighting_.initialize();

    const LoadedMetroData data = DataLoader::loadAll("data");
    game_.initialize(data);
    if (options_.startStation >= 0) {
        game_.reset(options_.startStation, -1);
    }

    camera_.initialize();
    camera_.reset(game_.getPlayer().getPosition(), game_.getPlayer().getYaw());
    switch (options_.view) {
        case 1: camera_.setMode(CameraMode::FIRST_PERSON, game_.getPlayer().getPosition(), game_.getPlayer().getYaw()); break;
        case 3: camera_.setMode(CameraMode::DRONE_FREE, game_.getPlayer().getPosition(), 0.0f); break;
        case 4: camera_.setMode(CameraMode::DRONE_FOLLOW_TRAIN, game_.getFocusTrain().getCenterPosition(), 0.0f); break;
        case 5: camera_.setMode(CameraMode::DRONE_CORRIDOR, game_.getFocusTrain().getCenterPosition(), 0.0f); break;
        case 6: camera_.setMode(CameraMode::CAB_VIEW, game_.getFocusTrain().getHeadPosition(), 0.0f); break;
        case 7: camera_.setMode(CameraMode::STREET_VIEW, game_.getPlayer().getPosition(), 0.0f); break;
        case 8: camera_.setMode(CameraMode::STATION_SHOWCASE, game_.getPlayer().getPosition(), 0.0f); break;
        default: break;
    }

    if (options_.night) {
        lighting_.setMode(TimeOfDay::NIGHT);
        lighting_.snapToTarget();
    } else if (options_.sunset) {
        lighting_.setMode(TimeOfDay::SUNSET);
        lighting_.snapToTarget();
    }
    if (options_.hideHud) hud_.setVisible(false);

    sound_.initialize(options_.mute || !options_.screenshotPath.empty());
    input_.initialize(this);
    registerCallbacks();

    lastTimeMs_ = glutGet(GLUT_ELAPSED_TIME);
    std::printf("Dhaka Metro Rail 3D (MRT Line-6) started.\nOpenGL: %s | %s\n",
                reinterpret_cast<const char*>(glGetString(GL_VERSION)),
                reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
    std::fflush(stdout);
}

void Application::run() { glutMainLoop(); }

void Application::shutdown() {
    sound_.shutdown();
    game_.shutdown();
    Textures::shutdown();
    Renderer::shutdown();
}

void Application::parseArguments(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        const bool next = (i + 1 < argc);
        if (std::strcmp(a, "--station") == 0 && next) options_.startStation = std::atoi(argv[++i]) - 1;
        else if (std::strcmp(a, "--view") == 0 && next) options_.view = std::atoi(argv[++i]);
        else if (std::strcmp(a, "--speed") == 0 && next) options_.speed = static_cast<float>(std::atof(argv[++i]));
        else if (std::strcmp(a, "--exit-after") == 0 && next) options_.exitAfter = static_cast<float>(std::atof(argv[++i]));
        else if (std::strcmp(a, "--screenshot") == 0 && next) options_.screenshotPath = argv[++i];
        else if (std::strcmp(a, "--seconds") == 0 && next) options_.captureAfter = static_cast<float>(std::atof(argv[++i]));
        else if (std::strcmp(a, "--night") == 0) options_.night = true;
        else if (std::strcmp(a, "--sunset") == 0) options_.sunset = true;
        else if (std::strcmp(a, "--mute") == 0) options_.mute = true;
        else if (std::strcmp(a, "--no-hud") == 0) options_.hideHud = true;
        else if (std::strcmp(a, "--log") == 0) options_.log = true;
        else if (std::strcmp(a, "--test-walk") == 0) options_.testWalk = true;
    }
}

void Application::initOpenGL() {
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClearDepth(1.0);
    glEnable(GL_MULTISAMPLE);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
}

void Application::registerCallbacks() {
    glutDisplayFunc(onDisplay);
    glutReshapeFunc(onReshape);
    glutIdleFunc(onIdle);
    glutKeyboardFunc(onKeyboard);
    glutKeyboardUpFunc(onKeyboardUp);
    glutSpecialFunc(onSpecial);
    glutSpecialUpFunc(onSpecialUp);
    glutMouseFunc(onMouse);
    glutMotionFunc(onMotion);
    glutMouseWheelFunc(onMouseWheel);
    glutIgnoreKeyRepeat(1);
}

void Application::cycleSimSpeed() {
    speedIndex_ = (speedIndex_ + 1) % Config::SIM_SPEED_COUNT;
    char buf[48];
    std::snprintf(buf, sizeof(buf), "Simulation speed: x%.1f", Config::SIM_SPEEDS[speedIndex_]);
    game_.postMessage(buf);
}

void Application::resetAll() {
    game_.reset();
    lighting_.reset();
    camera_.reset(game_.getPlayer().getPosition(), game_.getPlayer().getYaw());
    input_.releaseAll();
    paused_ = false;
    speedIndex_ = 0;
}

void Application::requestExit() { glutLeaveMainLoop(); }

void Application::requestScreenshot(const std::string& path) {
    if (path.empty()) {
        std::error_code ec;
        std::filesystem::create_directories("screenshots", ec);
        char name[64];
        std::snprintf(name, sizeof(name), "screenshots/dhaka_metro_%03d.bmp", ++screenshotCounter_);
        pendingScreenshot_ = name;
    } else {
        pendingScreenshot_ = path;
    }
    screenshotRequested_ = true;
}

void Application::update(float dt) {
    runTime_ += dt;
    const float simMult = Config::SIM_SPEEDS[speedIndex_] * options_.speed;
    if (!paused_) simTime_ += dt * simMult;

    lighting_.update(dt);
    input_.updateDroneFlight(dt);

    float fwd = 0.0f, right = 0.0f;
    bool sprint = false, jump = false;
    input_.getMovementInputs(fwd, right, sprint, jump);
    if (options_.testWalk) fwd = 1.0f;
    game_.update(dt * simMult, fwd, right, sprint, jump, paused_);

    const MetroTrain& tr = game_.getFocusTrain();
    const int nearSt = game_.getNearestStationIndex();
    const Vec3 nearStPos(0.0f, 0.0f, game_.getRoute().getStationZ(nearSt));
    camera_.update(dt, game_.getPlayer().getPosition(), game_.getPlayer().getYaw(),
                   game_.getPlayer().getPitch(), game_.getPlayer().isOnTrain(),
                   tr.getHeadPosition(), tr.getForwardDir(), nearStPos);

    const SoundEvents sev = game_.consumeSoundEvents();
    sound_.update(game_, camera_, sev, paused_, simMult);

    FrameState& fs = FrameState::get();
    fs.nightFactor = lighting_.getNightFactor();
    fs.sunsetFactor = lighting_.getSunsetFactor();
    fs.simTime = simTime_;
    fs.realTime = runTime_;

    fpsAccum_ += dt;
    ++fpsFrames_;
    if (fpsAccum_ >= 0.5f) {
        fps_ = static_cast<float>(fpsFrames_) / fpsAccum_;
        fpsAccum_ = 0.0f;
        fpsFrames_ = 0;
    }

    if (options_.log) {
        logTimer_ += dt;
        if (logTimer_ >= 0.5f) {
            logTimer_ = 0.0f;
            const auto& sc = game_.getSouthController();
            const auto& st = game_.getSouthTrain();
            std::printf("[t=%5.2f sim=%5.2f] S-Train %-13s z=%7.1f v=%4.1f next=%-18s | Player=%s(%.1f,%.1f,%.1f) fps=%.0f\n",
                        runTime_, simTime_, metroTrainStateName(sc.getState()), st.getCenterZ(),
                        st.getSpeed(), sc.getNextStationName().c_str(),
                        game_.getPlayer().getActiveAvatar().getName().c_str(),
                        game_.getPlayer().getPosition().x, game_.getPlayer().getPosition().y,
                        game_.getPlayer().getPosition().z, fps_);
            std::fflush(stdout);
        }
    }

    if (options_.exitAfter > 0.0f && runTime_ >= options_.exitAfter) {
        requestExit();
    }
}

void Application::render() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    camera_.setProjection(width_, height_);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    camera_.applyView();

    Renderer::extractFrustum();
    lighting_.renderSky(camera_.getPosition());

    const int nearSt = game_.getRoute().findNearestStationIndex(camera_.getPosition().z);
    const Vec3 focusStPos(0.0f, 0.0f, game_.getRoute().getStationZ(nearSt));
    const MetroTrain& tr = game_.getFocusTrain();
    lighting_.apply(focusStPos, tr.getHeadPosition(), tr.getForwardDir());

    const bool hideHead = (camera_.getMode() == CameraMode::FIRST_PERSON);
    game_.render(camera_.getPosition(), lighting_.getNightFactor(), hideHead);

    const float simMult = Config::SIM_SPEEDS[speedIndex_] * options_.speed;
    hud_.render(width_, height_, game_, camera_, lighting_, sound_, paused_, simMult, fps_);

    if (screenshotRequested_) {
        saveScreenshot(pendingScreenshot_);
        screenshotRequested_ = false;
    }
    if (!options_.screenshotPath.empty() && !captured_ && runTime_ >= options_.captureAfter) {
        saveScreenshot(options_.screenshotPath);
        captured_ = true;
        requestExit();
    }
}

void Application::saveScreenshot(const std::string& path) const {
    const int w = width_, h = height_;
    const int rowSize = (w * 3 + 3) & ~3;
    std::vector<unsigned char> pixels(static_cast<size_t>(rowSize) * static_cast<size_t>(h));
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    for (int y = 0; y < h; ++y) {
        unsigned char* row = pixels.data() + static_cast<size_t>(y) * static_cast<size_t>(rowSize);
        for (int x = 0; x < w; ++x) std::swap(row[x * 3], row[x * 3 + 2]);
    }
    std::ofstream out(path, std::ios::binary);
    if (!out) return;
    const unsigned int dataSize = static_cast<unsigned int>(pixels.size());
    unsigned char header[54] = {'B', 'M'};
    auto put32 = [&](int o, unsigned int v) {
        for (int i = 0; i < 4; ++i) header[o + i] = static_cast<unsigned char>((v >> (8 * i)) & 0xFF);
    };
    put32(2, 54 + dataSize);
    put32(10, 54);
    put32(14, 40);
    put32(18, static_cast<unsigned int>(w));
    put32(22, static_cast<unsigned int>(h));
    header[26] = 1;
    header[28] = 24;
    put32(34, dataSize);
    out.write(reinterpret_cast<const char*>(header), sizeof(header));
    out.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size()));
    std::printf("Screenshot saved: %s\n", path.c_str());
    std::fflush(stdout);
}

void Application::onDisplay() {
    getInstance().render();
    glutSwapBuffers();
}

void Application::onReshape(int w, int h) {
    Application& app = getInstance();
    app.width_ = w > 1 ? w : 1;
    app.height_ = h > 1 ? h : 1;
    glViewport(0, 0, app.width_, app.height_);
    app.camera_.setProjection(app.width_, app.height_);
}

void Application::onIdle() {
    Application& app = getInstance();
    const int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = static_cast<float>(now - app.lastTimeMs_) / 1000.0f;
    if (dt < 0.002f) return;
    app.lastTimeMs_ = now;
    if (dt > Config::MAX_DELTA_TIME) dt = Config::MAX_DELTA_TIME;
    app.update(dt);
    if (!app.options_.screenshotPath.empty() && !app.captured_ && app.runTime_ >= app.options_.captureAfter) {
        app.render();
    }
    glutPostRedisplay();
}

void Application::onKeyboard(unsigned char k, int x, int y) { getInstance().input_.keyboard(k, x, y); }
void Application::onKeyboardUp(unsigned char k, int x, int y) { getInstance().input_.keyboardUp(k, x, y); }
void Application::onSpecial(int k, int x, int y) { getInstance().input_.specialKeys(k, x, y); }
void Application::onSpecialUp(int k, int x, int y) { getInstance().input_.specialKeysUp(k, x, y); }
void Application::onMouse(int b, int s, int x, int y) { getInstance().input_.mouse(b, s, x, y); }
void Application::onMotion(int x, int y) { getInstance().input_.mouseMotion(x, y); }
void Application::onMouseWheel(int w, int d, int x, int y) { getInstance().input_.mouseWheel(w, d, x, y); }
