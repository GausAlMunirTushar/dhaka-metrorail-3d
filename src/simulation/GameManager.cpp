#include "simulation/GameManager.h"

#include <cmath>
#include <cstdio>

#include "core/Config.h"

void GameManager::initialize(const LoadedMetroData& data) {
    data_ = data;
    route_.initialize(data_);
    stationBuilder_.initialize();

    stations_.clear();
    const int opCount = route_.getOperationalCount();
    stations_.resize(static_cast<size_t>(opCount));
    for (int i = 0; i < opCount; ++i) {
        stations_[static_cast<size_t>(i)].initialize(i, route_.getStation(i));
    }

    city_.initialize(route_.getStations());
    fareCalc_.initialize(data_.fare);
    tvm_.initialize(data_.fare);

    southTrain_.initialize(TravelDirection::SOUTHBOUND, route_.getStationZ(data_.defaultStartIndex) - 180.0f);
    northTrain_.initialize(TravelDirection::NORTHBOUND, route_.getStationZ(data_.defaultStartIndex) + 210.0f);

    reset(data_.defaultStartIndex, data_.defaultDestIndex);
}

void GameManager::shutdown() {
    southTrain_.shutdown();
    northTrain_.shutdown();
    city_.shutdown();
    stationBuilder_.shutdown();
    route_.shutdown();
}

void GameManager::reset(int startStationIdx, int destStationIdx) {
    const int opCount = route_.getOperationalCount();
    originStationIdx_ = MathUtils::clamp(startStationIdx >= 0 ? startStationIdx : data_.defaultStartIndex, 0, opCount - 1);
    destStationIdx_ = MathUtils::clamp(destStationIdx >= 0 ? destStationIdx : data_.defaultDestIndex, 0, opCount - 1);
    if (destStationIdx_ == originStationIdx_) {
        destStationIdx_ = (originStationIdx_ + 5) % opCount;
    }

    for (auto& st : stations_) {
        st.getEntryGate().reset();
        st.getExitGate().reset();
    }

    card_.reset();
    hasToppedUp_ = false;
    hasRiddenTrain_ = false;
    hasTappedOut_ = false;
    tvmMenuOpen_ = false;
    receiptOpen_ = false;
    receipt_ = {};
    stage_ = JourneyStage::CITY_ARRIVAL;

    // Position both 6-car trains so the southbound train approaches the starting station shortly after arrival!
    southCtrl_.initialize(&southTrain_, &route_, TravelDirection::SOUTHBOUND, originStationIdx_, 210.0f);
    northCtrl_.initialize(&northTrain_, &route_, TravelDirection::NORTHBOUND, originStationIdx_, 260.0f);

    const Vec3 spawn = stations_[static_cast<size_t>(originStationIdx_)].getStreetSpawnPosition();
    player_.reset(spawn);
    companions_.reset(spawn);

    messages_.clear();
    activeBanner_.clear();
    bannerTimer_ = 0.0f;
    postMessage("Welcome to Dhaka Metro Rail (MRT Line-6) at " + route_.getStation(originStationIdx_).name + "!");
    postMessage("Avatars: Tushar, Afia & Bulbul. Press 3/4/5 for Drone, ,/. for All 16 Stations, L for PA Voice.");
    triggerLiveAnnouncement();
}

void GameManager::setGameMode(GameMode mode) {
    mode_ = mode;
    if (mode == GameMode::FULL_LINE_TOUR) {
        reset(0, route_.getOperationalCount() - 1); // Uttara North -> Motijheel full 16-station tour
        postMessage("Mode: Full 16-Station Line Tour (Uttara North -> Motijheel)");
    } else if (mode == GameMode::FREE_EXPLORE) {
        postMessage("Mode: Free Explore (All AFC gates unlocked; use M to visit any station)");
    } else {
        postMessage("Mode: Passenger Journey (Complete 12-stage Rapid Pass trip)");
    }
}

