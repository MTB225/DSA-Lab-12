 #pragma once

#include "relay_support.hpp"
#include "command_planning.hpp"

#include <string>
#include <vector>

namespace relay {

struct Simulation {
    Level level;
    CommandQueues queues;

    Cell cart;
    int tick = 0;

    bool carryingCore = false;
    bool cartFrozen = false;

    ReplayResult result = ReplayResult::Running;

    std::vector<std::string> trace;
};

void startSimulation(Simulation& sim, const Level& level, const Plans& plans);

ReplayResult stepTick(Simulation& sim);

}
