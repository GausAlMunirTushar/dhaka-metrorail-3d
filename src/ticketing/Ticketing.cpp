#include "ticketing/Ticketing.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

void TicketCard::reset() {
    issued_ = false;
    cardId_ = "RP-2026-0106";
    balance_ = 0;
    tappedIn_ = false;
    originStationIdx_ = -1;
    lastDestStationIdx_ = -1;
    lastFare_ = 0;
}

void TicketCard::issueCard(const std::string& id, int initialBalance) {
    issued_ = true;
    cardId_ = id;
    balance_ = initialBalance;
    tappedIn_ = false;
    originStationIdx_ = -1;
}

bool TicketCard::topUp(int amount) {
    if (!issued_ || amount <= 0) return false;
    balance_ += amount;
    return true;
}

bool TicketCard::tapIn(int originStationIdx, int minBalance) {
    if (!issued_ || tappedIn_ || balance_ < minBalance) return false;
    tappedIn_ = true;
    originStationIdx_ = originStationIdx;
    return true;
}

bool TicketCard::tapOut(int destStationIdx, int fare, int& chargedFareOut) {
    if (!issued_ || !tappedIn_) return false;
    if (balance_ < fare) return false;
    balance_ -= fare;
    tappedIn_ = false;
    lastDestStationIdx_ = destStationIdx;
    lastFare_ = fare;
    chargedFareOut = fare;
    return true;
}

void FareCalculator::initialize(const FareConfigData& cfg) { cfg_ = cfg; }

int FareCalculator::calculateFare(int originIdx, int destIdx) const {
    const int hops = std::abs(destIdx - originIdx);
    if (hops == 0) return cfg_.baseFare;
    const int raw = cfg_.baseFare + (hops - 1) * cfg_.perStationStep;
    return std::min(cfg_.maxDemoFare, std::max(cfg_.baseFare, raw));
}

void TicketMachine::initialize(const FareConfigData& cfg) { cfg_ = cfg; }

std::string TicketMachine::buyCard(TicketCard& card) const {
    if (card.hasCard()) {
        return "You already have Rapid Pass " + card.getCardId() + " (Balance: " +
               std::to_string(card.getBalance()) + " " + cfg_.currency + ")";
    }
    card.issueCard("RP-2026-0106", cfg_.initialDemoBalance);
    char buf[128];
    std::snprintf(buf, sizeof(buf), "Issued Rapid Pass %s with %d %s",
                  card.getCardId().c_str(), card.getBalance(), cfg_.currency.c_str());
    return buf;
}

std::string TicketMachine::topUpCard(TicketCard& card, int presetIndex) const {
    if (!card.hasCard()) {
        return "Please buy a Rapid Pass card first (Press 1).";
    }
    if (presetIndex < 0 || presetIndex >= static_cast<int>(cfg_.topupPresets.size())) {
        return "Invalid top-up option.";
    }
    const int amount = cfg_.topupPresets[static_cast<size_t>(presetIndex)];
    card.topUp(amount);
    char buf[128];
    std::snprintf(buf, sizeof(buf), "Recharged +%d %s -> New Balance: %d %s",
                  amount, cfg_.currency.c_str(), card.getBalance(), cfg_.currency.c_str());
    return buf;
}
