
#include "command_planning.hpp"
#include "pathfinding.hpp"

namespace relay {

bool appendRoute(
    std::vector<Plans::Command>& commands,
    const Level& level,
    Cell robotStart,
    Cell destination
) {
    Cell endpoint = robotStart;

    // Find the endpoint of the existing plan.
    for (const auto& command : commands) {
        if (command.has_value()) {
            endpoint = *command;
        }
    }

    // Calculate the new route before modifying the plan.
    auto route = findPath(level, endpoint, destination);

    if (endpoint != destination && route.empty()) {
        return false;
    }

    for (const Cell& cell : route) {
        commands.push_back(cell);
    }

    return true;
}

void appendWait(std::vector<Plans::Command>& commands) {
    commands.push_back(std::nullopt);
}

CommandQueues makeCommandQueues(const Plans& plans) {
    CommandQueues queues;

    for (const auto& command : plans.engineer) {
        queues.engineer.push(command);
    }

    for (const auto& command : plans.scout) {
        queues.scout.push(command);
    }

    for (const auto& command : plans.runner) {
        queues.runner.push(command);
    }

    return queues;
}

}
