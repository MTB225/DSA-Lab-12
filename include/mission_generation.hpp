#pragma once

#include "relay_support.hpp"

#include <cstdint>

namespace relay {

struct GeneratedMission {
    Level level;
    Plans plans;
    int deliveryTick = 0;
    bool usedFallback = false;
};

GeneratedMission generateMission(std::uint32_t seed);

}