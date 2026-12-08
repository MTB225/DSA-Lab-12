#include "simulation.hpp"

#include <sstream>

namespace relay {

namespace {

bool inBounds(const Level& level, Cell cell) {
    return cell.row >= 0 &&
           cell.row < static_cast<int>(level.terrain.size()) &&
           cell.col >= 0 &&
           cell.col < static_cast<int>(level.terrain[cell.row].size());
}

bool walkable(const Level& level, Cell cell) {
    return inBounds(level, cell) &&
           level.terrain[cell.row][cell.col] != '#';
}

bool gateOpen(const Simulation& sim) {
    return sim.level.engineer == sim.level.plate;
}

bool occupied(const Simulation& sim, Cell cell, int excludedRobot) {
    if (excludedRobot != 0 && sim.level.engineer == cell) return true;
    if (excludedRobot != 1 && sim.level.scout == cell) return true;
    if (excludedRobot != 2 && sim.level.runner == cell) return true;

    return sim.cart == cell;
}

std::string cellName(Cell cell) {
    std::ostringstream out;
    out << "(" << cell.row << ", " << cell.col << ")";
    return out.str();
}

void appendState(const Simulation& sim, std::string& log) {
    log += "\n  Positions: Engineer " + cellName(sim.level.engineer);
    log += ", Scout " + cellName(sim.level.scout);
    log += ", Runner " + cellName(sim.level.runner);
    log += ", Cart " + cellName(sim.cart);

    log += "\n  Gate: ";
    log += gateOpen(sim) ? "Open" : "Closed";

    log += "\n  Core: ";
    log += sim.carryingCore ? "Collected" : "Not collected";
}

bool executeRobot(
    Simulation& sim,
    std::queue<Plans::Command>& commands,
    Cell& position,
    int robot,
    const char* name,
    std::string& log
) {
    if (commands.empty()) {
        log += std::string(name) + ": idle; ";
        return false;
    }

    const auto command = commands.front();

    if (!command.has_value()) {
        commands.pop();
        log += std::string(name) + ": Wait; ";
        return true;
    }

    Cell destination = *command;

    log += std::string(name) + ": attempted Move to " +
       cellName(destination) + "; ";

    if (!walkable(sim.level, destination)) {
        log += std::string(name) + ": blocked (wall/out of bounds); ";
        return false;
    }

    // A closed gate blocks entry, but never traps a robot inside.
    if (destination == sim.level.gate &&
        !(position == sim.level.gate) &&
        !gateOpen(sim)) {
        log += std::string(name) + ": blocked (gate closed); ";
        return false;
    }

    if (occupied(sim, destination, robot)) {
        log += std::string(name) + ": blocked (occupied); ";
        return false;
    }

    position = destination;
    commands.pop();

    log += std::string(name) + " moved to " +
           cellName(destination) + "; ";

    if (robot == 1 && position == sim.level.switchTile) {
        sim.cartFrozen = true;
        log += "Cart frozen; ";
    }

    if (robot == 2 && position == sim.level.core) {
        sim.carryingCore = true;
        log += "Core collected; ";
    }

    if (robot == 2 && position == sim.level.exit &&
        sim.carryingCore) {
        sim.result = ReplayResult::Delivered;
        log += "DELIVERED; ";
    }

    return true;
}

} // anonymous namespace

void startSimulation(
    Simulation& sim,
    const Level& level,
    const Plans& plans
) {
    sim.level = level;
    sim.queues = makeCommandQueues(plans);

    sim.cart = level.cartParking;
    sim.tick = 0;

    sim.carryingCore = false;
    sim.cartFrozen = false;

    sim.result = ReplayResult::Running;
    sim.trace.clear();
}

ReplayResult stepTick(Simulation& sim) {
    if (sim.result != ReplayResult::Running) {
        return sim.result;
    }

    ++sim.tick;

    std::string log = "Tick " + std::to_string(sim.tick) + ": ";

    executeRobot(
        sim, sim.queues.engineer,
        sim.level.engineer, 0, "Engineer", log
    );

    executeRobot(
        sim, sim.queues.scout,
        sim.level.scout, 1, "Scout", log
    );

    executeRobot(
        sim, sim.queues.runner,
        sim.level.runner, 2, "Runner", log
    );

    // A successful delivery stops the simulation immediately.
    if (sim.result == ReplayResult::Delivered) {
        appendState(sim, log);
        log += "Result: Delivered";
        sim.trace.push_back(log);
        return sim.result;
    }

    // The cart alternates between its two endpoints.
    if (!sim.cartFrozen) {
        Cell destination =
            (sim.cart == sim.level.cartParking)
                ? sim.level.exit
                : sim.level.cartParking;

        if (!occupied(sim, destination, -1)) {
            sim.cart = destination;
            log += "Cart moved to " + cellName(destination) + "; ";
        } else {
            log += "Cart blocked; ";
        }
    } else {
        log += "Cart frozen; ";
    }

    if (sim.tick >= tickLimit) {
        sim.result = ReplayResult::Failed;
        log += "Result: Failed (timeout)";
    } else {
        log += "Result: Running";
    }

    appendState(sim, log);
    sim.trace.push_back(log);

    return sim.result;
}

} // namespace relay
