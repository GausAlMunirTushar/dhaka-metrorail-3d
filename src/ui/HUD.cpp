#include "ui/HUD.h"

#include <cmath>
#include <cstdio>

#include "core/Config.h"
#include "core/GLHeaders.h"
#include "render/Camera.h"
#include "render/LightingSystem.h"
#include "render/Renderer.h"
#include "simulation/GameManager.h"
#include "simulation/SoundSystem.h"

namespace {
void txt(float x, float y, const std::string& s, const Color& c, void* font = nullptr) {
    glColor4f(c.r, c.g, c.b, c.a);
    Renderer::drawText2D(x, y, s, font);
}
} // namespace

void HUD::moveMapSelection(int delta, int maxCount) {
    if (maxCount <= 0) return;
    mapSelectedIdx_ = (mapSelectedIdx_ + delta + maxCount) % maxCount;
}

void HUD::render(int width, int height, const GameManager& game, const Camera& camera,
                 const LightingSystem& lighting, const SoundSystem& sound,
                 bool paused, float simSpeed, float fps) const {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_TEXTURE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0.0, width, 0.0, height, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    if (visible_) {
        renderMainHud(width, height, game, camera, lighting, sound, paused, simSpeed, fps);
        renderLedTickerBar(width, height, game);
        renderControlsBox(width, height, camera.isDroneMode());
        if (camera.isDroneMode()) {
            renderDroneTelemetry(width, height, game, camera);
        }
        renderEventFeed(width, height, game, camera.isDroneMode());
    } else {
        txt(14.0f, static_cast<float>(height) - 22.0f, "Press H to show HUD", Color(1.0f, 1.0f, 1.0f, 0.85f));
    }

    if (!routeMapOpen_ && !game.isTvmMenuOpen() && !pauseMenuOpen_ && !game.isReceiptOpen()) {
        renderInteractionPrompt(width, height, game);
    }

    // Active modal overlays
    if (routeMapOpen_) renderRouteMapModal(width, height, game);
    else if (game.isTvmMenuOpen()) renderTvmModal(width, height, game);
    else if (game.isReceiptOpen()) renderReceiptModal(width, height, game);
    else if (statusModalOpen_) renderStatusModal(width, height, game);
    else if (pauseMenuOpen_) renderPauseMenuModal(width, height, game);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}

