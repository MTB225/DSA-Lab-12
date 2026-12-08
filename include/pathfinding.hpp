#pragma once

#include <vector>
#include "relay_support.hpp"

std::vector<relay::Cell> findPath(
    const relay::Level& level,
    relay::Cell start,
    relay::Cell goal
);