const char* GameManager::getGameModeName() const {
    switch (mode_) {
        case GameMode::PASSENGER_JOURNEY: return "Passenger Journey";
        case GameMode::FULL_LINE_TOUR:    return "Full 16-Station Tour";
        case GameMode::FREE_EXPLORE:      return "Free Explore / Drone";
    }
    return "Passenger Journey";
}

void GameManager::selectDestination(int stationIdx) {
    if (stationIdx < 0 || stationIdx >= static_cast<int>(route_.getStations().size())) return;
    const StationData& st = route_.getStation(stationIdx);
    if (!st.operational) {
        postMessage("Kamalapur is a FUTURE EXTENSION (not operational yet). Choose 01-16.");
        soundEvents_.afcBeepError = true;
        return;
    }
    destStationIdx_ = stationIdx;
    postMessage("Destination set: " + st.name + " (" + st.code + ")");
    soundEvents_.tvmClick = true;
}

void GameManager::teleportToStation(int stationIdx) {
    if (stationIdx < 0 || stationIdx >= route_.getOperationalCount()) return;
    const Vec3 spawn = stations_[static_cast<size_t>(stationIdx)].getStreetSpawnPosition();
    player_.teleportTo(spawn, 0.0f);
    companions_.reset(spawn);
    originStationIdx_ = stationIdx;
    if (destStationIdx_ == originStationIdx_) {
        destStationIdx_ = (originStationIdx_ == route_.getOperationalCount() - 1) ? 0 : (route_.getOperationalCount() - 1);
    }
    southCtrl_.reset(stationIdx, 160.0f);
    northCtrl_.reset(stationIdx, 195.0f);
    const StationData& st = route_.getStation(stationIdx);
    activeBanner_ = "STATION " + std::to_string(st.id) + "/16: " + st.name + " (" + st.code + ")  -  " + st.landmark;
    bannerTimer_ = 6.5f;
    soundEvents_.stationArrivalChime = true;
    {
        char kbuf[32];
        std::snprintf(kbuf, sizeof(kbuf), "arrive_%02d", st.id);
        soundEvents_.announcementKey = kbuf;
    }
    soundEvents_.announcementText =
        "<rate absspeed='-1'>Shaa-gotom. Apni ekhon " + st.name + " metro station-ey achhen."
        "<silence msec='380'/>Welcome to " + st.name + " metro station.</rate>";
    postMessage("Viewing Station " + std::to_string(st.id) + "/16: " + st.name + " (" + st.landmark + ")");
}

void GameManager::cycleStationTour(int delta) {
    const int opCount = route_.getOperationalCount();
    const int cur = getNearestStationIndex();
    const int next = (cur + delta + opCount) % opCount;
    teleportToStation(next);
}

void GameManager::triggerLiveAnnouncement() {
    const MetroTrain& tr = getFocusTrain();
    const TrainController& ctrl = getFocusTrainController();
    const std::string bound = (tr.getDirection() == TravelDirection::SOUTHBOUND) ? "Motijheel" : "Uttara North";
    const std::string nextSt = ctrl.getNextStationName();
    const std::string banglaDisplay = "Ei train-ti " + bound + " jabe, Poroborti: " + nextSt;
    const std::string engDisplay = "This train is bound for " + bound + ". Next station, " + nextSt + ".";
    activeBanner_ = "PA (BN+EN): " + banglaDisplay + " | " + engDisplay;
    bannerTimer_ = 8.5f;
    soundEvents_.stationArrivalChime = true;
    {
        char kbuf[32];
        const int targetId = route_.getStation(ctrl.getTargetStationIndex()).id;
        std::snprintf(kbuf, sizeof(kbuf), "next_%s_%02d",
                      tr.getDirection() == TravelDirection::SOUTHBOUND ? "south" : "north", targetId);
        soundEvents_.announcementKey = kbuf;
    }
    soundEvents_.announcementText =
        "<rate absspeed='-1'>Ei train-tee " + bound + " obhi-mookhey jaa-bey. Porobortee station, " + nextSt + "."
        "<silence msec='450'/>" + engDisplay + "</rate>";
    postMessage("PA [Bangla -> English]: " + banglaDisplay + " | " + engDisplay);
}

