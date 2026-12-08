#include "maze_generation.hpp"

#include <iostream>

int main() {
    relay::Maze maze = relay::generateMaze(42);

    if (maze.visitedRooms != 9 ||
        maze.carvedPassages != 8) {
        std::cerr << "Maze generation counts failed.\n";
        return 1;
    }

    int floorTiles = 0;

    for (const auto& row : maze.terrain) {
        for (char tile : row) {
            if (tile == '.') {
                ++floorTiles;
            }
        }
    }

    if (floorTiles != 17) {
        std::cerr << "Floor tile count failed: "
                  << floorTiles << '\n';
        return 1;
    }

    for (const auto& row : maze.terrain) {
        std::cout << row << '\n';
    }

    std::cout << "Maze generation tests passed.\n";
    std::cout << "Rooms visited: " << maze.visitedRooms << '\n';
    std::cout << "Passages carved: " << maze.carvedPassages << '\n';
    std::cout << "Floor tiles: " << floorTiles << '\n';
    return 0;
}