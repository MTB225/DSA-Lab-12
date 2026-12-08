
#include "mission_generation.hpp"
#include "simulation.hpp"

#include <cassert>
#include <iostream>

int main() {
    constexpr std::uint32_t seed = 12345;

    auto first = relay::generateMission(seed);
    auto second = relay::generateMission(seed);

    // Same seed must produce the same terrain and placements.
    assert(first.level.terrain == second.level.terrain);
    assert(first.level.runner == second.level.runner);
    assert(first.level.engineer == second.level.engineer);
    assert(first.level.scout == second.level.scout);
    assert(first.level.plate == second.level.plate);
    assert(first.level.switchTile == second.level.switchTile);
    assert(first.level.gate == second.level.gate);
    assert(first.level.core == second.level.core);
    assert(first.level.exit == second.level.exit);
    assert(first.level.cartParking == second.level.cartParking);

    assert(first.plans.engineer == second.plans.engineer);
    assert(first.plans.scout == second.plans.scout);
    assert(first.plans.runner == second.plans.runner);

    assert(first.deliveryTick == second.deliveryTick);
    assert(first.usedFallback == second.usedFallback);

    // Replay the returned plan.
    relay::Simulation simulation;
    relay::startSimulation(simulation, first.level, first.plans);

    relay::ReplayResult result = relay::ReplayResult::Running;

    while (result == relay::ReplayResult::Running &&
           simulation.tick < relay::tickLimit) {
        result = relay::stepTick(simulation);
    }

    assert(result == relay::ReplayResult::Delivered);

    if (!first.usedFallback) {
        assert(simulation.tick == first.deliveryTick);
    }

    std::cout << "Generated mission tests passed.\n";
    std::cout << "Fallback used: "
              << (first.usedFallback ? "yes" : "no") << '\n';
    std::cout << "Delivery tick: " << simulation.tick << '\n';

    return 0;
}
