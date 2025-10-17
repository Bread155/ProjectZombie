#include "Game.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <queue>
#include <vector>

#include "Entities.h"
#include "SaveSystem.h"
#include "Storyteller.h"

DifficultyConfig easyConfig() {
    DifficultyConfig cfg;
    cfg.winDays = 8;
    cfg.resourceYieldMul = 1.3;
    cfg.enemyHpMul = 0.8;
    cfg.enemyDmgMul = 0.8;
    cfg.buildCostMul = 0.8;
    cfg.repairEffMul = 1.2;
    cfg.minEventsPerDay = 1;
    cfg.maxEventsPerDay = 2;
    cfg.escalationEveryNDays = 4;
    cfg.raidBaseChance = 0.15;
    cfg.hordeNoFuelBonus = 0.05;
    cfg.chainEventChance = 0.05;
    return cfg;
}

DifficultyConfig hardConfig() {
    DifficultyConfig cfg;
    cfg.winDays = 12;
    cfg.resourceYieldMul = 0.8;
    cfg.enemyHpMul = 1.3;
    cfg.enemyDmgMul = 1.3;
    cfg.buildCostMul = 1.2;
    cfg.repairEffMul = 0.8;
    cfg.minEventsPerDay = 2;
    cfg.maxEventsPerDay = 3;
    cfg.escalationEveryNDays = 2;
    cfg.raidBaseChance = 0.25;
    cfg.hordeNoFuelBonus = 0.2;
    cfg.chainEventChance = 0.2;
    return cfg;
}

int GameState::getInventory(const std::string &resource) const {
    auto it = inventory.find(resource);
    return it == inventory.end() ? 0 : it->second;
}

void GameState::addInventory(const std::string &resource, int amount) {
    inventory[resource] += amount;
}

bool GameState::consumeInventory(const std::string &resource, int amount) {
    int &value = inventory[resource];
    if (value < amount) {
        return false;
    }
    value -= amount;
    return true;
}

Game::Game() {
    setupMap();
    buildUpgradeTrees();
}

void Game::resetState() {
    state = GameState{};
    setupMap();
    buildUpgradeTrees();
}

void Game::setupMap() {
    state.map = LocationMap();
    state.map.addLocation("Hospital", {{"Food", 1}, {"Scrap", 2}});
    state.map.addLocation("Pharmacy", {{"Food", 1}, {"Medicine", 2}});
    state.map.addLocation("Warehouse", {{"Food", 3}, {"Scrap", 4}});
    state.map.addLocation("Gas Station", {{"Fuel", 2}, {"Scrap", 1}});
    state.currentLocation = state.map.front();
    if (state.currentLocation) {
        state.locationName = state.currentLocation->name;
    }
}

void Game::buildUpgradeTrees() {
    auto defenseRoot = std::make_unique<UpgradeTree::Node>();
    defenseRoot->name = "Walls";
    defenseRoot->cost = {{"Scrap", 5}};
    defenseRoot->apply = [](GameState &s) {
        s.defense += 1;
        s.log.push("Defense upgraded: Walls");
    };

    auto spikes = std::make_unique<UpgradeTree::Node>();
    spikes->name = "Spikes";
    spikes->cost = {{"Scrap", 7}};
    spikes->apply = [](GameState &s) {
        s.defense += 1;
        s.log.push("Defense upgraded: Spikes");
    };
    spikes->prerequisites.push_back(defenseRoot.get());

    auto turret = std::make_unique<UpgradeTree::Node>();
    turret->name = "Turret";
    turret->cost = {{"Scrap", 10}, {"Fuel", 1}};
    turret->apply = [](GameState &s) {
        s.defense += 1;
        s.log.push("Defense upgraded: Turret");
    };
    turret->prerequisites.push_back(spikes.get());

    auto fence = std::make_unique<UpgradeTree::Node>();
    fence->name = "Electrified Fence";
    fence->cost = {{"Scrap", 12}, {"Fuel", 2}};
    fence->apply = [](GameState &s) {
        s.defense += 1;
        s.generatorOn = true;
        s.log.push("Defense upgraded: Electrified Fence");
    };
    fence->prerequisites.push_back(turret.get());

    turret->children.push_back(std::move(fence));
    spikes->children.push_back(std::move(turret));
    defenseRoot->children.push_back(std::move(spikes));
    state.defenseUpgrades.setRoot(std::move(defenseRoot));

    auto beaconRoot = std::make_unique<UpgradeTree::Node>();
    beaconRoot->name = "Coupler";
    beaconRoot->cost = {{"Scrap", 4}};
    beaconRoot->apply = [](GameState &s) {
        s.beaconProgress = std::min(100, s.beaconProgress + 10);
        s.log.push("Beacon module restored: Coupler");
    };

    auto amplifier = std::make_unique<UpgradeTree::Node>();
    amplifier->name = "Amplifier";
    amplifier->cost = {{"Scrap", 6}, {"Fuel", 1}};
    amplifier->apply = [](GameState &s) {
        s.beaconProgress = std::min(100, s.beaconProgress + 10);
        s.log.push("Beacon module restored: Amplifier");
    };
    amplifier->prerequisites.push_back(beaconRoot.get());

    auto antenna = std::make_unique<UpgradeTree::Node>();
    antenna->name = "Antenna";
    antenna->cost = {{"Scrap", 8}, {"Fuel", 1}};
    antenna->apply = [](GameState &s) {
        s.beaconProgress = std::min(100, s.beaconProgress + 10);
        s.log.push("Beacon module restored: Antenna");
    };
    antenna->prerequisites.push_back(amplifier.get());

    amplifier->children.push_back(std::move(antenna));
    beaconRoot->children.push_back(std::move(amplifier));
    state.beaconUpgrades.setRoot(std::move(beaconRoot));
}