std::string GameManager::getLiveLedTickerText() const {
    const MetroTrain& tr = getFocusTrain();
    const TrainController& ctrl = getFocusTrainController();
    const std::string bound = (tr.getDirection() == TravelDirection::SOUTHBOUND) ? "MOTIJHEEL" : "UTTARA NORTH";
    const std::string nextSt = ctrl.getNextStationName();
    const int idx = ctrl.getTargetStationIndex();
    return "MRT LINE-6  |  THIS TRAIN IS BOUND FOR " + bound + "   >>   NEXT STATION (" +
           std::to_string(idx + 1) + "/16): " + nextSt;
}

void GameManager::advanceTrainsNow() {
    southCtrl_.advanceNow();
    northCtrl_.advanceNow();
    postMessage("Train schedule advanced.");
}

void GameManager::postMessage(const std::string& msg) {
    messages_.push_front(msg);
    if (messages_.size() > 5) messages_.pop_back();
    std::printf("[metro] %s\n", msg.c_str());
    std::fflush(stdout);
}

int GameManager::getNearestStationIndex() const {
    return route_.findNearestStationIndex(player_.getPosition().z);
}

const MetroTrain& GameManager::getFocusTrain() const {
    if (player_.getBoardedTrainSlot() == 1) return northTrain_;
    if (player_.getBoardedTrainSlot() == 0) return southTrain_;
    return (destStationIdx_ < originStationIdx_) ? northTrain_ : southTrain_;
}

const TrainController& GameManager::getFocusTrainController() const {
    if (player_.getBoardedTrainSlot() == 1) return northCtrl_;
    if (player_.getBoardedTrainSlot() == 0) return southCtrl_;
    return (destStationIdx_ < originStationIdx_) ? northCtrl_ : southCtrl_;
}