void HUD::renderMainHud(int, int h, const GameManager& game, const Camera& camera,
                        const LightingSystem& lighting, const SoundSystem& sound,
                        bool paused, float simSpeed, float fps) const {
    const float w = 440.0f, ph = 266.0f;
    const float x = 12.0f, top = static_cast<float>(h) - 12.0f;
    Renderer::drawRect2D(x, top - ph, w, ph, Color(0.03f, 0.07f, 0.09f, 0.72f), Color(0.08f, 0.74f, 0.46f, 0.85f));

    const float tx = x + 14.0f;
    float y = top - 24.0f;
    const float line = 18.0f;
    char buf[160];

    txt(tx, y, "DHAKA METRO RAIL 3D  |  MRT LINE-6", Color(0.25f, 0.96f, 0.62f, 1.0f), GLUT_BITMAP_HELVETICA_18);
    y -= line + 5.0f;

    const StationData& nearSt = game.getRoute().getStation(game.getNearestStationIndex());
    const StationData& destSt = game.getRoute().getStation(game.getDestStationIndex());
    const MetroTrain& tr = game.getFocusTrain();
    const TrainController& ctrl = game.getFocusTrainController();
    const TicketCard& card = game.getCard();

    txt(tx, y, std::string("Stage:      ") + game.getStageTitle(), Color(1.0f, 0.85f, 0.30f, 1.0f));
    y -= line;
    txt(tx, y, "Objective:  " + game.getCurrentObjective().substr(0, 56), Color(0.95f, 0.98f, 1.0f, 1.0f));
    y -= line;
    if (game.getCurrentObjective().size() > 56) {
        txt(tx, y, "            " + game.getCurrentObjective().substr(56, 56), Color(0.95f, 0.98f, 1.0f, 1.0f));
        y -= line;
    }

    txt(tx, y, "Station:    " + nearSt.name + " (" + nearSt.code + ") -> Dest: " + destSt.name,
        Color(0.60f, 0.92f, 1.0f, 1.0f));
    y -= line;

    std::snprintf(buf, sizeof(buf), "Avatar:     %s (+2 companions)   Mode: %s",
                  game.getPlayer().getActiveAvatar().getName().c_str(), game.getGameModeName());
    txt(tx, y, buf, Color(0.92f, 0.92f, 0.94f, 1.0f));
    y -= line;

    if (!card.hasCard()) {
        txt(tx, y, "Rapid Pass: NOT ISSUED (Visit TVM on Concourse)", Color(1.0f, 0.62f, 0.32f, 1.0f));
    } else {
        std::snprintf(buf, sizeof(buf), "Rapid Pass: %s | Bal: %d BDT (Demo) | %s",
                      card.getCardId().c_str(), card.getBalance(),
                      card.isTappedIn() ? "TAPPED IN" : "READY");
        txt(tx, y, buf, card.isTappedIn() ? Color(0.35f, 1.0f, 0.55f, 1.0f) : Color(0.95f, 0.92f, 0.72f, 1.0f));
    }
    y -= line;

    std::snprintf(buf, sizeof(buf), "Metro-6:    %-13s | %.0f km/h | Next: %s",
                  metroTrainStateName(ctrl.getState()), tr.getSpeed() * 3.6f, ctrl.getNextStationName().c_str());
    txt(tx, y, buf, Color(0.86f, 0.92f, 0.96f, 1.0f));
    y -= line;

    std::snprintf(buf, sizeof(buf), "Camera:     %s   |   Lighting: %s",
                  camera.getModeName(), lighting.getModeName());
    txt(tx, y, buf, Color(0.88f, 0.94f, 0.84f, 1.0f));
    y -= line;

    std::snprintf(buf, sizeof(buf), "Sound: %s (%d%%)   Speed: x%.1f%s   FPS: %.0f",
                  sound.isAvailable() ? (sound.isMuted() ? "MUTED" : "ON") : "OFF",
                  static_cast<int>(sound.getMasterVolume() * 100.0f + 0.5f),
                  simSpeed, paused ? " [PAUSED]" : "", fps);
    txt(tx, y, buf, Color(0.68f, 0.78f, 0.86f, 1.0f));
}

void HUD::renderControlsBox(int width, int height, bool isDrone) const {
    static const char* passLines[] = {
        "CONTROLS",
        "W A S D     Walk (Shift = Run)",
        "Mouse / <- -> Look / Turn camera",
        "E           Interact (TVM / AFC / Seat)",
        "F           Toggle 1st / 3rd Person",
        "1 / 2       1st / 3rd Person Avatar",
        "3 / 4 / 5   DRONE: Free / Train / City",
        "6 / 7 / 8   Cab / Street / Concourse",
        "C           Switch Tushar/Afia/Bulbul",
        "M / Tab     Route Map / Journey Card",
        ", / .       Prev / Next Station (1-16)",
        "L           Play PA Voice Announcement",
        "N / V / T   Day-Night / Speed / Train",
        "U / [ ]     Mute / Volume",
        "H / F12     Hide HUD / Screenshot",
        "ESC         Pause / Modes Menu"
    };
    static const char* droneLines[] = {
        "DRONE FLIGHT CONTROLS",
        "W A S D     Fly Horizontal",
        "Q / E       Yaw Left / Right",
        "R / G       Climb / Descend (PgUp/Dn)",
        "Shift       Sport Mode Boost",
        "Mouse Drag  Gimbal Look",
        "Scroll      Camera Zoom (FOV)",
        "1 / 2 / F   Return to Avatar",
        "3 / 4 / 5   Free / Train / Corridor",
        "6 / 7 / 8   Cab / Street / Concourse",
        ", / . / L   Tour 16 Stations / PA Voice",
        "N / V / M   Lighting / Speed / Map"
    };
    const char** lines = isDrone ? droneLines : passLines;
    const int count = isDrone ? 12 : 16;
    const float w = 280.0f, ph = 18.0f + count * 16.5f;
    const float x = static_cast<float>(width) - w - 12.0f, top = static_cast<float>(height) - 12.0f;
    Renderer::drawRect2D(x, top - ph, w, ph, Color(0.03f, 0.06f, 0.09f, 0.68f),
                         isDrone ? Color(0.25f, 0.85f, 1.0f, 0.85f) : Color(0.95f, 0.72f, 0.22f, 0.75f));
    float y = top - 22.0f;
    for (int i = 0; i < count; ++i) {
        txt(x + 12.0f, y, lines[i],
            i == 0 ? (isDrone ? Color(0.35f, 0.92f, 1.0f, 1.0f) : Color(1.0f, 0.78f, 0.26f, 1.0f))
                   : Color(0.88f, 0.90f, 0.92f, 1.0f));
        y -= 16.5f;
    }
}