void Game::applyLeaderBonus(const std::string &leader) {
    if (leader == "Medic") {
        state.inventory["Medicine"] += 3;
        state.log.push("Medic bonus: extra medicine and faster healing.");
    } else if (leader == "Engineer") {
        state.difficulty.buildCostMul *= 0.8;
        state.log.push("Engineer bonus: cheaper builds.");
    } else if (leader == "Scavenger") {
        state.inventory["Food"] += 4;
        state.inventory["Scrap"] += 4;
        state.log.push("Scavenger bonus: more starting supplies.");
    }
}

void Game::printInventory() const {
    std::cout << "================ STATUS ================\n";
    std::cout << "Day " << state.day << " | HP: " << state.leaderHP << " | Survivors: " << state.survivors
              << " | Defense: " << state.defense << " | Beacon: " << state.beaconProgress << "%\n";
    std::cout << "Leader: " << state.leaderClass << " | Storyteller: " << state.storytellerType << "\n";
    std::cout << "Location: " << state.locationName << " | Generator: " << (state.generatorOn ? "Online" : "Offline")
              << "\n";
    std::cout << std::left << std::setw(12) << "Resource" << std::setw(8) << "Amount" << '\n';
    std::cout << std::string(20, '-') << '\n';
    for (const auto &kv : state.inventory) {
        std::cout << std::left << std::setw(12) << kv.first << std::setw(8) << kv.second << '\n';
    }
}

void Game::printMap() const {
    std::cout << "================ MAP ================\n";
    for (auto it = state.map.begin(); it != state.map.end(); ++it) {
        std::cout << (it->name == state.locationName ? "-> " : "   ") << it->name << " (";
        bool first = true;
        for (const auto &yield : it->yield) {
            if (!first) {
                std::cout << ", ";
            }
            std::cout << yield.first << '+' << yield.second;
            first = false;
        }
        std::cout << ")\n";
    }
}

void Game::planScavenge() {
    PlannedAction action;
    action.name = "Scavenge";
    action.execute = [this](GameState &s) {
        if (!s.currentLocation) {
            return;
        }
        audio.playDay();
        auto &yield = s.currentLocation->yield;
        int food = yield.count("Food") ? yield.at("Food") : 0;
        int scrap = yield.count("Scrap") ? yield.at("Scrap") : 0;
        s.addInventory("Food", std::max(1, static_cast<int>(food * s.difficulty.resourceYieldMul)));
        s.addInventory("Scrap", std::max(1, static_cast<int>(scrap * s.difficulty.resourceYieldMul)));
        s.log.push("Scavenging yields supplies from " + s.currentLocation->name + ".");
        s.undo.push({{"Food", -food}, {"Scrap", -scrap}});
    };
    state.actionQueue.push(action);
}

void Game::planCraft() {
    PlannedAction action;
    action.name = "Craft";
    action.execute = [this](GameState &s) {
        if (s.consumeInventory("Scrap", 3)) {
            s.addInventory("DefenseParts", 1);
            s.log.push("Crafted defense parts from scrap.");
            audio.playSuccess();
            s.undo.push({{"Scrap", 3}, {"DefenseParts", -1}});
        } else {
            s.log.push("Not enough scrap to craft.");
        }
    };
    state.actionQueue.push(action);
}

void Game::planBuildDefense() {
    PlannedAction action;
    action.name = "Build";
    action.execute = [this](GameState &s) {
        int cost = static_cast<int>(5 * s.difficulty.buildCostMul);
        if (s.consumeInventory("Scrap", cost)) {
            s.defense += 1;
            s.log.push("Constructed additional defenses.");
            audio.playSuccess();
            s.undo.push({{"Scrap", cost}, {"Defense", -1}});
        } else {
            s.log.push("Insufficient scrap to build defenses.");
        }
    };
    state.actionQueue.push(action);
}

