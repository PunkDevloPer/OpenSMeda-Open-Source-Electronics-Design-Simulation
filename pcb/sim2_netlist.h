/***************************************************************************
 *   Copyright (C) 2026 OpenSMeda contributors                             *
 *   License: AGPL-3.0 (see COPYING at root folder)                        *
 ***************************************************************************/
#pragma once
#include "connectivity.h"
#include <QByteArray>
#include <vector>

namespace pcb {
// Strict subset: Resistor, Node, named non-bus Tunnel and Connector items in a .sim2 circuit.
// Output terminal pin names are SimulIDE identifiers, not physical pad numbers.
std::vector<std::vector<Terminal>> readSim2Netlist( const QByteArray& xml );
}
