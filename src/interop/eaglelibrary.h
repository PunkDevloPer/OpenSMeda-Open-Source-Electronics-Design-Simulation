/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include "packagewriter.h"

// Imports an Eagle library (.lbr, XML, Eagle 6+) as SimulIDE .package files: one per
// device set, or per gate when it has several (see docs/adr/0006-kicad-symbol-import.md).
namespace EagleLibrary
{
    Interop::Report importLibrary( const QString& libFile, const QString& outDir );
}
