#include "input/InputManager.h"

#include <cctype>
#include <cstdio>

#include "core/Application.h"
#include "core/GLHeaders.h"

namespace {
unsigned char norm(unsigned char k) {
    if (k == '=') return '+';
    if (k == '_') return '-';
    return static_cast<unsigned char>(std::tolower(k));
}
} // namespace

void InputManager::initialize(Application* app) { app_ = app; }

void InputManager::keyboard(unsigned char rawKey, int, int) {
    if (!app_) return;
    shiftHeld_ = (glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0;
    const unsigned char key = norm(rawKey);
    keys_[key] = true;

    GameManager& gm = app_->getGame();
    HUD& hud = app_->getHUD();
    Camera& cam = app_->getCamera();

    // 1. Handle active modal dialogs first
    if (gm.isTvmMenuOpen()) {
        if (key == 27 || key == 'e') gm.closeTvmMenu();
        else if (key >= '1' && key <= '4') gm.handleTvmAction(key - '0');
        return;
    }
    if (gm.isReceiptOpen()) {
        if (key == 27 || key == 13 || key == ' ') gm.closeReceipt();
        else if (key == 'x') app_->resetAll();
        return;
    }
    if (hud.isRouteMapOpen()) {
        if (key == 27 || key == 'm') {
            hud.closeRouteMap();
        } else if (key == 'w') {
            hud.moveMapSelection(-1, static_cast<int>(gm.getRoute().getStations().size()));
        } else if (key == 's') {
            hud.moveMapSelection(1, static_cast<int>(gm.getRoute().getStations().size()));
        } else if (key == 13 || key == ' ') {
            gm.selectDestination(hud.getSelectedMapStation());
            hud.closeRouteMap();
        } else if (key == 'g') {
            const int idx = hud.getSelectedMapStation();
            if (idx < gm.getRoute().getOperationalCount()) {
                gm.teleportToStation(idx);
                hud.closeRouteMap();
            } else {
                gm.selectDestination(idx);
            }
        }
        return;
    }
    if (hud.isPauseMenuOpen()) {
        if (key == 27) {
            hud.setPauseMenuOpen(false);
            app_->setPaused(false);
        } else if (key == '1') {
            gm.setGameMode(GameMode::PASSENGER_JOURNEY);
            hud.setPauseMenuOpen(false);
            app_->setPaused(false);
        } else if (key == '2') {
            gm.setGameMode(GameMode::FULL_LINE_TOUR);
            hud.setPauseMenuOpen(false);
            app_->setPaused(false);
        } else if (key == '3') {
            gm.setGameMode(GameMode::FREE_EXPLORE);
            hud.setPauseMenuOpen(false);
            app_->setPaused(false);
        } else if (key == 'x') {
            hud.setPauseMenuOpen(false);
            app_->setPaused(false);
            app_->resetAll();
        } else if (key == 'q') {
            app_->requestExit();
        }
        return;
    }

    // 2. Normal gameplay & drone controls
    const Vec3 focusPos = gm.getPlayer().getPosition();
    const float focusYaw = gm.getPlayer().getYaw();

    switch (key) {
        case 27: // ESC -> Pause / Modes menu (or close status modal)
            if (hud.isStatusModalOpen()) {
                hud.closeStatusModal();
            } else {
                hud.setPauseMenuOpen(true);
                app_->setPaused(true);
            }
            break;
        case 9: // Tab -> Journey status & Rapid Pass card modal
            hud.toggleStatusModal();
            break;
        case 'm':
            hud.toggleRouteMap();
            break;
        case 'e':
            if (!cam.isDroneMode()) gm.triggerInteract();
            break;
        case 'f':
            cam.toggleFirstThirdPerson();
            break;
        case '1': cam.setMode(CameraMode::FIRST_PERSON, focusPos, focusYaw); break;
        case '2': cam.setMode(CameraMode::THIRD_PERSON, focusPos, focusYaw); break;
        case '3': cam.setMode(CameraMode::DRONE_FREE, focusPos, focusYaw); break;
        case '4': cam.setMode(CameraMode::DRONE_FOLLOW_TRAIN, gm.getFocusTrain().getCenterPosition(), 0.0f); break;
        case '5': cam.setMode(CameraMode::DRONE_CORRIDOR, gm.getFocusTrain().getCenterPosition(), 0.0f); break;
        case '6': cam.setMode(CameraMode::CAB_VIEW, gm.getFocusTrain().getHeadPosition(), 0.0f); break;
        case '7': cam.setMode(CameraMode::STREET_VIEW, focusPos, 0.0f); break;
        case '8': cam.setMode(CameraMode::STATION_SHOWCASE, focusPos, 0.0f); break;
        case 'c':
            gm.getPlayer().switchActiveAvatar();
            gm.postMessage("Active passenger switched to: " + gm.getPlayer().getActiveAvatar().getName());
            break;
        case 'n':
            app_->getLighting().cycleMode();
            gm.postMessage(std::string("Time of day: ") + app_->getLighting().getModeName());
            break;
        case 'v':
            app_->cycleSimSpeed();
            break;
        case 't':
            gm.advanceTrainsNow();
            break;
        case 'l':
            gm.triggerLiveAnnouncement();
            break;
        case ',':
        case '<':
            gm.cycleStationTour(-1);
            break;
        case '.':
        case '>':
            gm.cycleStationTour(1);
            break;
        case 'x':
            app_->resetAll();
            break;
        case 'h':
            hud.setVisible(!hud.isVisible());
            break;
        case 'u':
            app_->getSound().toggleMute();
            gm.postMessage(app_->getSound().isMuted() ? "Sound muted" : "Sound unmuted");
            break;
        case '[':
        case ']': {
            app_->getSound().adjustVolume(key == ']' ? 0.1f : -0.1f);
            char buf[48];
            std::snprintf(buf, sizeof(buf), "Sound volume: %d%%",
                          static_cast<int>(app_->getSound().getMasterVolume() * 100.0f + 0.5f));
            gm.postMessage(buf);
            break;
        }
        case ' ':
            if (!cam.isDroneMode() && !gm.getPlayer().isOnTrain()) {
                jumpQueued_ = true;
            }
            break;
        default: break;
    }
}

void InputManager::keyboardUp(unsigned char rawKey, int, int) {
    shiftHeld_ = (glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0;
    keys_[norm(rawKey)] = false;
}

void InputManager::specialKeys(int key, int, int) {
    if (!app_) return;
    shiftHeld_ = (glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0;
    if (app_->getHUD().isRouteMapOpen()) {
        const int n = static_cast<int>(app_->getGame().getRoute().getStations().size());
        if (key == GLUT_KEY_UP) app_->getHUD().moveMapSelection(-1, n);
        else if (key == GLUT_KEY_DOWN) app_->getHUD().moveMapSelection(1, n);
        return;
    }
    switch (key) {
        case GLUT_KEY_F12: app_->requestScreenshot(""); break;
        case GLUT_KEY_UP: up_ = true; break;
        case GLUT_KEY_DOWN: down_ = true; break;
        case GLUT_KEY_LEFT: left_ = true; break;
        case GLUT_KEY_RIGHT: right_ = true; break;
        case GLUT_KEY_PAGE_UP: pageUp_ = true; break;
        case GLUT_KEY_PAGE_DOWN: pageDown_ = true; break;
        default: break;
    }
}

void InputManager::specialKeysUp(int key, int, int) {
    shiftHeld_ = (glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0;
    switch (key) {
        case GLUT_KEY_UP: up_ = false; break;
        case GLUT_KEY_DOWN: down_ = false; break;
        case GLUT_KEY_LEFT: left_ = false; break;
        case GLUT_KEY_RIGHT: right_ = false; break;
        case GLUT_KEY_PAGE_UP: pageUp_ = false; break;
        case GLUT_KEY_PAGE_DOWN: pageDown_ = false; break;
        default: break;
    }
}

void InputManager::mouse(int button, int state, int x, int y) {
    if (!app_) return;
    if (button == GLUT_LEFT_BUTTON) {
        dragging_ = (state == GLUT_DOWN);
        lastX_ = x;
        lastY_ = y;
    } else if (state == GLUT_DOWN && (button == 3 || button == 4)) {
        app_->getCamera().zoom(button == 3 ? 3.5f : -3.5f);
    }
}

void InputManager::mouseMotion(int x, int y) {
    if (!app_ || !dragging_) return;
    const float dx = static_cast<float>(x - lastX_);
    const float dy = static_cast<float>(y - lastY_);
    lastX_ = x;
    lastY_ = y;
    if (app_->getCamera().isPlayerControlledCamera()) {
        app_->getGame().getPlayer().lookDelta(dx, dy);
    } else {
        app_->getCamera().lookDelta(dx, dy);
    }
}

void InputManager::mouseWheel(int, int direction, int, int) {
    if (app_) app_->getCamera().zoom(direction > 0 ? 3.5f : -3.5f);
}

void InputManager::getMovementInputs(float& moveFwd, float& moveRight, bool& sprint, bool& jumpPressed) {
    moveFwd = 0.0f;
    moveRight = 0.0f;
    sprint = false;
    jumpPressed = false;
    if (!app_) return;

    const HUD& hud = app_->getHUD();
    const GameManager& gm = app_->getGame();
    if (hud.isRouteMapOpen() || hud.isPauseMenuOpen() || gm.isTvmMenuOpen() || gm.isReceiptOpen()) return;
    if (app_->getCamera().isDroneMode()) return; // WASD flies drone instead of walking avatar

    if (keys_['w'] || up_) moveFwd += 1.0f;
    if (keys_['s'] || down_) moveFwd -= 1.0f;
    if (keys_['d']) moveRight += 1.0f;
    if (keys_['a']) moveRight -= 1.0f;
    sprint = shiftHeld_;
    jumpPressed = jumpQueued_;
    jumpQueued_ = false;
}

void InputManager::updateDroneFlight(float dt) {
    if (!app_) return;
    const HUD& hud = app_->getHUD();
    if (hud.isRouteMapOpen() || hud.isPauseMenuOpen() || app_->getGame().isTvmMenuOpen()) return;

    // Smooth keyboard yaw turning for laptops (Left/Right arrows or Q in passenger mode!)
    if (app_->getCamera().isPlayerControlledCamera()) {
        float turn = 0.0f;
        if (left_) turn -= 1.0f;
        if (right_) turn += 1.0f;
        if (turn != 0.0f) {
            app_->getGame().getPlayer().lookDelta(turn * 360.0f * dt, 0.0f);
        }
        return;
    }

    if (app_->getCamera().getMode() != CameraMode::DRONE_FREE) return;

    float fwd = 0.0f, right = 0.0f, up = 0.0f, yaw = 0.0f;
    if (keys_['w'] || up_) fwd += 1.0f;
    if (keys_['s'] || down_) fwd -= 1.0f;
    if (keys_['d'] || right_) right += 1.0f;
    if (keys_['a'] || left_) right -= 1.0f;
    if (keys_['r'] || pageUp_) up += 1.0f;
    if (keys_['g'] || pageDown_) up -= 1.0f;
    if (keys_['q']) yaw -= 1.0f;
    if (keys_['e']) yaw += 1.0f;
    const bool boost = shiftHeld_;
    app_->getCamera().applyDroneInput(dt, fwd, right, up, yaw, boost);
}

void InputManager::releaseAll() {
    keys_.fill(false);
    up_ = down_ = left_ = right_ = pageUp_ = pageDown_ = shiftHeld_ = jumpQueued_ = dragging_ = false;
}
