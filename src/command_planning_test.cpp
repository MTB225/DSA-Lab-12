
#include "command_planning.hpp"

#include <cassert>
#include <iostream>

int main() {
    relay::Level level = relay::trainingLevel();

    std::vector<relay::Plans::Command> commands;

    // Append a route from the Runner's starting position.
    assert(relay::appendRoute(
        commands, level, level.runner, level.exit
    ));

    assert(commands.size() == 4);

    // Append a Wait.
    relay::appendWait(commands);

    assert(commands.size() == 5);
    assert(!commands.back().has_value());

    assert(!relay::appendRoute(
    commands, level, level.runner, {0, 0}
    ));

    assert(commands.size() == 5);

    relay::Plans plans;
    plans.runner = commands;

    auto queues = relay::makeCommandQueues(plans);

    assert(queues.runner.size() == 5);

    std::cout << "Task 2 tests passed!\n";
}