void HUD::renderLedTickerBar(int width, int height, const GameManager& game) const {
    // Authentic Dhaka Metro overhead black-and-amber/green digital PA & Next-Station LED display
    const float bw = 590.0f;
    const float bh = 32.0f;
    const float x = (width - bw) * 0.5f + 78.0f; // neatly centered between left HUD and right Controls box
    const float y = static_cast<float>(height) - bh - 12.0f;
    if (width < 1260) return;

    const std::string& banner = game.getActiveAnnouncementBanner();
    const bool hasLivePa = !banner.empty();
    Renderer::drawRect2D(x, y, bw, bh, Color(0.03f, 0.04f, 0.05f, 0.88f),
                         hasLivePa ? Color(1.0f, 0.72f, 0.14f, 0.95f) : Color(0.10f, 0.78f, 0.48f, 0.88f));
    const std::string line = hasLivePa ? banner : game.getLiveLedTickerText();
    txt(x + 14.0f, y + 11.0f, line.substr(0, 82),
        hasLivePa ? Color(1.0f, 0.84f, 0.25f, 1.0f) : Color(0.32f, 1.0f, 0.62f, 1.0f),
        GLUT_BITMAP_HELVETICA_12);
}

void HUD::renderDroneTelemetry(int width, int height, const GameManager& game, const Camera& camera) const {
    // Real-life aerial drone HUD telemetry bar at bottom-center + delicate center reticle
    const float cx = width * 0.5f, cy = height * 0.5f;
    glColor4f(0.35f, 0.95f, 1.0f, 0.55f);
    glBegin(GL_LINES);
    glVertex2f(cx - 16, cy); glVertex2f(cx - 5, cy);
    glVertex2f(cx + 5, cy);  glVertex2f(cx + 16, cy);
    glVertex2f(cx, cy - 16); glVertex2f(cx, cy - 5);
    glVertex2f(cx, cy + 5);  glVertex2f(cx, cy + 16);
    glEnd();

    const Vec3 p = camera.getPosition();
    const int stIdx = game.getRoute().findNearestStationIndex(p.z);
    const StationData& st = game.getRoute().getStation(stIdx);

    const float bw = 540.0f, bh = 38.0f;
    const float bx = cx - bw * 0.5f, by = 18.0f;
    Renderer::drawRect2D(bx, by, bw, bh, Color(0.02f, 0.08f, 0.12f, 0.78f), Color(0.22f, 0.86f, 1.0f, 0.85f));
    char buf[180];
    std::snprintf(buf, sizeof(buf), "DRONE CAM  |  ALT: %.1f m  |  SPD: %.0f km/h  |  FOV: %.0f  |  OVER: %s",
                  p.y, camera.getDroneSpeed() * 3.6f, camera.getFov(), st.name.c_str());
    txt(bx + 16.0f, by + 13.0f, buf, Color(0.42f, 0.96f, 1.0f, 1.0f), GLUT_BITMAP_HELVETICA_12);
}

void HUD::renderInteractionPrompt(int width, int height, const GameManager& game) const {
    const auto& pr = game.getCurrentPrompt();
    if (pr.kind == InteractKind::NONE) return;
    const float bw = 420.0f, bh = 36.0f;
    const float x = (width - bw) * 0.5f, y = height * 0.16f;
    Renderer::drawRect2D(x, y, bw, bh, Color(0.04f, 0.12f, 0.08f, 0.85f), Color(0.22f, 0.95f, 0.56f, 0.95f));
    txt(x + 18.0f, y + 12.0f, pr.label, Color(0.95f, 1.0f, 0.96f, 1.0f), GLUT_BITMAP_HELVETICA_18);
}