void GameManager::update(float dt, float moveFwd, float moveRight, bool sprint, bool jumpPressed, bool paused) {
    if (paused) return;

    if (bannerTimer_ > 0.0f) {
        bannerTimer_ = std::max(0.0f, bannerTimer_ - dt);
        if (bannerTimer_ <= 0.0f) activeBanner_.clear();
    }

    // 1. Update trains & city traffic
    southCtrl_.update(dt);
    northCtrl_.update(dt);
    city_.update(dt);

    const bool focusSouth = (player_.getBoardedTrainSlot() == 0) ||
                            (player_.getBoardedTrainSlot() < 0 && destStationIdx_ >= originStationIdx_);
    const bool sDoor = southCtrl_.consumeDoorChimeEvent();
    const bool nDoor = northCtrl_.consumeDoorChimeEvent();
    const bool sArr = southCtrl_.consumeArrivalChimeEvent();
    const bool nArr = northCtrl_.consumeArrivalChimeEvent();
    const bool sDep = southCtrl_.consumeDepartureEvent();
    const bool nDep = northCtrl_.consumeDepartureEvent();

    if (sDoor || nDoor) {
        soundEvents_.doorChime = true;
        if ((focusSouth && sDoor) || (!focusSouth && nDoor)) {
            activeBanner_ = "PA: Dorja bondho hochhe | Doors are closing. Please stand clear.";
            bannerTimer_ = 5.5f;
            soundEvents_.announcementKey = "doors_closing";
            soundEvents_.announcementText =
                "<rate absspeed='-1'>Dorja bondho hochhey. Doya korey dorja thekey doorey daraan."
                "<silence msec='380'/>Doors are closing. Please stand clear of the doors.</rate>";
        }
    }
    if (sArr || nArr) {
        soundEvents_.stationArrivalChime = true;
        const bool isFocus = (focusSouth && sArr) || (!focusSouth && nArr);
        const TrainController& ctrl = (focusSouth && sArr) ? southCtrl_ : northCtrl_;
        const StationData& stData = route_.getStation(ctrl.getCurrentStationIndex());
        const std::string stName = stData.name;
        const std::string sideBn = (focusSouth && sArr) ? "Baam" : "Daan";
        const std::string sideEn = (focusSouth && sArr) ? "left" : "right";
        if (isFocus) {
            activeBanner_ = "PA: " + stName + " station | Now arriving at " + stName + ". Doors open on the " + sideEn + ".";
            bannerTimer_ = 8.0f;
            char kbuf[32];
            std::snprintf(kbuf, sizeof(kbuf), "arrive_%02d", stData.id);
            soundEvents_.announcementKey = kbuf;
            soundEvents_.announcementText =
                "<rate absspeed='-1'>Amra ekhon " + stName + " station-ey pouchhey gechhee. " +
                sideBn + " diker dorja khulbey.<silence msec='420'/>"
                "We are now arriving at " + stName + ". Please mind the gap. Doors will open on the " + sideEn + ".</rate>";
        }
        if (player_.isOnTrain()) {
            if (ctrl.getCurrentStationIndex() == destStationIdx_) {
                postMessage("Arrived at destination: " + stName + "! Doors opening - walk out to alight.");
            } else {
                postMessage("Station stop: " + stName + " (Next: " + ctrl.getNextStationName() + ")");
            }
        }
    }
    if (sDep || nDep) {
        const bool isFocus = (focusSouth && sDep) || (!focusSouth && nDep);
        if (isFocus) {
            const TrainController& ctrl = (focusSouth && sDep) ? southCtrl_ : northCtrl_;
            const MetroTrain& ftr = (focusSouth && sDep) ? southTrain_ : northTrain_;
            const bool headingSouth = (ftr.getDirection() == TravelDirection::SOUTHBOUND);
            const std::string bound = headingSouth ? "Motijheel" : "Uttara North";
            const StationData& nextData = route_.getStation(ctrl.getTargetStationIndex());
            const std::string nextSt = nextData.name;
            activeBanner_ = "PA: Ei train-ti " + bound + " jabe, Poroborti: " + nextSt + " | Next: " + nextSt;
            bannerTimer_ = 8.5f;
            char kbuf[32];
            std::snprintf(kbuf, sizeof(kbuf), "next_%s_%02d", headingSouth ? "south" : "north", nextData.id);
            soundEvents_.announcementKey = kbuf;
            soundEvents_.announcementText =
                "<rate absspeed='-1'>Ei train-tee " + bound + " obhi-mookhey jaa-bey. Porobortee station, " + nextSt + "."
                "<silence msec='450'/>This train is bound for " + bound + ". Next station, " + nextSt + ".</rate>";
            postMessage("PA [Bangla -> English]: Bound for " + bound + ", Next station: " + nextSt);
        }
    }

    // 2. Update station AFC gates & synchronized PSD doors
    for (auto& st : stations_) {
        st.update(dt, southCtrl_.getDoorOpenAt(st.getIndex()), northCtrl_.getDoorOpenAt(st.getIndex()));
    }

    // 3. Update active player & companion avatars (Tushar, Afia, Bulbul)
    const bool freeExp = (mode_ == GameMode::FREE_EXPLORE);
    player_.update(dt, moveFwd, moveRight, sprint, jumpPressed, stations_, collision_,
                   southTrain_, northTrain_, freeExp);
    companions_.update(dt, player_, southTrain_, northTrain_);

    if (player_.isOnTrain()) hasRiddenTrain_ = true;

    // 4. Update interaction prompt & 12-stage journey state
    updateInteractionPrompt();
    updateJourneyStage();
}

