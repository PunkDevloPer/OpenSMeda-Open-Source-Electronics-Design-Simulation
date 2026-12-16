/***************************************************************************
 *   Copyright (C) 2026 OpenSMeda contributors                             *
 *   License: AGPL-3.0 (see COPYING at root folder)                        *
 ***************************************************************************/
#pragma once
#include "geometry.h"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace pcb {
enum class RouteStatus { Success, NoRoute, InvalidInput, LimitReached };
struct GridRules {
    std::int64_t step;
    std::int64_t width;
    std::int64_t clearance;
    std::int64_t edgeClearance;
    std::size_t maxCells;
};
struct GridRoute { RouteStatus status; std::vector<Point> points; };
// One layer, rectangular board and rectangular obstacles. Grid is anchored to board.min.
// 8 directions, deterministic tie-breaking, length costs 10/14. No via or pad handling.
GridRoute routeGrid( Rect board, Point start, Point end,
                     const std::vector<Rect>& obstacles, GridRules rules );
}
