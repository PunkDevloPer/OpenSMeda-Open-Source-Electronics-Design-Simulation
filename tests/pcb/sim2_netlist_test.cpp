/***************************************************************************
 *   Copyright (C) 2026 OpenSMeda contributors                             *
 *   License: AGPL-3.0 (see COPYING at root folder)                        *
 ***************************************************************************/
#include "sim2_netlist.h"
#include <stdexcept>

int main()
{
    const QByteArray xml = R"(<circuit><item itemtype="Resistor" CircId="R-1"/><item itemtype="Resistor" CircId="R-2"/><item itemtype="Resistor" CircId="R-3"/><item itemtype="Node" CircId="Node-4"/><item itemtype="Connector" startpinid="R-1-rPin" endpinid="Node-4-0"/><item itemtype="Connector" startpinid="Node-4-1" endpinid="R-2-lPin"/><item itemtype="Connector" startpinid="Node-4-2" endpinid="R-3-lPin"/></circuit>)";
    const auto groups=pcb::readSim2Netlist(xml);
    bool found=false;
    for( const auto& group : groups ) if( group.size()==3 && group[0].component=="R-1" && group[1].component=="R-2" && group[2].component=="R-3" ) found=true;
    if( !found || groups.size()!=4 ) return 1;
    try { pcb::readSim2Netlist("<circuit><item itemtype='Ground' CircId='T'/></circuit>"); return 2; } catch( const std::invalid_argument& ) {}
    try { pcb::readSim2Netlist("<circuit><item itemtype='Connector' startpinid='a' endpinid='b'/></circuit>"); return 3; } catch( const std::invalid_argument& ) {}
    try { pcb::readSim2Netlist("<circuit><item itemtype='Resistor' CircId='R'/>"); return 4; } catch( const std::invalid_argument& ) {}
    try { pcb::readSim2Netlist("<circuit><item itemtype='Resistor' CircId='R'/><item itemtype='Resistor' CircId='R'/></circuit>"); return 5; } catch( const std::invalid_argument& ) {}
    try { pcb::readSim2Netlist("<circuit><item itemtype='Resistor' CircId='R'><item/></item></circuit>"); return 6; } catch( const std::invalid_argument& ) {}
    try { pcb::readSim2Netlist("<circuit><item itemtype='Resistor' CircId='R'/><item itemtype='Connector' startpinid='R-lPin' endpinid='R-rPin'/><item itemtype='Connector' startpinid='R-lPin' endpinid='R-rPin'/></circuit>"); return 7; } catch( const std::invalid_argument& ) {}
    const QByteArray tunnelXml = R"(<circuit><item itemtype="Resistor" CircId="A"/><item itemtype="Resistor" CircId="B"/><item itemtype="Resistor" CircId="C"/><item itemtype="Tunnel" CircId="T1" Name="DATA" IsBus="false"/><item itemtype="Tunnel" CircId="T2" Name="DATA" IsBus="false"/><item itemtype="Tunnel" CircId="T3" Name="OTHER" IsBus="false"/><item itemtype="Connector" startpinid="A-rPin" endpinid="T1-pin"/><item itemtype="Connector" startpinid="B-lPin" endpinid="T2-pin"/><item itemtype="Connector" startpinid="C-lPin" endpinid="T3-pin"/></circuit>)";
    auto withTunnels=pcb::readSim2Netlist(tunnelXml);
    bool merged=false;
    for( const auto& group : withTunnels ) if( group.size()==2 && group[0].component=="A" && group[1].component=="B" ) merged=true;
    if( !merged || withTunnels.size()!=5 ) return 8;
    try { pcb::readSim2Netlist("<circuit><item itemtype='Tunnel' CircId='T' Name='BUS' IsBus='true'/></circuit>"); return 9; } catch( const std::invalid_argument& ) {}
    try { pcb::readSim2Netlist("<circuit><item itemtype='Tunnel' CircId='T'/></circuit>"); return 10; } catch( const std::invalid_argument& ) {}
    const QByteArray passiveXml = R"(<circuit><item itemtype="Resistor" CircId="R"/><item itemtype="Capacitor" CircId="C"/><item itemtype="Inductor" CircId="L"/><item itemtype="Connector" startpinid="R-rPin" endpinid="C-lPin"/><item itemtype="Connector" startpinid="C-rPin" endpinid="L-lPin"/></circuit>)";
    auto passive = pcb::readSim2Netlist(passiveXml);
    bool rc=false, cl=false;
    for( const auto& group : passive ) {
        if( group.size()==2 && group[0].component=="C" && group[0].pin=="lPin" && group[1].component=="R" && group[1].pin=="rPin" ) rc=true;
        if( group.size()==2 && group[0].component=="C" && group[0].pin=="rPin" && group[1].component=="L" && group[1].pin=="lPin" ) cl=true;
    }
    if( !rc || !cl || passive.size()!=4 ) return 11;
    return 0;
}
