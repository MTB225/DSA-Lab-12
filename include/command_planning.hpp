#pragma once

#include "relay_support.hpp"
#include <queue>

namespace relay {

struct CommandQueues {
    std::queue<Plans::Command> engineer;
    std::queue<Plans::Command> scout;
    std::queue<Plans::Command> runner;
};

bool appendRoute(
    std::vector<Plans::Command>& commands,
    const Level& level,
    Cell robotStart,
    Cell destination
);

void appendWait(std::vector<Plans::Command>& commands);

CommandQueues makeCommandQueues(const Plans& plans);

}