void HUD::renderEventFeed(int, int, const GameManager& game, bool isDrone) const {
    const auto& msgs = game.getMessages();
    if (msgs.empty()) return;
    float y = isDrone ? 70.0f : 20.0f;
    for (size_t i = 0; i < msgs.size() && i < 4; ++i) {
        const float alpha = 1.0f - static_cast<float>(i) * 0.2f;
        Renderer::drawRect2D(12.0f, y - 4.0f, 470.0f, 20.0f, Color(0.02f, 0.04f, 0.06f, 0.58f * alpha));
        txt(20.0f, y, msgs[i], Color(0.90f, 0.96f, 0.92f, alpha));
        y += 22.0f;
    }
}

void HUD::renderRouteMapModal(int width, int height, const GameManager& game) const {
    const float mw = 560.0f, mh = 515.0f;
    const float x = (width - mw) * 0.5f, y = (height - mh) * 0.5f;
    Renderer::drawRect2D(x, y, mw, mh, Color(0.03f, 0.06f, 0.09f, 0.93f), Color(0.15f, 0.84f, 0.52f, 0.95f));

    txt(x + 20.0f, y + mh - 30.0f, "DHAKA MRT LINE-6 ROUTE MAP (16 STATIONS + EXTENSION)",
        Color(0.28f, 0.96f, 0.62f, 1.0f), GLUT_BITMAP_HELVETICA_18);
    txt(x + 20.0f, y + mh - 52.0f, "Up/Down: Select  |  Enter: Set Destination  |  G: Go to Station  |  M/ESC: Close",
        Color(0.85f, 0.88f, 0.90f, 1.0f));

    const auto& stations = game.getRoute().getStations();
    const int nearIdx = game.getNearestStationIndex();
    const int destIdx = game.getDestStationIndex();

    float sy = y + mh - 84.0f;
    for (size_t i = 0; i < stations.size(); ++i) {
        const auto& s = stations[i];
        const bool sel = (static_cast<int>(i) == mapSelectedIdx_);
        if (sel) {
            Renderer::drawRect2D(x + 18.0f, sy - 5.0f, mw - 36.0f, 21.0f,
                                 Color(0.12f, 0.42f, 0.30f, 0.72f), Color(0.35f, 1.0f, 0.65f, 0.9f));
        }

        // Line schematic dot
        const Color dotC = !s.operational ? Color(0.95f, 0.72f, 0.16f, 1.0f)
                         : (static_cast<int>(i) == nearIdx ? Color(0.25f, 0.85f, 1.0f, 1.0f)
                         : (static_cast<int>(i) == destIdx ? Color(1.0f, 0.35f, 0.35f, 1.0f)
                                                           : Color(0.20f, 0.85f, 0.50f, 1.0f)));
        Renderer::drawRect2D(x + 28.0f, sy + 1.0f, 10.0f, 10.0f, dotC);

        char row[160];
        std::snprintf(row, sizeof(row), "%02d  %-24s (%s)  %s%s%s",
                      s.id, s.name.c_str(), s.code.c_str(),
                      !s.operational ? "[FUTURE EXTENSION - LOCKED]" : s.landmark.substr(0, 26).c_str(),
                      static_cast<int>(i) == nearIdx ? "  <YOU>" : "",
                      static_cast<int>(i) == destIdx ? "  <DEST>" : "");
        txt(x + 48.0f, sy + 2.0f, row, !s.operational ? Color(1.0f, 0.78f, 0.25f, 1.0f) : Color(0.94f, 0.96f, 0.97f, 1.0f));
        sy -= 23.0f;
    }

    const int estFare = game.getFareCalc().calculateFare(nearIdx, std::min(mapSelectedIdx_, 15));
    char foot[140];
    std::snprintf(foot, sizeof(foot), "Estimated Demo Fare (%s -> %s): %d %s",
                  game.getRoute().getStation(nearIdx).name.c_str(),
                  game.getRoute().getStation(std::min(mapSelectedIdx_, 15)).name.c_str(),
                  estFare, game.getFareCalc().getConfig().currency.c_str());
    txt(x + 20.0f, y + 16.0f, foot, Color(0.65f, 0.92f, 1.0f, 1.0f));
}

