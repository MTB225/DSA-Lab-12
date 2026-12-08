#include "maze_generation.hpp"

#include <array>
#include <random>
#include <utility>
#include <vector>

namespace relay {

Maze generateMaze(std::uint32_t seed) {
    constexpr int size = 7;

    Maze maze;
    maze.terrain.assign(size, std::string(size, '#'));

    std::mt19937 rng(seed);

    const std::array<std::pair<int, int>, 4> directions = {{
        {-2, 0}, // Up
        {0, 2},  // Right
        {2, 0},  // Down
        {0, -2}  // Left
    }};

    std::vector<std::pair<int, int>> stack;
    stack.push_back({1, 1});

    maze.terrain[1][1] = '.';
    maze.visitedRooms = 1;

    while (!stack.empty()) {
        auto [row, col] = stack.back();

        std::vector<std::pair<int, int>> candidates;

        for (const auto& [dr, dc] : directions) {
            int nextRow = row + dr;
            int nextCol = col + dc;

            if (nextRow > 0 && nextRow < 6 &&
                nextCol > 0 && nextCol < 6 &&
                maze.terrain[nextRow][nextCol] == '#') {
                candidates.push_back({dr, dc});
            }
        }

        if (candidates.empty()) {
            stack.pop_back();
            continue;
        }

        std::uniform_int_distribution<int> choose(
            0, static_cast<int>(candidates.size()) - 1
        );

        auto [dr, dc] = candidates[choose(rng)];

        int nextRow = row + dr;
        int nextCol = col + dc;

        maze.terrain[row + dr / 2][col + dc / 2] = '.';
        maze.terrain[nextRow][nextCol] = '.';

        ++maze.visitedRooms;
        ++maze.carvedPassages;

        stack.push_back({nextRow, nextCol});
    }

    return maze;
}

}