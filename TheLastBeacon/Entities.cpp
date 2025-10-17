#include "Entities.h"

#include <utility>

Entity::Entity(std::string name, int hp) : name(std::move(name)), hp(hp) {}

Survivor::Survivor(std::string name, int hp) : Entity(std::move(name), hp) {}

std::string Survivor::act() {
    return name + " fortifies the camp.";
}

Zombie::Zombie(int hp) : Entity("Zombie", hp) {}

std::string Zombie::act() {
    return "A zombie lunges forward!";
}

Raider::Raider(int hp) : Entity("Raider", hp) {}

std::string Raider::act() {
    return "Raiders pepper the walls with gunfire.";
}