void GameManager::updateInteractionPrompt() {
    currentPrompt_ = {};
    const Vec3 p = player_.getPosition();
    const int stIdx = getNearestStationIndex();
    const Station& st = stations_[static_cast<size_t>(stIdx)];

    if (player_.isOnTrain()) {
        const MetroTrain& tr = (player_.getBoardedTrainSlot() == 0) ? southTrain_ : northTrain_;
        if (tr.getDoorOpen() > 0.55f) {
            currentPrompt_ = {InteractKind::ALIGHT_TRAIN, stIdx,
                              "[E] Alight onto " + st.getData().name + " Platform (or walk out door)"};
        } else {
            currentPrompt_ = {InteractKind::SIT_IN_TRAIN, stIdx,
                              player_.isSeated() ? "[E] Stand Up Inside Coach" : "[E] Sit on Metro Seat (City View)"};
        }
        return;
    }

    // Platform direct boarding prompt when train doors are open
    if (p.y > Config::PLATFORM_Y - 1.2f) {
        if (southTrain_.getDoorOpen() > 0.55f && p.x < 0.0f &&
            std::fabs(p.z - southTrain_.getCenterZ()) < Config::TRAIN_TOTAL_LENGTH * 0.5f) {
            currentPrompt_ = {InteractKind::BOARD_SOUTH_TRAIN, stIdx,
                              "[E] Board 6-Car Metro Train (-> Motijheel)"};
            return;
        }
        if (northTrain_.getDoorOpen() > 0.55f && p.x > 0.0f &&
            std::fabs(p.z - northTrain_.getCenterZ()) < Config::TRAIN_TOTAL_LENGTH * 0.5f) {
            currentPrompt_ = {InteractKind::BOARD_NORTH_TRAIN, stIdx,
                              "[E] Board 6-Car Metro Train (-> Uttara North)"};
            return;
        }
    }

    // Concourse interactables
    if (std::fabs(p.y - Config::CONCOURSE_Y) < 1.8f) {
        if ((p - st.getTvmPosition()).length() < Config::INTERACT_RANGE) {
            currentPrompt_ = {InteractKind::TVM_MACHINE, stIdx,
                              card_.hasCard() ? "[E] Open Rapid Pass Top-Up / AVM Machine"
                                              : "[E] Buy Rapid Pass Card at TVM"};
            return;
        }
        if ((p - st.getTicketCounterPosition()).length() < Config::INTERACT_RANGE) {
            currentPrompt_ = {InteractKind::TICKET_COUNTER, stIdx, "[E] Ticket Counter (Buy / Top-Up Rapid Pass)"};
            return;
        }
        if ((p - st.getCustomerServicePosition()).length() < Config::INTERACT_RANGE) {
            currentPrompt_ = {InteractKind::CUSTOMER_SERVICE, stIdx, "[E] Customer Service Desk (Check Card)"};
            return;
        }
        if ((p - st.getEntryGatePosition()).length() < Config::INTERACT_RANGE) {
            currentPrompt_ = {InteractKind::AFC_ENTRY, stIdx, "[E] Tap Rapid Pass at ENTRY AFC Gate"};
            return;
        }
        if ((p - st.getExitGatePosition()).length() < Config::INTERACT_RANGE) {
            currentPrompt_ = {InteractKind::AFC_EXIT, stIdx, "[E] Tap Rapid Pass at EXIT AFC Gate"};
            return;
        }
    }
}

