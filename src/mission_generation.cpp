#include "mission_generation.hpp"

#include "maze_generation.hpp"
#include "pathfinding.hpp"
#include "simulation.hpp"

#include <algorithm>
#include <array>
#include <random>
#include <utility>
#include <vector>

namespace relay {

namespace {

using Position = std::pair<int, int>;

std::vector<Cell> getFloorTiles(const Maze& maze) {
    std::vector<Cell> floors;

    for (int row = 0; row < static_cast<int>(maze.terrain.size()); ++row) {
        for (int col = 0;
             col < static_cast<int>(maze.terrain[row].size());
             ++col) {
            if (maze.terrain[row][col] == '.') {
                floors.push_back({row, col});
            }
        }
    }

    return floors;
}

std::vector<Cell> getReachable(
    const Level& level,
    Cell start
) {
    std::vector<Cell> reachable;
    std::vector<std::vector<bool>> visited(
        level.terrain.size(),
        std::vector<bool>(level.terrain[0].size(), false)
    );

    const std::array<Position, 4> directions = {{
        {-1, 0}, {0, 1}, {1, 0}, {0, -1}
    }};

    std::vector<Cell> queue;
    queue.push_back(start);
    visited[start.row][start.col] = true;

    for (std::size_t i = 0; i < queue.size(); ++i) {
        Cell current = queue[i];
        reachable.push_back(current);

        for (const auto& [dr, dc] : directions) {
            Cell next{current.row + dr, current.col + dc};

            if (next.row < 0 ||
                next.row >= static_cast<int>(level.terrain.size()) ||
                next.col < 0 ||
                next.col >= static_cast<int>(level.terrain[next.row].size())) {
                continue;
            }

            if (level.terrain[next.row][next.col] != '.' ||
                visited[next.row][next.col]) {
                continue;
            }

            visited[next.row][next.col] = true;
            queue.push_back(next);
        }
    }

    return reachable;
}

bool sameCell(Cell a, Cell b) {
    return a == b;
}

std::vector<Plans::Command> makeCommands(
    const Level& level,
    Cell start,
    Cell goal
) {
    std::vector<Plans::Command> commands;

    for (Cell cell : findPath(level, start, goal)) {
        commands.push_back(cell);
    }

    return commands;
}


} // namespace

GeneratedMission generateMission(std::uint32_t seed) {
    std::mt19937 rng(seed);

    for (int attempt = 0; attempt < 100; ++attempt) {
        Maze maze = generateMaze(rng());

        // The nine rooms are at odd row/column coordinates.
        std::vector<Cell> rooms;

        for (int row = 1; row < 6; row += 2) {
            for (int col = 1; col < 6; col += 2) {
                rooms.push_back({row, col});
            }
        }

        std::uniform_int_distribution<int> chooseRoom(
            0, static_cast<int>(rooms.size()) - 1
        );

        Cell runnerStart = rooms[chooseRoom(rng)];

        // Find the farthest floor tile from the Runner.
        // Ties are resolved by smallest row, then smallest column.
        std::vector<Cell> floors = getFloorTiles(maze);

        Cell parking = runnerStart;
        std::vector<Cell> routeToParking;
        int longestDistance = -1;

        for (Cell floor : floors) {
            std::vector<Cell> path =
                findPath(
                    Level{maze.terrain},
                    runnerStart,
                    floor
                );

            int distance = static_cast<int>(path.size());

            if (distance > longestDistance ||
                (distance == longestDistance &&
                 (floor.row < parking.row ||
                  (floor.row == parking.row &&
                   floor.col < parking.col)))) {
                longestDistance = distance;
                parking = floor;
                routeToParking = std::move(path);
            }
        }

        // routeToParking excludes the start and ends at cart parking.
        // The tile immediately before parking is the exit.

        if (routeToParking.size() < 5) {
            continue;
        }

        Cell exit = routeToParking[routeToParking.size() - 2];

        std::vector<Cell> runnerRoute;
        runnerRoute.push_back(runnerStart);

        // Include every path tile except the final parking tile.
        for (std::size_t i = 0; i + 1 < routeToParking.size(); ++i) {
            runnerRoute.push_back(routeToParking[i]);
}
        // Place the gate and core in consecutive route positions.
        const std::size_t gateIndex = runnerRoute.size() / 2;

        if (gateIndex + 1 >= runnerRoute.size() - 1) {
            continue;
        }

        Cell gate = runnerRoute[gateIndex];
        Cell core = runnerRoute[gateIndex + 1];

        Level level;
        level.terrain = maze.terrain;
        level.runner = runnerStart;
        level.exit = exit;
        level.cartParking = parking;
        level.gate = gate;
        level.core = core;

        // Temporarily block the gate to find reachable support tiles.
        Level blockedLevel = level;
        blockedLevel.terrain[gate.row][gate.col] = '#';

        std::vector<Cell> reachable =
            getReachable(blockedLevel, runnerStart);

        // The core must be unreachable while the gate is blocked.
        if (!findPath(blockedLevel, runnerStart, core).empty()) {
            continue;
        }

        // Find distinct support robot/objective placements.
        std::vector<SupportPlacement> placements =
            supportPlacements(reachable, runnerRoute);

        std::shuffle(placements.begin(), placements.end(), rng);

        const std::size_t maxPlacementChecks = 30;
        const std::size_t checks = std::min(placements.size(), maxPlacementChecks);

        for (std::size_t i = 0; i < checks; ++i) {
            const SupportPlacement& placement = placements[i];
            level.engineer = placement.engineer;
            level.plate = placement.plate;
            level.scout = placement.scout;
            level.switchTile = placement.switchTile;

            // Both support robots must be able to reach their objectives
            // while the gate is blocked.
            auto engineerRoute =
                makeCommands(
                    blockedLevel,
                    level.engineer,
                    level.plate
                );

            auto scoutRoute =
                makeCommands(
                    blockedLevel,
                    level.scout,
                    level.switchTile
                );

            if (!(level.engineer == level.plate) &&
                engineerRoute.empty()) {
                continue;
            }

            if (!(level.scout == level.switchTile) &&
                scoutRoute.empty()) {
                continue;
            }

            Plans directRoutes;
            directRoutes.engineer = engineerRoute;
            directRoutes.scout = scoutRoute;
            directRoutes.runner =
                makeCommands(level, runnerStart, exit);

            if (directRoutes.runner.empty()) {
                continue;
            }

            // Validate candidate plans through the actual simulation.
            Simulation simulation;

            ReplayHooks hooks;
            hooks.start = [&simulation](
                const Level& replayLevel,
                const Plans& plans
            ) {
                startSimulation(simulation, replayLevel, plans);
            };

            hooks.step = [&simulation]() {
                return stepTick(simulation);
            };

            auto winning = validateReplay(level, directRoutes, hooks);

            if (winning.has_value()) {
                return {
                    level,
                    winning->plans,
                    winning->deliveryTick,
                    false
                };
            }
        }
    }

    // No generated mission succeeded: use the supplied fixed mission.
    return {
        trainingLevel(),
        trainingPlan(),
        0,
        true
    };
}

} // namespace relay
