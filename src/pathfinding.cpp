#include "pathfinding.hpp"

#include <queue>
#include <algorithm>

std::vector<relay::Cell> findPath(
    const relay::Level& level,
    relay::Cell start,
    relay::Cell goal
) {
    const int rows = static_cast<int>(level.terrain.size());

    if (rows == 0) return {};

    const int cols = static_cast<int>(level.terrain[0].size());

    auto inBounds = [&](relay::Cell cell) {
        return cell.row >= 0 && cell.row < rows &&
               cell.col >= 0 && cell.col < cols;
    };

    auto walkable = [&](relay::Cell cell) {
        return inBounds(cell) &&
               level.terrain[cell.row][cell.col] != '#';
    };

    if (!walkable(start) || !walkable(goal)) return {};
    if (start == goal) return {};

    std::vector<std::vector<bool>> visited(
        rows, std::vector<bool>(cols, false)
    );

    std::vector<std::vector<relay::Cell>> parent(
        rows, std::vector<relay::Cell>(cols, {-1, -1})
    );

    const relay::Cell directions[] = {
        {-1, 0}, // Up
        {0, 1},  // Right
        {1, 0},  // Down
        {0, -1}  // Left
    };

    std::queue<relay::Cell> frontier;

    frontier.push(start);
    visited[start.row][start.col] = true;

    while (!frontier.empty()) {
        relay::Cell current = frontier.front();
        frontier.pop();

        if (current == goal) break;

        for (const auto& direction : directions) {
            relay::Cell next = {
                current.row + direction.row,
                current.col + direction.col
            };

            if (!walkable(next)) continue;
            if (visited[next.row][next.col]) continue;

            visited[next.row][next.col] = true;
            parent[next.row][next.col] = current;
            frontier.push(next);
        }
    }

    if (!visited[goal.row][goal.col]) return {};

    std::vector<relay::Cell> path;

    for (relay::Cell current = goal;
         !(current == start);
         current = parent[current.row][current.col]) {
        path.push_back(current);
    }

    std::reverse(path.begin(), path.end());

    return path;
}
