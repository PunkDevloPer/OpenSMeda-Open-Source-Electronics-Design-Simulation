/***************************************************************************
 *   Copyright (C) 2026 OpenSMeda contributors                             *
 *   License: AGPL-3.0 (see COPYING at root folder)                        *
 ***************************************************************************/
#include "connectivity.h"

#include <algorithm>
#include <map>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace pcb {
namespace {
using Key = std::pair<std::string, std::string>;
Key key( const Terminal& t ) { return Key( t.component, t.pin ); }

std::size_t root( std::vector<std::size_t>& parent, std::size_t i )
{
    while( parent[i] != i )
    {
        parent[i] = parent[parent[i]];
        i = parent[i];
    }
    return i;
}
}

std::vector<std::vector<Terminal>> connectedGroups(
    const std::vector<Terminal>& terminals,
    const std::vector<Connection>& connections )
{
    std::map<Key, std::size_t> ids;
    for( std::size_t i = 0; i < terminals.size(); ++i )
    {
        const Terminal& t = terminals[i];
        if( t.component.empty() || t.pin.empty() || !ids.emplace( key(t), i ).second )
            throw std::invalid_argument( "empty or duplicate terminal" );
    }
    std::vector<std::size_t> parent( terminals.size() );
    std::iota( parent.begin(), parent.end(), 0 );
    for( const Connection& edge : connections )
    {
        const auto first = ids.find( key(edge.first) );
        const auto second = ids.find( key(edge.second) );
        if( first == ids.end() || second == ids.end() )
            throw std::invalid_argument( "connection references an unknown terminal" );
        const auto a = root( parent, first->second );
        const auto b = root( parent, second->second );
        if( a != b ) parent[b] = a;
    }
    std::map<std::size_t, std::vector<Terminal>> groups;
    // Iterating the sorted keys fixes ordering regardless of input order.
    for( const auto& id : ids ) groups[root(parent, id.second)].push_back( terminals[id.second] );
    std::vector<std::vector<Terminal>> result;
    for( const auto& group : groups ) result.push_back( group.second );
    std::sort( result.begin(), result.end(), []( const std::vector<Terminal>& a, const std::vector<Terminal>& b ) {
        return key(a.front()) < key(b.front());
    } );
    return result;
}
} // namespace pcb
