/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QStringList>

// Imports a KiCad symbol library (.kicad_sym, KiCad 6+) as SimulIDE .package files:
// pins and a box for the body, no electrical model (see docs/adr/0005-kicad-symbol-import.md).
// Only QtCore: usable without the main window.
namespace KicadSymbols
{
    struct Report
    {
        QString error;        // Not empty: nothing was imported
        QStringList written;  // Package files written
        QStringList warnings; // Skipped symbols or files, unsupported items
    };

    Report importLibrary( const QString& libFile, const QString& outDir );
}
