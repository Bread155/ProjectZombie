#pragma once

#include <functional>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "AudioManager.h"
#include "DataStructures.h"
#include "UpgradeTree.h"
#include "Storyteller.h"

// Difficulty configuration struct holds tuning parameters for modes.
struct DifficultyConfig {
    int winDays = 10;
    double resourceYieldMul = 1.0;
    double enemyHpMul = 1.0;
    double enemyDmgMul = 1.0;
    double buildCostMul = 1.0;
    double repairEffMul = 1.0;
    int minEventsPerDay = 1;
    int maxEventsPerDay = 2;
    int escalationEveryNDays = 3;
    double raidBaseChance = 0.2;
    double hordeNoFuelBonus = 0.1;
    double chainEventChance = 0.1;
};

DifficultyConfig easyConfig();
DifficultyConfig hardConfig();

// GameState aggregates all mutable state driving the simulation.
struct GameState {
    int day = 1;
    int leaderHP = 100;
    int survivors = 5;
    int defense = 1;
    int beaconProgress = 0;
    bool generatorOn = false;
    bool running = true;
    std::string leaderClass;
    std::string storytellerType;
    std::string locationName = "Base";
    DifficultyConfig difficulty = easyConfig();
    std::unordered_map<std::string, int> inventory{
        {"Food", 10},
        {"Water", 10},
        {"Medicine", 3},
        {"Scrap", 15},
        {"Fuel", 6},
        {"Power", 0}
    };
    EventLog log;
    UndoStack undo;
    ActionQueue actionQueue;
    LocationMap map;
    LocationNode *currentLocation = nullptr;
    UpgradeTree defenseUpgrades;
    UpgradeTree beaconUpgrades;
    std::unique_ptr<IStoryteller> storyteller;
    std::mt19937 rng{std::random_device{}()};

    int getInventory(const std::string &resource) const;
    void addInventory(const std::string &resource, int amount);
    bool consumeInventory(const std::string &resource, int amount);
};

// Game orchestrates menus, daily planning, storytellers, and persistence.
class Game {
public:
    Game();
    void run();

private:
    void resetState();
    void setupMap();
    void buildUpgradeTrees();
    void applyLeaderBonus(const std::string &leader);

    void printInventory() const;
    void printMap() const;

    void planningPhase();
    void resolveActions();
    void planScavenge();
    void planCraft();
    void planBuildDefense();
    void planRepairBeacon();
    void planTravel();
    void undoLast();

    bool canPurchase(UpgradeTree::Node &node);
    void purchaseUpgrade(UpgradeTree::Node &node);

    void nightlyUpkeep();
    void resolveRaid(int waves);

    void runDay();
    void newGame();
    void loadGameFromDisk();

    void ensureStoryteller();

    GameState state;
    AudioManager audio;
};
