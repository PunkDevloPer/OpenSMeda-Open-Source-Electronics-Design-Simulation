/***************************************************************************
 *   Copyright (C) 2026 OpenSMeda contributors                             *
 *   License: AGPL-3.0 (see COPYING at root folder)                        *
 ***************************************************************************/
#pragma once
#include <cstdint>

namespace pcb {
// Physical coordinates in nanometres, restricted to +/- 1000 metres.
struct Point { std::int64_t x; std::int64_t y; };
struct Rect { Point min; Point max; };
struct Segment { Point start; Point end; };

bool validPoint( Point p );
bool validRect( Rect r );
// Closed shapes: contact is an intersection. Throws on invalid input.
bool intersects( Segment s, Rect r );
// Expands rectangular copper conservatively by half the track width plus clearance.
// Contact with the expanded boundary is rejected; false positives are possible.
bool trackClear( Segment s, Rect copper, std::int64_t width, std::int64_t clearance );
// Checks the complete track against an axis-aligned rectangular board.
bool trackInside( Segment s, Rect board, std::int64_t width, std::int64_t edgeClearance );
}
