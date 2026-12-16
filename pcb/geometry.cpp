/***************************************************************************
 *   Copyright (C) 2026 OpenSMeda contributors                             *
 *   License: AGPL-3.0 (see COPYING at root folder)                        *
 ***************************************************************************/
#include "geometry.h"
#include <algorithm>
#include <stdexcept>

namespace pcb {
namespace {
constexpr std::int64_t limit = 1000000000000LL;
// The coordinate limit leaves all orientation products within signed 128 bits.
using Wide = __int128;
int orientation( Point a, Point b, Point c )
{
    const Wide cross = Wide(b.x-a.x)*Wide(c.y-a.y)-Wide(b.y-a.y)*Wide(c.x-a.x);
    return (cross>0)-(cross<0);
}
bool onSegment( Point a, Point b, Point p )
{
    return p.x>=std::min(a.x,b.x) && p.x<=std::max(a.x,b.x) &&
           p.y>=std::min(a.y,b.y) && p.y<=std::max(a.y,b.y);
}
bool crosses( Segment a, Segment b )
{
    const int o1=orientation(a.start,a.end,b.start), o2=orientation(a.start,a.end,b.end);
    const int o3=orientation(b.start,b.end,a.start), o4=orientation(b.start,b.end,a.end);
    if( o1==0 && onSegment(a.start,a.end,b.start) ) return true;
    if( o2==0 && onSegment(a.start,a.end,b.end) ) return true;
    if( o3==0 && onSegment(b.start,b.end,a.start) ) return true;
    if( o4==0 && onSegment(b.start,b.end,a.end) ) return true;
    return o1*o2<0 && o3*o4<0;
}
bool contains( Rect r, Point p )
{ return p.x>=r.min.x && p.x<=r.max.x && p.y>=r.min.y && p.y<=r.max.y; }
std::int64_t margin( std::int64_t width, std::int64_t clearance )
{
    if( width<=0 || width>limit || clearance<0 || clearance>limit )
        throw std::invalid_argument("invalid track width or clearance");
    return (width+1)/2+clearance;
}
void check( Segment s, Rect r )
{
    if( !validPoint(s.start) || !validPoint(s.end) || !validRect(r) )
        throw std::invalid_argument("invalid geometric input");
}
}
bool validPoint( Point p ) { return p.x>=-limit && p.x<=limit && p.y>=-limit && p.y<=limit; }
bool validRect( Rect r ) { return validPoint(r.min) && validPoint(r.max) && r.min.x<=r.max.x && r.min.y<=r.max.y; }
bool intersects( Segment s, Rect r )
{
    check(s,r);
    if( contains(r,s.start) || contains(r,s.end) ) return true;
    const Point a=r.min, b{r.max.x,r.min.y}, c=r.max, d{r.min.x,r.max.y};
    return crosses(s,{a,b}) || crosses(s,{b,c}) || crosses(s,{c,d}) || crosses(s,{d,a});
}
bool trackClear( Segment s, Rect copper, std::int64_t width, std::int64_t clearance )
{
    check(s,copper);
    const auto m=margin(width,clearance);
    Rect expanded{{copper.min.x-m,copper.min.y-m},{copper.max.x+m,copper.max.y+m}};
    // Inputs near the range limit require a larger integer domain than this API permits.
    if( !validRect(expanded) ) throw std::invalid_argument("expanded obstacle outside supported range");
    return !intersects(s,expanded);
}
bool trackInside( Segment s, Rect board, std::int64_t width, std::int64_t edgeClearance )
{
    check(s,board);
    const auto m=margin(width,edgeClearance);
    Rect safe{{board.min.x+m,board.min.y+m},{board.max.x-m,board.max.y-m}};
    return validRect(safe) && contains(safe,s.start) && contains(safe,s.end);
}
}
