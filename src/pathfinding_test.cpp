#include "pathfinding.hpp"

#include <iostream>
#include <vector>

int main() {
    relay::Level level = relay::trainingLevel();

    auto path = findPath(level, level.runner, level.exit);

    std::vector<relay::Cell> expected = {
        {2, 1}, // B3
        {2, 2}, // C3
        {2, 3}, // D3
        {2, 4}  // E3
    };

    if (path == expected) {
        std::cout << "BFS test passed!\n";
        return 0;
    }

    std::cout << "BFS test failed. Returned path:\n";

    for (const auto& cell : path) {
        std::cout << "(" << cell.row << ", " << cell.col << ")\n";
    }

    return 1;
}