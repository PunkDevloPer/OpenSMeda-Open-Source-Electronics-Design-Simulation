/***************************************************************************
 *   Copyright (C) 2026 OpenSMeda contributors                             *
 *   License: AGPL-3.0 (see COPYING at root folder)                        *
 ***************************************************************************/
#include "sim2_netlist.h"
#include <QXmlStreamReader>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace pcb {
std::vector<std::vector<Terminal>> readSim2Netlist( const QByteArray& xml )
{
    QXmlStreamReader reader(xml);
    if( !reader.readNextStartElement() || reader.name() != QLatin1String("circuit") )
        throw std::invalid_argument("expected circuit root");
    std::map<std::string, Terminal> pins;
    std::set<std::string> components, nodes;
    std::map<std::string, Terminal> tunnels;
    std::vector<std::pair<std::string,std::string>> wires;
    std::vector<Connection> connections;
    auto addPin = [&]( const std::string& id, const std::string& name ) {
        Terminal t{id, name};
        if( !pins.emplace(id + "-" + name, t).second )
            throw std::invalid_argument("duplicate pin identifier");
    };
    while( reader.readNextStartElement() )
    {
        if( reader.name() != QLatin1String("item") ) throw std::invalid_argument("unsupported circuit element");
        const auto attributes = reader.attributes();
        const QString type = attributes.value(QLatin1String("itemtype")).toString();
        if( type == QLatin1String("Connector") )
        {
            auto a = attributes.value(QLatin1String("startpinid")).toString().toStdString();
            auto b = attributes.value(QLatin1String("endpinid")).toString().toStdString();
            if( a.empty() || b.empty() ) throw std::invalid_argument("connector without endpoints");
            wires.emplace_back(a,b);
        }
        else if( type == QLatin1String("Resistor") || type == QLatin1String("Capacitor") || type == QLatin1String("Inductor") || type == QLatin1String("Node") || type == QLatin1String("Tunnel") )
        {
            const std::string id = attributes.value(QLatin1String("CircId")).toString().toStdString();
            if( id.empty() || !components.insert(id).second ) throw std::invalid_argument("missing or duplicate component identifier");
            if( type == QLatin1String("Node") )
            {
                nodes.insert(id);
                addPin(id,"0"); addPin(id,"1"); addPin(id,"2");
                connections.push_back({{id,"0"},{id,"1"}});
                connections.push_back({{id,"1"},{id,"2"}});
            }
            else if( type == QLatin1String("Tunnel") )
            {
                const QString isBus = attributes.value(QLatin1String("IsBus")).toString();
                const QString name = attributes.value(QLatin1String("Name")).toString();
                if( (!isBus.isEmpty() && isBus != QLatin1String("false")) || name.isEmpty() || name.contains(QLatin1String("&#x")) )
                    throw std::invalid_argument("unsupported bus or unnamed/encoded tunnel");
                nodes.insert(id);
                addPin(id,"pin");
                Terminal current{id,"pin"};
                const auto existing = tunnels.emplace(name.toStdString(), current);
                if( !existing.second ) connections.push_back({existing.first->second, current});
            }
            else { addPin(id,"lPin"); addPin(id,"rPin"); }
        }
        else throw std::invalid_argument("unsupported component or connector type: " + type.toStdString());
        if( reader.readNextStartElement() ) throw std::invalid_argument("nested circuit item not supported");
    }
    while( !reader.atEnd() ) reader.readNext();
    if( reader.hasError() ) throw std::invalid_argument("invalid XML: " + reader.errorString().toStdString());
    std::vector<Terminal> terminals;
    for( const auto& pin : pins ) terminals.push_back(pin.second);
    std::set<std::string> usedPins;
    for( const auto& wire : wires )
    {
        auto a=pins.find(wire.first), b=pins.find(wire.second);
        if( a==pins.end() || b==pins.end() ) throw std::invalid_argument("connector references unknown pin");
        if( !usedPins.insert(wire.first).second || !usedPins.insert(wire.second).second )
            throw std::invalid_argument("pin has more than one connector");
        connections.push_back({a->second,b->second});
    }
    auto groups = connectedGroups(terminals,connections);
    std::vector<std::vector<Terminal>> result;
    for( const auto& group : groups )
    {
        std::vector<Terminal> actual;
        for( const auto& terminal : group ) if( nodes.count(terminal.component)==0 ) actual.push_back(terminal);
        if( !actual.empty() ) result.push_back(actual);
    }
    return result;
}
}