void HUD::renderTvmModal(int width, int height, const GameManager& game) const {
    const float mw = 460.0f, mh = 260.0f;
    const float x = (width - mw) * 0.5f, y = (height - mh) * 0.5f;
    Renderer::drawRect2D(x, y, mw, mh, Color(0.03f, 0.08f, 0.12f, 0.94f), Color(0.20f, 0.88f, 0.95f, 0.95f));

    txt(x + 20.0f, y + mh - 32.0f, "RAPID PASS TVM / ADD VALUE MACHINE", Color(0.32f, 0.96f, 1.0f, 1.0f), GLUT_BITMAP_HELVETICA_18);
    const TicketCard& card = game.getCard();
    char buf[140];
    if (card.hasCard()) {
        std::snprintf(buf, sizeof(buf), "Active Card: %s   |   Balance: %d %s",
                      card.getCardId().c_str(), card.getBalance(), game.getFareCalc().getConfig().currency.c_str());
    } else {
        std::snprintf(buf, sizeof(buf), "No Rapid Pass card yet. Press 1 to issue virtual card.");
    }
    txt(x + 20.0f, y + mh - 62.0f, buf, Color(1.0f, 0.92f, 0.55f, 1.0f));

    txt(x + 24.0f, y + mh - 102.0f, "[1]  Buy Virtual Rapid Pass Card (+50 BDT Demo Balance)", Color(0.92f, 0.98f, 0.94f, 1.0f));
    txt(x + 24.0f, y + mh - 128.0f, "[2]  Top-Up +50 BDT (Demo)", Color(0.92f, 0.98f, 0.94f, 1.0f));
    txt(x + 24.0f, y + mh - 154.0f, "[3]  Top-Up +100 BDT (Demo)", Color(0.92f, 0.98f, 0.94f, 1.0f));
    txt(x + 24.0f, y + mh - 180.0f, "[4]  Top-Up +200 BDT (Demo)", Color(0.92f, 0.98f, 0.94f, 1.0f));
    txt(x + 24.0f, y + mh - 214.0f, "[E / ESC]  Close Machine", Color(0.75f, 0.82f, 0.88f, 1.0f));
    txt(x + 20.0f, y + 14.0f, "Educational demo simulation - no real money or DMTCL backend.", Color(0.62f, 0.72f, 0.78f, 1.0f));
}

void HUD::renderStatusModal(int width, int height, const GameManager& game) const {
    const float mw = 480.0f, mh = 250.0f;
    const float x = (width - mw) * 0.5f, y = (height - mh) * 0.5f;
    Renderer::drawRect2D(x, y, mw, mh, Color(0.03f, 0.06f, 0.09f, 0.92f), Color(1.0f, 0.78f, 0.24f, 0.95f));
    txt(x + 20.0f, y + mh - 32.0f, "JOURNEY STATUS & TEAM PASSENGERS", Color(1.0f, 0.82f, 0.28f, 1.0f), GLUT_BITMAP_HELVETICA_18);
    txt(x + 20.0f, y + mh - 64.0f, std::string("Current Stage:  ") + game.getStageTitle(), Color(0.96f, 0.98f, 1.0f, 1.0f));
    txt(x + 20.0f, y + mh - 88.0f, "Team Avatars:   Tushar (Male), Afia (Female), Bulbul (Male)", Color(0.65f, 0.95f, 1.0f, 1.0f));
    txt(x + 20.0f, y + mh - 112.0f, "Origin Station: " + game.getRoute().getStation(game.getOriginStationIndex()).name, Color(0.90f, 0.94f, 0.96f, 1.0f));
    txt(x + 20.0f, y + mh - 136.0f, "Destination:    " + game.getRoute().getStation(game.getDestStationIndex()).name, Color(0.90f, 0.94f, 0.96f, 1.0f));
    char buf[120];
    std::snprintf(buf, sizeof(buf), "Rapid Pass:     %s | Balance: %d %s",
                  game.getCard().hasCard() ? game.getCard().getCardId().c_str() : "Not Issued",
                  game.getCard().getBalance(), game.getFareCalc().getConfig().currency.c_str());
    txt(x + 20.0f, y + mh - 160.0f, buf, Color(0.45f, 1.0f, 0.62f, 1.0f));
    txt(x + 20.0f, y + 20.0f, "Press Tab or ESC to close", Color(0.75f, 0.80f, 0.85f, 1.0f));
}