void GameManager::triggerInteract() {
    if (currentPrompt_.kind == InteractKind::NONE) return;
    Station& st = stations_[static_cast<size_t>(currentPrompt_.stationIndex)];

    switch (currentPrompt_.kind) {
        case InteractKind::TVM_MACHINE:
        case InteractKind::TICKET_COUNTER:
            tvmMenuOpen_ = !tvmMenuOpen_;
            soundEvents_.tvmClick = true;
            break;

        case InteractKind::CUSTOMER_SERVICE:
            if (!card_.hasCard()) {
                postMessage("Customer Service: Visit the TVM nearby to obtain a Rapid Pass card.");
            } else {
                postMessage("Customer Service: Card " + card_.getCardId() + " | Balance: " +
                            std::to_string(card_.getBalance()) + " " + fareCalc_.getConfig().currency +
                            (card_.isTappedIn() ? " (TAPPED IN)" : " (READY)"));
            }
            soundEvents_.tvmClick = true;
            break;

        case InteractKind::AFC_ENTRY: {
            if (mode_ == GameMode::FREE_EXPLORE) {
                st.getEntryGate().triggerOpen();
                soundEvents_.afcBeepOk = true;
                postMessage("AFC Entry Gate opened (Free Explore mode).");
                break;
            }
            if (!card_.hasCard()) {
                st.getEntryGate().triggerReject();
                soundEvents_.afcBeepError = true;
                postMessage("Gate closed: No Rapid Pass card! Visit TVM on the left first.");
                break;
            }
            if (card_.isTappedIn()) {
                st.getEntryGate().triggerReject();
                soundEvents_.afcBeepError = true;
                postMessage("Already tapped in at " + route_.getStation(card_.getOriginStationIndex()).name +
                            "! Cannot tap in twice without tapping out.");
                break;
            }
            const int minBal = fareCalc_.getConfig().minEntryBalance;
            if (!card_.tapIn(st.getIndex(), minBal)) {
                st.getEntryGate().triggerReject();
                soundEvents_.afcBeepError = true;
                postMessage("Insufficient balance (min " + std::to_string(minBal) +
                            " BDT Demo)! Please recharge at TVM.");
                break;
            }
            originStationIdx_ = st.getIndex();
            st.getEntryGate().triggerOpen();
            soundEvents_.afcBeepOk = true;
            postMessage("TAP-IN SUCCESS at " + st.getData().name + "! Walk through with Afia & Bulbul.");
            break;
        }

        case InteractKind::AFC_EXIT: {
            if (mode_ == GameMode::FREE_EXPLORE) {
                st.getExitGate().triggerOpen();
                soundEvents_.afcBeepOk = true;
                postMessage("AFC Exit Gate opened (Free Explore mode).");
                break;
            }
            if (!card_.hasCard() || !card_.isTappedIn()) {
                st.getExitGate().triggerReject();
                soundEvents_.afcBeepError = true;
                postMessage("Exit Gate: No active tap-in found on card.");
                break;
            }
            const int orig = card_.getOriginStationIndex();
            const int dest = st.getIndex();
            const int fare = fareCalc_.calculateFare(orig, dest);
            int charged = 0;
            if (!card_.tapOut(dest, fare, charged)) {
                st.getExitGate().triggerReject();
                soundEvents_.afcBeepError = true;
                postMessage("Insufficient balance (" + std::to_string(card_.getBalance()) + " < " +
                            std::to_string(fare) + ")! Recharge at Customer Service / TVM.");
                break;
            }
            hasTappedOut_ = true;
            st.getExitGate().triggerOpen();
            soundEvents_.afcBeepOk = true;

            receipt_.valid = true;
            receipt_.originName = route_.getStation(orig).name;
            receipt_.destName = st.getData().name;
            receipt_.stops = std::abs(dest - orig);
            receipt_.fare = charged;
            receipt_.remainingBalance = card_.getBalance();
            receipt_.currency = fareCalc_.getConfig().currency;

            postMessage("TAP-OUT SUCCESS! Demo Fare: " + std::to_string(charged) + " " + receipt_.currency +
                        " | Remaining: " + std::to_string(card_.getBalance()));
            break;
        }

        case InteractKind::BOARD_SOUTH_TRAIN:
            player_.boardTrain(southTrain_, 0);
            postMessage("Tushar, Afia & Bulbul boarded Southbound MRT-6 (-> Motijheel)!");
            break;

        case InteractKind::BOARD_NORTH_TRAIN:
            player_.boardTrain(northTrain_, 1);
            postMessage("Tushar, Afia & Bulbul boarded Northbound MRT-6 (-> Uttara North)!");
            break;

        case InteractKind::SIT_IN_TRAIN:
            player_.toggleSitOnTrain();
            break;

        case InteractKind::ALIGHT_TRAIN: {
            const MetroTrain& tr = (player_.getBoardedTrainSlot() == 0) ? southTrain_ : northTrain_;
            player_.alightTrain(tr);
            postMessage("Alighted at " + st.getData().name + ". Take escalator down to Exit AFC gate.");
            break;
        }

        default: break;
    }
}

