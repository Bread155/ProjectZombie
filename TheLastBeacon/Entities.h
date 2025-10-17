#pragma once

#include <string>

// Entity hierarchy demonstrates inheritance and polymorphism.
class Entity {
public:
    Entity(std::string name, int hp);
    virtual ~Entity() = default;

    virtual std::string act() = 0;

    const std::string &getName() const { return name; }
    int getHp() const { return hp; }

protected:
    std::string name;
    int hp;
};

class Survivor : public Entity {
public:
    explicit Survivor(std::string name, int hp = 100);
    std::string act() override;
};

class Zombie : public Entity {
public:
    explicit Zombie(int hp = 20);
    std::string act() override;
};

class Raider : public Entity {
public:
    explicit Raider(int hp = 25);
    std::string act() override;
};
