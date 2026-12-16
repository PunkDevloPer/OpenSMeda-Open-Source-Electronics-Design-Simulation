/***************************************************************************
 *   Copyright (C) 2026 OpenSMeda contributors                             *
 *   License: AGPL-3.0 (see COPYING at root folder)                        *
 ***************************************************************************/
#include "connectivity.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace pcb;
int main()
{
    const Terminal a{"A", "1"}, b{"B", "1"}, c{"C", "2"}, d{"D", "1"};
    std::vector<Terminal> terminals{c, d, b, a};
    std::vector<Connection> edges{{a,b}, {b,c}, {c,a}};
    const auto groups = connectedGroups( terminals, edges );
    if( groups.size() != 2 || groups[0].size() != 3 || groups[1].size() != 1 ||
        groups[0][0].component != "A" || groups[0][1].component != "B" ||
        groups[0][2].component != "C" || groups[1][0].component != "D" ) return 1;
    std::reverse( terminals.begin(), terminals.end() );
    std::reverse( edges.begin(), edges.end() );
    const auto again = connectedGroups( terminals, edges );
    for( std::size_t i=0; i<groups.size(); ++i )
        for( std::size_t j=0; j<groups[i].size(); ++j )
            if( groups[i][j].component != again[i][j].component || groups[i][j].pin != again[i][j].pin ) return 2;
    try { connectedGroups( {a,a}, {} ); return 3; } catch( const std::invalid_argument& ) {}
    try { connectedGroups( {a}, {{a,b}} ); return 4; } catch( const std::invalid_argument& ) {}
    try { connectedGroups( {{"", "1"}}, {} ); return 5; } catch( const std::invalid_argument& ) {}
    if( !connectedGroups( {}, {} ).empty() ) return 6;
    std::cout << "PCB connectivity tests passed\n";
}
