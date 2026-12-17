/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include "packagewriter.h"

// Imports a KiCad symbol library (.kicad_sym, KiCad 6+) as SimulIDE .package files
// (see packagewriter.h and docs/adr/0006-kicad-symbol-import.md).
namespace KicadSymbols
{
    Interop::Report importLibrary( const QString& libFile, const QString& outDir );
}