void HUD::renderReceiptModal(int width, int height, const GameManager& game) const {
    const JourneyReceipt& r = game.getReceipt();
    const float mw = 460.0f, mh = 260.0f;
    const float x = (width - mw) * 0.5f, y = (height - mh) * 0.5f;
    Renderer::drawRect2D(x, y, mw, mh, Color(0.04f, 0.10f, 0.07f, 0.95f), Color(0.24f, 0.96f, 0.58f, 0.95f));
    txt(x + 20.0f, y + mh - 34.0f, "JOURNEY COMPLETE - RAPID PASS RECEIPT", Color(0.32f, 1.0f, 0.62f, 1.0f), GLUT_BITMAP_HELVETICA_18);
    txt(x + 24.0f, y + mh - 74.0f, "Passengers:  Tushar, Afia & Bulbul", Color(0.92f, 0.98f, 0.95f, 1.0f));
    txt(x + 24.0f, y + mh - 100.0f, "Origin:      " + r.originName, Color(0.92f, 0.98f, 0.95f, 1.0f));
    txt(x + 24.0f, y + mh - 126.0f, "Destination: " + r.destName + " (" + std::to_string(r.stops) + " stops)", Color(0.92f, 0.98f, 0.95f, 1.0f));
    txt(x + 24.0f, y + mh - 152.0f, "Demo Fare:   " + std::to_string(r.fare) + " " + r.currency, Color(1.0f, 0.88f, 0.35f, 1.0f));
    txt(x + 24.0f, y + mh - 178.0f, "Remaining:   " + std::to_string(r.remainingBalance) + " " + r.currency, Color(0.55f, 0.96f, 1.0f, 1.0f));
    txt(x + 24.0f, y + 24.0f, "[Enter / ESC] Continue Exploring   |   [X] Start New Journey", Color(0.82f, 0.90f, 0.86f, 1.0f));
}

void HUD::renderPauseMenuModal(int width, int height, const GameManager& game) const {
    const float mw = 440.0f, mh = 265.0f;
    const float x = (width - mw) * 0.5f, y = (height - mh) * 0.5f;
    Renderer::drawRect2D(x, y, mw, mh, Color(0.03f, 0.05f, 0.08f, 0.94f), Color(0.96f, 0.72f, 0.22f, 0.95f));
    txt(x + 20.0f, y + mh - 34.0f, "PAUSED  |  MODES & SETTINGS", Color(1.0f, 0.82f, 0.28f, 1.0f), GLUT_BITMAP_HELVETICA_18);
    txt(x + 20.0f, y + mh - 62.0f, std::string("Active Mode: ") + game.getGameModeName(), Color(0.65f, 0.94f, 1.0f, 1.0f));
    txt(x + 24.0f, y + mh - 98.0f,  "[ESC] Resume Simulation", Color(0.95f, 0.96f, 0.98f, 1.0f));
    txt(x + 24.0f, y + mh - 124.0f, "[1]   Passenger Journey Mode (Mirpur 10 -> Farmgate)", Color(0.95f, 0.96f, 0.98f, 1.0f));
    txt(x + 24.0f, y + mh - 150.0f, "[2]   Full 16-Station Line Tour (Uttara North -> Motijheel)", Color(0.95f, 0.96f, 0.98f, 1.0f));
    txt(x + 24.0f, y + mh - 176.0f, "[3]   Free Explore & Aerial Drone Mode (All Gates Open)", Color(0.95f, 0.96f, 0.98f, 1.0f));
    txt(x + 24.0f, y + mh - 202.0f, "[X]   Reset Journey", Color(0.95f, 0.96f, 0.98f, 1.0f));
    txt(x + 24.0f, y + mh - 228.0f, "[Q]   Quit Application", Color(1.0f, 0.45f, 0.40f, 1.0f));
}
