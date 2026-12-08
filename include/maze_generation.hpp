#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace relay {

struct Maze {
    std::vector<std::string> terrain;
    int visitedRooms = 0;
    int carvedPassages = 0;
};

Maze generateMaze(std::uint32_t seed);

}