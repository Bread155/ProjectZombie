#pragma once

#include <algorithm>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

#include "Game.h"

// SaveSystem provides basic file I/O for persisting and restoring GameState.
inline bool saveGame(const GameState &state) {
    std::ofstream out("save.txt");
    if (!out) {
        return false;
    }
    out << state.day << '\n';
    out << state.leaderHP << '\n';
    out << state.survivors << '\n';
    out << state.defense << '\n';
    out << state.beaconProgress << '\n';
    out << state.generatorOn << '\n';
    out << state.leaderClass << '\n';
    out << state.storytellerType << '\n';
    out << state.locationName << '\n';

    const DifficultyConfig &d = state.difficulty;
    out << d.winDays << ' ' << d.resourceYieldMul << ' ' << d.enemyHpMul << ' '
        << d.enemyDmgMul << ' ' << d.buildCostMul << ' ' << d.repairEffMul << ' '
        << d.minEventsPerDay << ' ' << d.maxEventsPerDay << ' '
        << d.escalationEveryNDays << ' ' << d.raidBaseChance << ' '
        << d.hordeNoFuelBonus << ' ' << d.chainEventChance << '\n';

    out << state.inventory.size() << '\n';
    for (const auto &kv : state.inventory) {
        out << kv.first << ' ' << kv.second << '\n';
    }

    std::vector<std::string> completed;
    for (auto it = state.defenseUpgrades.begin(); it != state.defenseUpgrades.end(); ++it) {
        if (it->completed) {
            completed.push_back(it->name);
        }
    }
    out << completed.size() << '\n';
    for (const auto &name : completed) {
        out << name << '\n';
    }

    completed.clear();
    for (auto it = state.beaconUpgrades.begin(); it != state.beaconUpgrades.end(); ++it) {
        if (it->completed) {
            completed.push_back(it->name);
        }
    }
    out << completed.size() << '\n';
    for (const auto &name : completed) {
        out << name << '\n';
    }

    return true;
}

inline bool loadGame(GameState &state) {
    std::ifstream in("save.txt");
    if (!in) {
        return false;
    }

    in >> state.day;
    in >> state.leaderHP;
    in >> state.survivors;
    in >> state.defense;
    in >> state.beaconProgress;
    in >> state.generatorOn;
    in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::getline(in, state.leaderClass);
    std::getline(in, state.storytellerType);
    std::getline(in, state.locationName);

    in >> state.difficulty.winDays >> state.difficulty.resourceYieldMul >> state.difficulty.enemyHpMul
       >> state.difficulty.enemyDmgMul >> state.difficulty.buildCostMul >> state.difficulty.repairEffMul
       >> state.difficulty.minEventsPerDay >> state.difficulty.maxEventsPerDay >> state.difficulty.escalationEveryNDays
       >> state.difficulty.raidBaseChance >> state.difficulty.hordeNoFuelBonus >> state.difficulty.chainEventChance;

    std::size_t invSize = 0;
    in >> invSize;
    state.inventory.clear();
    for (std::size_t i = 0; i < invSize; ++i) {
        std::string key;
        int value = 0;
        in >> key >> value;
        state.inventory[key] = value;
    }

    std::size_t defenseCount = 0;
    in >> defenseCount;
    in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::vector<std::string> defenseNames(defenseCount);
    for (std::size_t i = 0; i < defenseCount; ++i) {
        std::getline(in, defenseNames[i]);
    }

    std::size_t beaconCount = 0;
    in >> beaconCount;
    in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::vector<std::string> beaconNames(beaconCount);
    for (std::size_t i = 0; i < beaconCount; ++i) {
        std::getline(in, beaconNames[i]);
    }

    for (auto it = state.defenseUpgrades.begin(); it != state.defenseUpgrades.end(); ++it) {
        it->completed = std::find(defenseNames.begin(), defenseNames.end(), it->name) != defenseNames.end();
    }
    for (auto it = state.beaconUpgrades.begin(); it != state.beaconUpgrades.end(); ++it) {
        it->completed = std::find(beaconNames.begin(), beaconNames.end(), it->name) != beaconNames.end();
    }

    return true;
}
