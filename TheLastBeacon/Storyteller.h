#pragma once

#include <memory>
#include <string>

struct GameState;

// IStoryteller defines the Strategy interface for day event planning.
class IStoryteller {
public:
    virtual ~IStoryteller() = default;
    virtual void planDayEvents(GameState &state) = 0;
    virtual std::string name() const = 0;
};

std::unique_ptr<IStoryteller> createStoryteller(const std::string &choice);
