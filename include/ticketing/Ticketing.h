#pragma once

#include <string>

#include "utils/DataLoader.h"

// Simulated Rapid Pass travel card (educational recreation; no real payment/RFID).
class TicketCard {
public:
    void reset();
    void issueCard(const std::string& id, int initialBalance);
    bool topUp(int amount);

    bool tapIn(int originStationIdx, int minBalance);
    bool tapOut(int destStationIdx, int fare, int& chargedFareOut);

    bool hasCard() const { return issued_; }
    const std::string& getCardId() const { return cardId_; }
    int getBalance() const { return balance_; }
    bool isTappedIn() const { return tappedIn_; }
    int getOriginStationIndex() const { return originStationIdx_; }
    int getLastFare() const { return lastFare_; }
    int getLastDestStationIndex() const { return lastDestStationIdx_; }

private:
    bool issued_ = false;
    std::string cardId_ = "RP-2026-0106";
    int balance_ = 0;
    bool tappedIn_ = false;
    int originStationIdx_ = -1;
    int lastDestStationIdx_ = -1;
    int lastFare_ = 0;
};

// Reads configurable demo fare parameters from data/fare_matrix.json and calculates journey fares.
class FareCalculator {
public:
    void initialize(const FareConfigData& cfg);
    int calculateFare(int originIdx, int destIdx) const;
    const FareConfigData& getConfig() const { return cfg_; }

private:
    FareConfigData cfg_;
};

// Interactive station Ticket Vending / Add Value Machine (TVM/AVM) controller.
class TicketMachine {
public:
    void initialize(const FareConfigData& cfg);
    std::string buyCard(TicketCard& card) const;
    std::string topUpCard(TicketCard& card, int presetIndex) const;
    const FareConfigData& getConfig() const { return cfg_; }

private:
    FareConfigData cfg_;
};
