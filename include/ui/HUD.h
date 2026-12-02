#pragma once

#include <string>

class Camera;
class GameManager;
class LightingSystem;
class SoundSystem;

// Orthographic UI layer: objective HUD, controls, interaction prompt, Drone Telemetry HUD,
// interactive 16-station Route Map (+ locked Kamalapur), TVM modal, Journey Status, Receipt & Pause menu.
class HUD {
public:
    void render(int width, int height, const GameManager& game, const Camera& camera,
                const LightingSystem& lighting, const SoundSystem& sound,
                bool paused, float simSpeed, float fps) const;

    void setVisible(bool v) { visible_ = v; }
    bool isVisible() const { return visible_; }

    void toggleRouteMap() { routeMapOpen_ = !routeMapOpen_; }
    bool isRouteMapOpen() const { return routeMapOpen_; }
    void closeRouteMap() { routeMapOpen_ = false; }
    int getSelectedMapStation() const { return mapSelectedIdx_; }
    void moveMapSelection(int delta, int maxCount);

    void toggleStatusModal() { statusModalOpen_ = !statusModalOpen_; }
    bool isStatusModalOpen() const { return statusModalOpen_; }
    void closeStatusModal() { statusModalOpen_ = false; }

    void setPauseMenuOpen(bool open) { pauseMenuOpen_ = open; }
    bool isPauseMenuOpen() const { return pauseMenuOpen_; }

private:
    void renderMainHud(int w, int h, const GameManager& game, const Camera& camera,
                       const LightingSystem& lighting, const SoundSystem& sound,
                       bool paused, float simSpeed, float fps) const;
    void renderControlsBox(int w, int h, bool isDrone) const;
    void renderLedTickerBar(int w, int h, const GameManager& game) const;
    void renderDroneTelemetry(int w, int h, const GameManager& game, const Camera& camera) const;
    void renderInteractionPrompt(int w, int h, const GameManager& game) const;
    void renderEventFeed(int w, int h, const GameManager& game, bool isDrone) const;
    void renderRouteMapModal(int w, int h, const GameManager& game) const;
    void renderTvmModal(int w, int h, const GameManager& game) const;
    void renderStatusModal(int w, int h, const GameManager& game) const;
    void renderReceiptModal(int w, int h, const GameManager& game) const;
    void renderPauseMenuModal(int w, int h, const GameManager& game) const;

    bool visible_ = true;
    bool routeMapOpen_ = false;
    bool statusModalOpen_ = false;
    bool pauseMenuOpen_ = false;
    int mapSelectedIdx_ = 10; // default Farmgate
};
