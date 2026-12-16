/***************************************************************************
 *   Copyright (C) 2026 OpenSMeda contributors                             *
 *   License: AGPL-3.0 (see COPYING at root folder)                        *
 ***************************************************************************/
#pragma once

#include <string>
#include <vector>

namespace pcb {

struct Terminal
{
    std::string component;
    std::string pin;
};

struct Connection
{
    Terminal first;
    Terminal second;
};

// Computes connected terminal groups, including isolated terminals. Input order
// does not affect output order. Throws invalid_argument for invalid input.
std::vector<std::vector<Terminal>> connectedGroups(
    const std::vector<Terminal>& terminals,
    const std::vector<Connection>& connections );

} // namespace pcb