void Game::planRepairBeacon() {
    PlannedAction action;
    action.name = "Repair";
    action.execute = [this](GameState &s) {
        int cost = static_cast<int>(4 * s.difficulty.buildCostMul);
        if (s.consumeInventory("Scrap", cost) && s.consumeInventory("Fuel", 1)) {
            int repair = static_cast<int>(8 * s.difficulty.repairEffMul);
            s.beaconProgress = std::min(100, s.beaconProgress + repair);
            s.log.push("Beacon repaired by " + std::to_string(repair) + "%.");
            audio.playStatic();
            s.undo.push({{"Scrap", cost}, {"Fuel", 1}, {"Beacon", -repair}});
        } else {
            s.log.push("Repair failed: need scrap and fuel.");
        }
    };
    state.actionQueue.push(action);
}

void Game::planTravel() {
    PlannedAction action;
    action.name = "Travel";
    action.execute = [this](GameState &s) {
        audio.playDay();
        if (s.currentLocation && s.currentLocation->next) {
            s.currentLocation = s.currentLocation->next;
        } else {
            s.currentLocation = s.map.front();
        }
        if (s.currentLocation) {
            s.locationName = s.currentLocation->name;
            s.log.push("The group travels to " + s.locationName + ".");
        }
        s.undo.push({});
    };
    state.actionQueue.push(action);
}

void Game::undoLast() {
    if (state.undo.empty()) {
        state.log.push("Nothing to undo.");
        return;
    }
    auto delta = state.undo.pop();
    for (auto &kv : delta) {
        if (kv.first == "Defense") {
            state.defense += kv.second;
        } else if (kv.first == "Beacon") {
            state.beaconProgress = std::max(0, state.beaconProgress + kv.second);
        } else {
            state.inventory[kv.first] += kv.second;
        }
    }
    state.log.push("Last action undone.");
}

bool Game::canPurchase(UpgradeTree::Node &node) {
    for (auto *pre : node.prerequisites) {
        if (!pre->completed) {
            return false;
        }
    }
    for (const auto &cost : node.cost) {
        if (state.getInventory(cost.first) < static_cast<int>(cost.second * state.difficulty.buildCostMul)) {
            return false;
        }
    }
    return true;
}

void Game::purchaseUpgrade(UpgradeTree::Node &node) {
    if (node.completed) {
        state.log.push(node.name + " already completed.");
        return;
    }
    if (!canPurchase(node)) {
        state.log.push("Cannot purchase " + node.name + ": prerequisites or resources missing.");
        return;
    }
    for (const auto &cost : node.cost) {
        int adjusted = static_cast<int>(cost.second * state.difficulty.buildCostMul);
        state.consumeInventory(cost.first, adjusted);
    }
    node.completed = true;
    if (node.apply) {
        node.apply(state);
    }
    audio.playSuccess();
}

void Game::planningPhase() {
    state.actionQueue = ActionQueue();
    int hours = 8;
    while (hours > 0) {
        std::cout << "================ ACTIONS ================\n";
        std::cout << "Hours remaining: " << hours << "\n";
        std::cout << "1) Scavenge\n2) Craft\n3) Build Defenses\n4) Repair Beacon\n5) Travel\n6) Purchase Upgrade\n7) Undo Last\n8) Finish Planning\nChoice: ";
        int choice = 0;
        std::cin >> choice;
        switch (choice) {
            case 1: planScavenge(); hours -= 2; break;
            case 2: planCraft(); hours -= 2; break;
            case 3: planBuildDefense(); hours -= 3; break;
            case 4: planRepairBeacon(); hours -= 3; break;
            case 5: planTravel(); hours -= 2; break;
            case 6: {
                std::cout << "Choose tree: 1) Defense 2) Beacon\n";
                int treeChoice = 0;
                std::cin >> treeChoice;
                std::vector<UpgradeTree::Node *> nodes;
                UpgradeTree *tree = (treeChoice == 1 ? &state.defenseUpgrades : &state.beaconUpgrades);
                for (auto it = tree->begin(); it != tree->end(); ++it) {
                    nodes.push_back(&(*it));
                }
                for (std::size_t i = 0; i < nodes.size(); ++i) {
                    std::cout << i + 1 << ") " << nodes[i]->name << (nodes[i]->completed ? " (Done)" : "") << '\n';
                }
                std::size_t index = 0;
                std::cin >> index;
                if (index >= 1 && index <= nodes.size()) {
                    purchaseUpgrade(*nodes[index - 1]);
                }
                break;
            }
            case 7:
                undoLast();
                break;
            default:
                hours = 0;
                break;
        }
        if (state.actionQueue.size() > 4) {
            state.log.push("Action queue full for the day.");
            break;
        }
    }
}