void GameManager::handleTvmAction(int option) {
    if (!tvmMenuOpen_) return;
    soundEvents_.tvmClick = true;
    if (option == 1) {
        postMessage(tvm_.buyCard(card_));
    } else if (option >= 2 && option <= 4) {
        const std::string res = tvm_.topUpCard(card_, option - 2);
        if (card_.hasCard()) hasToppedUp_ = true;
        postMessage(res);
    }
}

void GameManager::updateJourneyStage() {
    const Vec3 p = player_.getPosition();
    const int nearSt = getNearestStationIndex();

    if (hasTappedOut_ && p.y < 1.5f) {
        if (stage_ != JourneyStage::CITY_EXIT_COMPLETE) {
            stage_ = JourneyStage::CITY_EXIT_COMPLETE;
            receiptOpen_ = true;
            postMessage("Journey complete! Viewing Rapid Pass Journey Summary.");
        }
        return;
    }
    if (hasTappedOut_) {
        stage_ = JourneyStage::CITY_EXIT_COMPLETE;
        return;
    }
    if (player_.isOnTrain()) {
        const TrainController& ctrl = (player_.getBoardedTrainSlot() == 0) ? southCtrl_ : northCtrl_;
        if (ctrl.getCurrentStationIndex() == destStationIdx_ && ctrl.areDoorsOpenAt(destStationIdx_)) {
            stage_ = JourneyStage::ALIGHTING;
        } else {
            stage_ = JourneyStage::RIDING;
        }
        return;
    }
    if (hasRiddenTrain_ && card_.isTappedIn()) {
        stage_ = JourneyStage::TAP_OUT;
        return;
    }
    if (card_.isTappedIn() && p.y >= Config::PLATFORM_Y - 0.8f) {
        const bool southWant = destStationIdx_ >= originStationIdx_;
        const TrainController& ctrl = southWant ? southCtrl_ : northCtrl_;
        stage_ = ctrl.areDoorsOpenAt(nearSt) ? JourneyStage::BOARDING : JourneyStage::WAIT_FOR_TRAIN;
        return;
    }
    if (card_.isTappedIn()) {
        stage_ = JourneyStage::GO_TO_PLATFORM;
        return;
    }
    if (card_.hasCard() && hasToppedUp_) {
        stage_ = JourneyStage::TAP_IN;
        return;
    }
    if (card_.hasCard()) {
        stage_ = JourneyStage::TOP_UP;
        return;
    }
    if (p.y >= Config::CONCOURSE_Y - 0.6f) {
        stage_ = JourneyStage::CARD_ACQUISITION;
        return;
    }
    if (p.y > 0.6f) {
        stage_ = JourneyStage::STATION_ENTRY;
        return;
    }
    stage_ = JourneyStage::CITY_ARRIVAL;
}

const char* GameManager::getStageTitle() const {
    switch (stage_) {
        case JourneyStage::CITY_ARRIVAL:       return "1. City Arrival";
        case JourneyStage::STATION_ENTRY:      return "2. Station Entry";
        case JourneyStage::CARD_ACQUISITION:   return "3. Card Acquisition";
        case JourneyStage::TOP_UP:             return "4. Rapid Pass Top-Up";
        case JourneyStage::TAP_IN:             return "5. AFC Tap-In";
        case JourneyStage::GO_TO_PLATFORM:     return "6. Concourse -> Platform";
        case JourneyStage::WAIT_FOR_TRAIN:     return "7. Waiting for Train";
        case JourneyStage::BOARDING:           return "8. Boarding 6-Car Metro";
        case JourneyStage::RIDING:             return "9. Elevated Dhaka Ride";
        case JourneyStage::ALIGHTING:          return "10. Alighting at Destination";
        case JourneyStage::TAP_OUT:            return "11. AFC Exit Tap-Out";
        case JourneyStage::CITY_EXIT_COMPLETE: return "12. Journey Complete";
    }
    return "";
}

