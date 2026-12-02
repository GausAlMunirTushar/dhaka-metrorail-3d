#pragma once

#include <deque>
#include <string>
#include <vector>

#include "passenger/CompanionController.h"
#include "passenger/PlayerController.h"
#include "route/MetroRoute.h"
#include "simulation/CollisionSystem.h"
#include "station/Station.h"
#include "station/StationBuilder.h"
#include "ticketing/Ticketing.h"
#include "train/MetroTrain.h"
#include "train/TrainController.h"
#include "utils/DataLoader.h"
#include "world/CityWorld.h"

enum class GameMode {
    PASSENGER_JOURNEY = 0,
    FULL_LINE_TOUR,
    FREE_EXPLORE
};

enum class JourneyStage {
    CITY_ARRIVAL = 0,
    STATION_ENTRY,
    CARD_ACQUISITION,
    TOP_UP,
    TAP_IN,
    GO_TO_PLATFORM,
    WAIT_FOR_TRAIN,
    BOARDING,
    RIDING,
    ALIGHTING,
    TAP_OUT,
    CITY_EXIT_COMPLETE
};

enum class InteractKind {
    NONE = 0,
    TVM_MACHINE,
    TICKET_COUNTER,
    CUSTOMER_SERVICE,
    AFC_ENTRY,
    AFC_EXIT,
    BOARD_SOUTH_TRAIN,
    BOARD_NORTH_TRAIN,
    SIT_IN_TRAIN,
    ALIGHT_TRAIN
};

struct InteractionPrompt {
    InteractKind kind = InteractKind::NONE;
    int stationIndex = 0;
    std::string label;
};

struct JourneyReceipt {
    bool valid = false;
    std::string originName;
    std::string destName;
    int stops = 0;
    int fare = 0;
    int remainingBalance = 0;
    std::string currency;
};

struct SoundEvents {
    bool afcBeepOk = false;
    bool afcBeepError = false;
    bool tvmClick = false;
    bool doorChime = false;
    bool stationArrivalChime = false;
    std::string announcementKey;   // maps to assets/audio/announcements/<key>.mp3 or .wav
    std::string announcementText;  // Female SAPI5 fallback if audio file is absent
};

// Orchestrates the entire Dhaka MRT Line-6 world, 16 stations, 2 six-car trains,
// Tushar/Afia/Bulbul avatars, Rapid Pass/AFC workflow, interactions, and 12-stage journey.
class GameManager {
public:
    void initialize(const LoadedMetroData& data);
    void shutdown();
    void reset(int startStationIdx = -1, int destStationIdx = -1);

    void update(float dt, float moveFwd, float moveRight, bool sprint, bool jumpPressed, bool paused);
    void render(const Vec3& cameraPos, float nightFactor, bool hideActiveAvatarHead) const;

    // Interactions & UI actions
    void triggerInteract();
    void handleTvmAction(int option); // 1=Buy, 2/3/4=TopUp presets
    void selectDestination(int stationIdx);
    void teleportToStation(int stationIdx);
    void cycleStationTour(int delta);
    void triggerLiveAnnouncement();
    void setGameMode(GameMode mode);
    void advanceTrainsNow();
    void postMessage(const std::string& msg);

    // Queries for Camera, HUD, SoundSystem
    const MetroRoute& getRoute() const { return route_; }
    const std::vector<Station>& getStations() const { return stations_; }
    const MetroTrain& getSouthTrain() const { return southTrain_; }
    const MetroTrain& getNorthTrain() const { return northTrain_; }
    const MetroTrain& getFocusTrain() const;
    const TrainController& getSouthController() const { return southCtrl_; }
    const TrainController& getNorthController() const { return northCtrl_; }
    const TrainController& getFocusTrainController() const;

    PlayerController& getPlayer() { return player_; }
    const PlayerController& getPlayer() const { return player_; }
    const TicketCard& getCard() const { return card_; }
    const FareCalculator& getFareCalc() const { return fareCalc_; }
    const TicketMachine& getTicketMachine() const { return tvm_; }

    int getNearestStationIndex() const;
    int getOriginStationIndex() const { return originStationIdx_; }
    int getDestStationIndex() const { return destStationIdx_; }
    JourneyStage getJourneyStage() const { return stage_; }
    const char* getStageTitle() const;
    std::string getCurrentObjective() const;
    GameMode getGameMode() const { return mode_; }
    const char* getGameModeName() const;

    const InteractionPrompt& getCurrentPrompt() const { return currentPrompt_; }
    const JourneyReceipt& getReceipt() const { return receipt_; }
    bool isTvmMenuOpen() const { return tvmMenuOpen_; }
    void closeTvmMenu() { tvmMenuOpen_ = false; }
    bool isReceiptOpen() const { return receiptOpen_; }
    void closeReceipt() { receiptOpen_ = false; }
    const std::string& getActiveAnnouncementBanner() const { return activeBanner_; }
    std::string getLiveLedTickerText() const;

    const std::deque<std::string>& getMessages() const { return messages_; }
    SoundEvents consumeSoundEvents();

private:
    void updateInteractionPrompt();
    void updateJourneyStage();

    LoadedMetroData data_;
    MetroRoute route_;
    StationBuilder stationBuilder_;
    std::vector<Station> stations_;
    CityWorld city_;

    MetroTrain southTrain_;
    MetroTrain northTrain_;
    TrainController southCtrl_;
    TrainController northCtrl_;

    PlayerController player_;
    CompanionController companions_;
    CollisionSystem collision_;

    TicketCard card_;
    FareCalculator fareCalc_;
    TicketMachine tvm_;

    GameMode mode_ = GameMode::PASSENGER_JOURNEY;
    JourneyStage stage_ = JourneyStage::CITY_ARRIVAL;
    int originStationIdx_ = 5;  // Mirpur 10
    int destStationIdx_ = 10;   // Farmgate
    bool hasToppedUp_ = false;
    bool hasRiddenTrain_ = false;
    bool hasTappedOut_ = false;
    bool tvmMenuOpen_ = false;
    bool receiptOpen_ = false;

    InteractionPrompt currentPrompt_;
    JourneyReceipt receipt_;
    std::deque<std::string> messages_;
    std::string activeBanner_;
    float bannerTimer_ = 0.0f;
    SoundEvents soundEvents_;
};