void Game::resolveActions() {
    while (!state.actionQueue.empty()) {
        auto action = state.actionQueue.pop();
        state.log.push("Resolving action: " + action.name);
        action.execute(state);
    }
}

void Game::nightlyUpkeep() {
    audio.playNight();
    state.log.push("Night falls. Upkeep begins.");
    if (state.consumeInventory("Food", state.survivors)) {
        state.log.push("Rations consumed. Spirits steady.");
        state.leaderHP = std::min(100, state.leaderHP + 5);
    } else {
        state.log.push("Starvation sets in. Health deteriorates.");
        state.leaderHP -= 10;
    }
    if (state.generatorOn) {
        if (!state.consumeInventory("Fuel", 1)) {
            state.generatorOn = false;
            state.log.push("Generator sputters out due to lack of fuel.");
        } else {
            state.log.push("Generator hums, powering the beacon.");
            state.beaconProgress = std::min(100, state.beaconProgress + 2);
        }
    }
}

void Game::resolveRaid(int waves) {
    std::queue<std::unique_ptr<Entity>> waveQueue;
    for (int i = 0; i < waves; ++i) {
        waveQueue.push(std::make_unique<Raider>(static_cast<int>(20 * state.difficulty.enemyHpMul)));
    }
    while (!waveQueue.empty()) {
        auto &enemy = waveQueue.front();
        audio.playZombie();
        state.log.push(enemy->act());
        int damage = static_cast<int>(5 * state.difficulty.enemyDmgMul);
        if (state.defense > 0) {
            state.defense = std::max(0, state.defense - 1);
            state.log.push("Defenses absorb the blow but weaken.");
        } else {
            state.leaderHP -= damage;
        }
        waveQueue.pop();
    }
}

void Game::ensureStoryteller() {
    if (state.storytellerType.empty()) {
        state.storytellerType = "Watcher";
    }
    if (!state.storyteller || state.storyteller->name() != state.storytellerType) {
        state.storyteller = createStoryteller(state.storytellerType);
    }
}

void Game::runDay() {
    printInventory();
    printMap();
    state.log.print();
    planningPhase();
    resolveActions();
    ensureStoryteller();
    if (state.storyteller) {
        state.storyteller->planDayEvents(state);
    }
    nightlyUpkeep();
    ++state.day;

    if (state.beaconProgress >= 100) {
        state.running = false;
        std::cout << "\nThe beacon blazes bright! Rescue helicopters home in on the signal.\nYou win!\n";
    } else if (state.leaderHP <= 0 || state.survivors <= 0) {
        state.running = false;
        std::cout << "\nThe last beacon falls silent as the camp collapses.\nYou have lost.\n";
    }
}

void Game::newGame() {
    resetState();
    std::cout << "Choose difficulty (1 Easy / 2 Hard): ";
    int diff = 1;
    std::cin >> diff;
    state.difficulty = (diff == 2 ? hardConfig() : easyConfig());

    std::cout << "Select leader class (Medic/Engineer/Scavenger): ";
    std::cin >> std::ws;
    std::getline(std::cin, state.leaderClass);
    applyLeaderBonus(state.leaderClass);

    std::cout << "Select AI storyteller (Watcher/Trickster): ";
    std::getline(std::cin, state.storytellerType);
    ensureStoryteller();

    state.running = true;
    state.log.push("A new dawn rises over the outpost.");
}

void Game::loadGameFromDisk() {
    resetState();
    if (!loadGame(state)) {
        std::cout << "Failed to load save. Starting new game.\n";
        newGame();
        return;
    }

    for (auto it = state.map.begin(); it != state.map.end(); ++it) {
        if (it->name == state.locationName) {
            state.currentLocation = &(*it);
            break;
        }
    }

    ensureStoryteller();
    state.running = true;
    state.log.push("Save loaded.");
}

void Game::run() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::cout << "===== The Last Beacon: Outbreak =====\n";
    std::cout << "1) New Game\n2) Load Game\nChoice: ";
    int choice = 1;
    std::cin >> choice;
    if (choice == 2) {
        loadGameFromDisk();
    } else {
        newGame();
    }

    while (state.running) {
        runDay();
        if (!state.running) {
            break;
        }
        std::cout << "Save game? (y/n): ";
        char saveChoice = 'n';
        std::cin >> saveChoice;
        if (saveChoice == 'y' || saveChoice == 'Y') {
            if (saveGame(state)) {
                std::cout << "Game saved.\n";
            } else {
                std::cout << "Failed to save.\n";
            }
        }
    }
}
