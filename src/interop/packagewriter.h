/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QList>
#include <QRectF>
#include <QStringList>

class QDir;

// Model shared by the library importers and the writer of SimulIDE .package files:
// pins and a box for the body, no electrical model (docs/adr/0005-kicad-symbol-import.md).
// Only QtCore: usable without the main window.
namespace Interop
{
    struct Report
    {
        QString error;        // Not empty: nothing was imported
        QStringList written;  // Package files written
        QStringList warnings; // Skipped symbols or files, unsupported items
    };

    struct Pin               // Millimetres, Y up, as KiCad and Eagle store them
    {
        QString id;          // Pin or pad number; made unique when written
        QString label;       // Already in SimulIDE form ("!X": overbar)
        QString type;        // SimulIDE pin type: "", "nc" or "inv"
        double x = 0, y = 0; // Connection point
        double length = 0;
        int angle = 0;       // Direction from the connection point toward the body
        bool hidden = false;
    };

    struct Unit
    {
        QList<Pin> pins;
        QList<QRectF> rects; // Body outline, used for the box
    };

    // Writes dir/<pkgName>.package unless it already exists; reports what happened.
    // 'source' names the library and symbol in the comment of the file.
    void writePackage( const QDir& dir, const QString& pkgName, const QString& source,
                       const Unit& unit, Report& report );
}
