/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include "packagewriter.h"

// Imports an EasyEDA Standard symbol (.json, schematic library document) as one SimulIDE
// .package file (see docs/adr/0006-kicad-symbol-import.md).
namespace EasyedaSymbol
{
    Interop::Report importSymbol( const QString& jsonFile, const QString& outDir );
}
