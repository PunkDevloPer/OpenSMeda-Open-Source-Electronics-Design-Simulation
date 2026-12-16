/***************************************************************************
 *   Copyright (C) 2026 OpenSMeda contributors                             *
 *   License: AGPL-3.0 (see COPYING at root folder)                        *
 ***************************************************************************/
#include "grid_router.h"
#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace pcb {
GridRoute routeGrid( Rect board, Point start, Point end,
                     const std::vector<Rect>& obstacles, GridRules r )
{
    const GridRoute invalid{RouteStatus::InvalidInput,{}};
    if( !validRect(board) || !validPoint(start) || !validPoint(end) || r.step<=0 || r.width<=0 ||
        r.clearance<0 || r.edgeClearance<0 || r.maxCells==0 ) return invalid;
    for( const auto& o : obstacles ) if( !validRect(o) ) return invalid;
    const auto w=board.max.x-board.min.x, h=board.max.y-board.min.y;
    if( w%r.step || h%r.step || start.x<board.min.x || start.y<board.min.y ||
        end.x<board.min.x || end.y<board.min.y || start.x>board.max.x || start.y>board.max.y ||
        end.x>board.max.x || end.y>board.max.y || (start.x-board.min.x)%r.step ||
        (start.y-board.min.y)%r.step || (end.x-board.min.x)%r.step || (end.y-board.min.y)%r.step ) return invalid;
    const auto nx=w/r.step+1, ny=h/r.step+1;
    // Bound all allocations and index products before conversion.
    if( static_cast<std::uint64_t>(nx)>r.maxCells || static_cast<std::uint64_t>(ny)>r.maxCells ||
        static_cast<std::uint64_t>(nx)>r.maxCells/static_cast<std::uint64_t>(ny) || r.maxCells>1000000 )
        return {RouteStatus::LimitReached,{}};
    const std::size_t cols=static_cast<std::size_t>(nx), count=cols*static_cast<std::size_t>(ny);
    const auto index=[&](Point p){return static_cast<std::size_t>((p.y-board.min.y)/r.step)*cols+static_cast<std::size_t>((p.x-board.min.x)/r.step);};
    const auto position=[&](std::size_t i){return Point{board.min.x+static_cast<std::int64_t>(i%cols)*r.step,board.min.y+static_cast<std::int64_t>(i/cols)*r.step};};
    const auto clear=[&](Segment s){
        if( !trackInside(s,board,r.width,r.edgeClearance) ) return false;
        for( const Rect& obstacle : obstacles ) if( !trackClear(s,obstacle,r.width,r.clearance) ) return false;
        return true;
    };
    try {
        if( !clear({start,start}) || !clear({end,end}) ) return {RouteStatus::NoRoute,{}};
        const auto heuristic=[&](Point p){
            const auto dx=static_cast<std::uint64_t>(p.x>end.x ? p.x-end.x : end.x-p.x)/r.step;
            const auto dy=static_cast<std::uint64_t>(p.y>end.y ? p.y-end.y : end.y-p.y)/r.step;
            return 14*std::min(dx,dy)+10*(std::max(dx,dy)-std::min(dx,dy));
        };
        using Entry=std::tuple<std::uint64_t,std::uint64_t,std::uint64_t,std::size_t>;
        std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> queue;
        const auto inf=std::numeric_limits<std::uint64_t>::max();
        std::vector<std::uint64_t> cost(count,inf);
        std::vector<std::size_t> previous(count,count);
        const std::size_t source=index(start), target=index(end); std::uint64_t serial=0;
        cost[source]=0; queue.emplace(heuristic(start),serial,0,source);
        const int directions[8][2]={{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{-1,-1},{1,-1}};
        while( !queue.empty() ) {
            Entry top=queue.top(); queue.pop();
            const auto current=std::get<3>(top); const auto g=std::get<2>(top);
            if( g!=cost[current] ) continue;
            if( current==target ) {
                std::vector<Point> path;
                for( auto i=target;;i=previous[i] ) { path.push_back(position(i)); if( i==source ) break; }
                std::reverse(path.begin(),path.end()); return {RouteStatus::Success,path};
            }
            const auto x=static_cast<std::int64_t>(current%cols), y=static_cast<std::int64_t>(current/cols);
            for( const auto& dir : directions ) {
                const auto x2=x+dir[0], y2=y+dir[1];
                if( x2<0 || x2>=nx || y2<0 || y2>=ny ) continue;
                const auto next=static_cast<std::size_t>(y2)*cols+static_cast<std::size_t>(x2);
                const auto g2=g+((dir[0] && dir[1]) ? 14 : 10);
                if( g2>=cost[next] || !clear({position(current),position(next)}) ) continue;
                cost[next]=g2; previous[next]=current;
                queue.emplace(g2+heuristic(position(next)),++serial,g2,next);
            }
        }
        return {RouteStatus::NoRoute,{}};
    } catch( const std::invalid_argument& ) { return invalid; }
}
}
