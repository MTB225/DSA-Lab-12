#include "simulation.hpp"

#include <iostream>

int main() {
    relay::Level level = relay::trainingLevel();

    relay::Plans plans;

    plans.engineer = {
        relay::Cell{1, 1},
        std::nullopt,
        std::nullopt,
        relay::Cell{0, 1}
    };

    plans.scout = {
        relay::Cell{3, 1}
    };

    plans.runner = {
        relay::Cell{2, 1},
        relay::Cell{2, 2},
        relay::Cell{2, 3},
        relay::Cell{2, 4}
    };

    relay::Simulation sim;
    relay::startSimulation(sim, level, plans);

    while (sim.result == relay::ReplayResult::Running) {
        relay::stepTick(sim);
    }

    for (const auto& entry : sim.trace) {
        std::cout << entry << '\n';
    }

    if (sim.result == relay::ReplayResult::Delivered &&
        sim.tick == 4) {
        std::cout << "\nSimulation test passed!\n";
        // Test 1: Timeout after 12 ticks.
    relay::Plans emptyPlans;
    relay::Simulation timeoutSim;
    relay::startSimulation(timeoutSim, level, emptyPlans);

    for (int i = 0; i < 12; ++i) {
        relay::stepTick(timeoutSim);
    }

    if (timeoutSim.result != relay::ReplayResult::Failed ||
        timeoutSim.tick != 12) {
        std::cerr << "Timeout test failed.\n";
        return 1;
    }

    // Test 2: Reset by restarting with the original plans.
    relay::startSimulation(sim, level, plans);

    if (sim.tick != 0 ||
        sim.result != relay::ReplayResult::Running ||
        sim.level.runner.row != level.runner.row ||
        sim.level.runner.col != level.runner.col ||
        !sim.trace.empty()) {
        std::cerr << "Reset test failed.\n";
        return 1;
    }

        std::cout << "Timeout and reset tests passed.\n";
        // Test: blocked movement stays queued and retries.
        relay::Plans blockedPlans;
        blockedPlans.runner.push_back(relay::Cell{2, 1});

        relay::Simulation blockedSim;
        relay::startSimulation(blockedSim, level, blockedPlans);

        // Place the Scout on the Runner's destination.
        blockedSim.level.scout = relay::Cell{2, 1};

        relay::stepTick(blockedSim);

        if (!(blockedSim.level.runner == level.runner) ||
            blockedSim.queues.runner.size() != 1) {
            std::cerr << "Blocked movement test failed.\n";
            return 1;
        }

        // Clear the destination and try again.
        blockedSim.level.scout = level.scout;
        relay::stepTick(blockedSim);

        if (!(blockedSim.level.runner == relay::Cell{2, 1}) ||
            !blockedSim.queues.runner.empty()) {
            std::cerr << "Movement retry test failed.\n";
            return 1;
        }

        std::cout << "Blocked movement and retry tests passed.\n";
        // Test: cannot enter a closed gate, but can leave it.
        relay::Plans gatePlans;
        gatePlans.runner.push_back(level.gate);

        relay::Simulation gateSim;
        relay::startSimulation(gateSim, level, gatePlans);

        // Attempt to enter the closed gate.
        relay::stepTick(gateSim);

        if (!(gateSim.level.runner == level.runner) ||
            gateSim.queues.runner.size() != 1) {
            std::cerr << "Closed gate test failed.\n";
            return 1;
        }

        // Put Runner inside the gate and move it back to its previous tile.
        gateSim.level.runner = level.gate;
        gateSim.queues.runner.pop();
        gateSim.queues.runner.push(level.runner);

        relay::stepTick(gateSim);

        if (!(gateSim.level.runner == level.runner)) {
            std::cerr << "Gate escape test failed.\n";
            return 1;
        }

        std::cout << "Gate tests passed.\n";

        return 0;
    }

    std::cout << "\nSimulation test failed.\n";
    return 1;
}