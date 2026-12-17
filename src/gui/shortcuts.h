/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QKeySequence>
#include <QString>
#include <QList>

class QKeyEvent;
class QWidget;

// Configurable keyboard shortcuts of the circuit editor.
// Defaults are the keys upstream had hardcoded; user keys are saved in simulide.ini [shortcuts].
namespace Shortcuts
{
    struct Command {
        const char* id;    // Settings key and value returned by match()
        const char* name;  // Untranslated, use QCoreApplication::translate("Shortcuts", name)
        QKeySequence defaultKey;
    };
    const QList<Command>& commands();

    QKeySequence key( const QString& id );
    void setKey( const QString& id, const QKeySequence& key ); // Empty key: no shortcut

    QString match( const QKeyEvent* event ); // Command id for this key press, or ""

    QString label( const QString& text, const char* id ); // Menu text + "\t" + current key

    QWidget* createEditor( QWidget* parent ); // Settings page to edit them
}