std::string GameManager::getCurrentObjective() const {
    const std::string origName = route_.getStation(originStationIdx_).name;
    const std::string destName = route_.getStation(destStationIdx_).name;
    const bool southWant = destStationIdx_ >= originStationIdx_;

    switch (stage_) {
        case JourneyStage::CITY_ARRIVAL:
            return "Walk forward up the " + origName + " street escalator into the station concourse.";
        case JourneyStage::STATION_ENTRY:
            return "Ride the escalator up to the concourse floor (Y = 5.5 m).";
        case JourneyStage::CARD_ACQUISITION:
            return "Walk to the glowing TVM / Ticket Counter on the left and press E to buy a Rapid Pass.";
        case JourneyStage::TOP_UP:
            return "Optional: Recharge your Rapid Pass at the TVM, or proceed to the Entry AFC Gate.";
        case JourneyStage::TAP_IN:
            return "Walk to the Entry AFC Gate (green sign) and press E to tap in.";
        case JourneyStage::GO_TO_PLATFORM:
            return std::string("Walk through the open gate and take the ") +
                   (southWant ? "LEFT (West) escalator to Motijheel platform."
                              : "RIGHT (East) escalator to Uttara North platform.");
        case JourneyStage::WAIT_FOR_TRAIN:
            return "Wait behind the yellow safety line for the 6-car Dhaka Metro train (press T to speed arrival).";
        case JourneyStage::BOARDING:
            return "Doors are open! Walk into the metro coach (or press E) with Afia & Bulbul.";
        case JourneyStage::RIDING:
            return "Enjoy the elevated Dhaka skyline! Destination: " + destName + " (press E to sit, 4/5 for Drone).";
        case JourneyStage::ALIGHTING:
            return "Arrived at " + destName + "! Walk out through the open doors (or press E) to alight.";
        case JourneyStage::TAP_OUT:
            return "Go down the escalator to concourse, walk to Exit AFC Gate (orange sign), and press E to tap out.";
        case JourneyStage::CITY_EXIT_COMPLETE:
            return "Descend the street escalator back to Dhaka street level to view your journey receipt!";
    }
    return "";
}

SoundEvents GameManager::consumeSoundEvents() {
    SoundEvents ev = soundEvents_;
    soundEvents_ = {};
    return ev;
}

void GameManager::render(const Vec3& cameraPos, float nightFactor, bool hideActiveAvatarHead) const {
    city_.render(cameraPos, nightFactor);
    route_.render(cameraPos);

    for (const auto& st : stations_) {
        const float distZ = std::fabs(st.getZ() - cameraPos.z);
        const bool detailed = distZ <= Config::STATION_INTERIOR_RADIUS;
        const bool showInnerSigns = detailed && distZ <= 68.0f && cameraPos.y <= 20.0f;
        const std::string sEta = detailed ? southCtrl_.formatEtaForStation(st.getIndex()) : "";
        const std::string nEta = detailed ? northCtrl_.formatEtaForStation(st.getIndex()) : "";
        st.render(stationBuilder_, detailed, showInnerSigns, nightFactor, sEta, nEta);
    }

    southTrain_.render(cameraPos, nightFactor, southCtrl_.getNextStationName());
    northTrain_.render(cameraPos, nightFactor, northCtrl_.getNextStationName());

    // Render all three team-member avatars (Tushar, Afia, Bulbul)
    const int activeIdx = player_.getActiveIndex();
    for (int i = 0; i < 3; ++i) {
        const bool hideHead = (i == activeIdx) && hideActiveAvatarHead;
        player_.getAvatar(i).render(true, hideHead);
    }
}
