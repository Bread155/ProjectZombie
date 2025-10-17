#include "Storyteller.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <unordered_map>

#include "Game.h"

namespace {

class WatcherStoryteller : public IStoryteller {
public:
    std::string name() const override { return "Watcher"; }

    void planDayEvents(GameState &state) override {
        std::unordered_map<std::string, double> weights;
        int day = state.day;
        double progress = state.beaconProgress / 100.0;
        weights["raid"] = 0.2 + 0.05 * (day / std::max(1, state.difficulty.escalationEveryNDays));
        weights["horde"] = 0.1 + progress * 0.2;
        weights["scrounge"] = 0.3 + (1.0 - progress) * 0.2;
        weights["calm"] = 0.2;

        std::uniform_real_distribution<double> dist(0.0, 1.0);
        int events = state.difficulty.minEventsPerDay;
        if (state.difficulty.escalationEveryNDays > 0 && day % state.difficulty.escalationEveryNDays == 0) {
            events = state.difficulty.maxEventsPerDay;
        }

        for (int i = 0; i < events; ++i) {
            double roll = dist(state.rng);
            if (roll < weights["raid"]) {
                state.log.push("Watcher foresees raiders probing the defenses.");
                state.defense = std::max(0, state.defense - 1);
                state.leaderHP -= static_cast<int>(8 * state.difficulty.enemyDmgMul);
            } else if (roll < weights["raid"] + weights["horde"]) {
                state.log.push("A steady horde presses against the barricades.");
                state.leaderHP -= static_cast<int>(10 * state.difficulty.enemyDmgMul);
                if (state.defense < 2) {
                    int newFood = std::max(0, state.getInventory("Food") - 2);
                    state.inventory["Food"] = newFood;
                }
            } else if (roll < weights["raid"] + weights["horde"] + weights["scrounge"]) {
                state.log.push("The Watcher hints at a cache nearby. Survivors recover supplies.");
                state.addInventory("Food", static_cast<int>(2 * state.difficulty.resourceYieldMul));
                state.addInventory("Scrap", static_cast<int>(3 * state.difficulty.resourceYieldMul));
            } else {
                state.log.push("A calm evening allows the team to rest.");
                state.leaderHP = std::min(100, state.leaderHP + 5);
            }
        }
    }
};

class TricksterStoryteller : public IStoryteller {
public:
    std::string name() const override { return "Trickster"; }

    void planDayEvents(GameState &state) override {
        std::unordered_map<std::string, double> weights;
        int day = state.day;
        double progress = state.beaconProgress / 100.0;
        int fuel = state.getInventory("Fuel");
        weights["jackpot"] = (fuel < 3 ? 0.05 : 0.15) + 0.05 * std::sin(static_cast<double>(day));
        weights["ambush"] = 0.25 + progress * 0.2 + (fuel == 0 ? state.difficulty.hordeNoFuelBonus : 0.0);
        weights["diplomacy"] = 0.1 + std::max(0, state.survivors - 3) * 0.05;
        weights["nothing"] = 0.2;

        std::uniform_real_distribution<double> dist(0.0, 1.0);
        int minEv = state.difficulty.minEventsPerDay;
        int maxEv = state.difficulty.maxEventsPerDay;
        std::uniform_int_distribution<int> countDist(minEv, maxEv + (day % 2 == 0 ? 1 : 0));
        int events = countDist(state.rng);

        for (int i = 0; i < events; ++i) {
            double roll = dist(state.rng);
            if (roll < weights["jackpot"]) {
                state.log.push("The Trickster gifts an abandoned convoy filled with loot!");
                state.addInventory("Fuel", 2);
                state.addInventory("Medicine", 1);
                state.addInventory("Scrap", 4);
            } else if (roll < weights["jackpot"] + weights["ambush"]) {
                state.log.push("Ambush! Zombies erupt from storm drains in a chaotic swarm.");
                state.leaderHP -= static_cast<int>(12 * state.difficulty.enemyDmgMul);
                if (state.defense < 3) {
                    state.survivors = std::max(0, state.survivors - 1);
                }
                if (dist(state.rng) < state.difficulty.chainEventChance) {
                    state.log.push("Chain event: The noise draws a hungry raider gang!");
                    state.leaderHP -= static_cast<int>(5 * state.difficulty.enemyDmgMul);
                    int newScrap = std::max(0, state.getInventory("Scrap") - 3);
                    state.inventory["Scrap"] = newScrap;
                }
            } else if (roll < weights["jackpot"] + weights["ambush"] + weights["diplomacy"]) {
                state.log.push("Diplomacy! A roaming survivor band shares intel for supplies.");
                if (state.consumeInventory("Food", 2)) {
                    state.defense += 1;
                }
            } else {
                state.log.push("The Trickster vanishes—no events tonight.");
            }
        }
    }
};

} // namespace

std::unique_ptr<IStoryteller> createStoryteller(const std::string &choice) {
    if (choice == "Watcher") {
        return std::make_unique<WatcherStoryteller>();
    }
    if (choice == "Trickster") {
        return std::make_unique<TricksterStoryteller>();
    }
    return std::make_unique<WatcherStoryteller>();
}
