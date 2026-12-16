/***************************************************************************
 *   Copyright (C) 2026 OpenSMeda contributors                             *
 *   License: AGPL-3.0 (see COPYING at root folder)                        *
 ***************************************************************************/
#include "geometry.h"
#include "grid_router.h"
#include <stdexcept>

using namespace pcb;
int main()
{
    const Rect box{{4,4},{6,6}};
    if( !intersects({{0,0},{10,10}},box) || intersects({{0,0},{3,3}},box) ||
        !intersects({{0,4},{4,4}},box) || !intersects({{5,5},{5,5}},box) ) return 1;
    if( trackClear({{0,3},{10,3}},box,2,0) || !trackClear({{0,2},{10,2}},box,2,0) ) return 2;
    if( !trackInside({{1,1},{9,9}},{{0,0},{10,10}},2,0) || trackInside({{0,1},{9,9}},{{0,0},{10,10}},2,0) ) return 3;
    try { trackClear({{0,0},{1,1}},box,0,0); return 4; } catch( const std::invalid_argument& ) {}
    const Rect board{{0,0},{10,10}}; const GridRules rules{1,2,0,0,121};
    const auto direct=routeGrid(board,{1,1},{9,9},{},rules);
    if( direct.status!=RouteStatus::Success || direct.points.size()!=9 ) return 5;
    const auto detour=routeGrid(board,{1,1},{9,9},{box},rules);
    if( detour.status!=RouteStatus::Success || detour.points.size()<=direct.points.size() ) return 6;
    for( std::size_t i=1;i<detour.points.size();++i ) {
        const Segment s{detour.points[i-1],detour.points[i]};
        if( !trackClear(s,box,2,0) || !trackInside(s,board,2,0) ) return 7;
    }
    const auto again=routeGrid(board,{1,1},{9,9},{box},rules);
    if( again.points.size()!=detour.points.size() ) return 8;
    for( std::size_t i=0;i<again.points.size();++i )
        if( again.points[i].x!=detour.points[i].x || again.points[i].y!=detour.points[i].y ) return 9;
    if( routeGrid(board,{1,5},{9,5},{{{5,0},{5,10}}},rules).status!=RouteStatus::NoRoute ) return 10;
    if( routeGrid(board,{1,1},{9,9},{},GridRules{1,2,0,0,100}).status!=RouteStatus::LimitReached ) return 11;
    if( routeGrid(board,{1,1},{9,9},{},GridRules{0,2,0,0,121}).status!=RouteStatus::InvalidInput ) return 12;
    // Endpoints are clear, but the diagonal crosses the expanded obstacle.
    if( trackClear({{1,1},{3,3}},{{2,2},{2,2}},1,0) ) return 13;
    return 0;
}
