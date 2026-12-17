/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include "packagewriter.h"

namespace Interop
{
    // Imports a symbol library as .package files, by file extension:
    // .kicad_sym (KiCad 6+), .lbr (Eagle 6+, XML) or .json (EasyEDA Standard symbol)
    Report importLibrary( const QString& libFile, const QString& outDir );
}
