/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QCoreApplication>
#include <QHeaderView>
#include <QKeyEvent>
#include <QKeySequenceEdit>
#include <QPushButton>
#include <QSettings>
#include <QTableWidget>
#include <QVBoxLayout>

#include "shortcuts.h"
#include "mainwindow.h"
#include "circuitwidget.h"

namespace Shortcuts
{
const QList<Command>& commands()
{
    static const QList<Command> list = {
        { "copy",       QT_TRANSLATE_NOOP("Shortcuts","Copy"),                      QKeySequence("Ctrl+C") },
        { "cut",        QT_TRANSLATE_NOOP("Shortcuts","Cut"),                       QKeySequence("Ctrl+X") },
        { "paste",      QT_TRANSLATE_NOOP("Shortcuts","Paste"),                     QKeySequence("Ctrl+V") },
        { "undo",       QT_TRANSLATE_NOOP("Shortcuts","Undo"),                      QKeySequence("Ctrl+Z") },
        { "redo",       QT_TRANSLATE_NOOP("Shortcuts","Redo"),                      QKeySequence("Ctrl+Y") },
        { "redoAlt",    QT_TRANSLATE_NOOP("Shortcuts","Redo (alternative)"),        QKeySequence("Ctrl+Shift+Z") },
        { "selectAll",  QT_TRANSLATE_NOOP("Shortcuts","Select all"),                QKeySequence("Ctrl+A") },
        { "delete",     QT_TRANSLATE_NOOP("Shortcuts","Delete"),                    QKeySequence("Del") },
        { "deleteAlt",  QT_TRANSLATE_NOOP("Shortcuts","Delete (alternative)"),      QKeySequence("Backspace") },
        { "rotateCW",   QT_TRANSLATE_NOOP("Shortcuts","Rotate clockwise"),          QKeySequence("Ctrl+R") },
        { "rotateCCW",  QT_TRANSLATE_NOOP("Shortcuts","Rotate counterclockwise"),   QKeySequence("Ctrl+Shift+R") },
        { "flipH",      QT_TRANSLATE_NOOP("Shortcuts","Flip horizontally"),         QKeySequence("Ctrl+L") },
        { "flipV",      QT_TRANSLATE_NOOP("Shortcuts","Flip vertically"),           QKeySequence("Ctrl+Shift+L") },
        { "new",        QT_TRANSLATE_NOOP("Shortcuts","New circuit"),               QKeySequence("Ctrl+N") },
        { "open",       QT_TRANSLATE_NOOP("Shortcuts","Open circuit"),              QKeySequence("Ctrl+O") },
        { "save",       QT_TRANSLATE_NOOP("Shortcuts","Save circuit"),              QKeySequence("Ctrl+S") },
        { "saveAs",     QT_TRANSLATE_NOOP("Shortcuts","Save circuit as"),           QKeySequence("Ctrl+Shift+S") },
        { "power",      QT_TRANSLATE_NOOP("Shortcuts","Start simulation"),          QKeySequence("F5") },
        { "findComp",   QT_TRANSLATE_NOOP("Shortcuts","Search components"),         QKeySequence("Ctrl+F") },
        { "moveLeft",   QT_TRANSLATE_NOOP("Shortcuts","Move selection left"),       QKeySequence("Left") },
        { "moveRight",  QT_TRANSLATE_NOOP("Shortcuts","Move selection right"),      QKeySequence("Right") },
        { "moveUp",     QT_TRANSLATE_NOOP("Shortcuts","Move selection up"),         QKeySequence("Up") },
        { "moveDown",   QT_TRANSLATE_NOOP("Shortcuts","Move selection down"),       QKeySequence("Down") },
        { "nextComp",   QT_TRANSLATE_NOOP("Shortcuts","Select next component"),     QKeySequence("Tab") },
        { "prevComp",   QT_TRANSLATE_NOOP("Shortcuts","Select previous component"), QKeySequence("Shift+Tab") },
        { "nextPin",    QT_TRANSLATE_NOOP("Shortcuts","Next free pin"),             QKeySequence("Ctrl+Right") },
        { "prevPin",    QT_TRANSLATE_NOOP("Shortcuts","Previous free pin"),         QKeySequence("Ctrl+Left") },
        { "wire",       QT_TRANSLATE_NOOP("Shortcuts","Start or end a wire at the pin"), QKeySequence("Return") },
    };
    return list;
}

static QHash<QString,QKeySequence>& cache() // Current keys, loaded once from settings
{
    static QHash<QString,QKeySequence> keys;
    if( keys.isEmpty() )
    {
        QSettings* settings = MainWindow::self()->settings();
        for( const Command& cmd : commands() )
        {
            QString setKey = QString("shortcuts/")+cmd.id;
            keys[cmd.id] = settings->contains( setKey )
                         ? QKeySequence( settings->value( setKey ).toString(), QKeySequence::PortableText )
                         : cmd.defaultKey;
        }
    }
    return keys;
}

QKeySequence key( const QString& id ) { return cache().value( id ); }

void setKey( const QString& id, const QKeySequence& key )
{
    cache()[id] = key;
    MainWindow::self()->settings()->setValue( "shortcuts/"+id, key.toString( QKeySequence::PortableText ) );
}

QString match( const QKeyEvent* event )
{
    int k = event->key();
    if( k == Qt::Key_Backtab ) k = Qt::Key_Tab; // Shift+Tab arrives as Shift+Backtab
    if( k == 0 || k == Qt::Key_unknown || k == Qt::Key_Control || k == Qt::Key_Shift
     || k == Qt::Key_Alt || k == Qt::Key_Meta ) return "";

    QKeySequence pressed( int( event->modifiers() & ~Qt::KeypadModifier ) | k );

    for( const Command& cmd : commands() )
    {
        QKeySequence seq = key( cmd.id );
        if( !seq.isEmpty() && seq == pressed ) return cmd.id;
    }
    return "";
}

QString label( const QString& text, const char* id )
{
    QString keyText = key( id ).toString( QKeySequence::NativeText );
    QString base = text.section('\t', 0, 0 ); // Translations may carry the old fixed key
    return keyText.isEmpty() ? base : base+"\t"+keyText;
}

QWidget* createEditor( QWidget* parent )
{
    QWidget* page = new QWidget( parent );
    QVBoxLayout* layout = new QVBoxLayout( page );

    const QList<Command>& cmds = commands();
    QTableWidget* table = new QTableWidget( cmds.size(), 2, page );
    table->setHorizontalHeaderLabels( { QCoreApplication::translate("Shortcuts","Action"),
                                        QCoreApplication::translate("Shortcuts","Shortcut") } );
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode( 0, QHeaderView::Stretch );
    table->setSelectionMode( QAbstractItemView::NoSelection );
    table->setMinimumHeight( 300 );

    QList<QKeySequenceEdit*> edits;
    for( int row=0; row<cmds.size(); ++row )
    {
        QTableWidgetItem* name = new QTableWidgetItem( QCoreApplication::translate("Shortcuts", cmds[row].name ) );
        name->setFlags( Qt::ItemIsEnabled );
        table->setItem( row, 0, name );

        QKeySequenceEdit* edit = new QKeySequenceEdit( key( cmds[row].id ), table );
        table->setCellWidget( row, 1, edit );
        edits.append( edit );
    }
    auto refresh = [=](){
        for( int i=0; i<cmds.size(); ++i ) edits[i]->setKeySequence( key( cmds[i].id ) );
        CircuitWidget::self()->updtShortcutLabels();
    };

    for( int row=0; row<cmds.size(); ++row )
    {
        QKeySequenceEdit* edit = edits[row];
        QObject::connect( edit, &QKeySequenceEdit::editingFinished, page, [=](){
            QKeySequence seq = edit->keySequence();
            if( !seq.isEmpty() ) seq = QKeySequence( seq[0] ); // One key combination, not a chord

            for( const Command& cmd : cmds )     // A key belongs to one action: take it from the other
                if( cmd.id != cmds[row].id && !seq.isEmpty() && key( cmd.id ) == seq )
                    setKey( cmd.id, QKeySequence() );

            setKey( cmds[row].id, seq );
            refresh();
        });
    }
    QPushButton* reset = new QPushButton( QCoreApplication::translate("Shortcuts","Restore defaults"), page );
    QObject::connect( reset, &QPushButton::clicked, page, [=](){
        for( const Command& cmd : cmds ) setKey( cmd.id, cmd.defaultKey );
        refresh();
    });
    layout->addWidget( table );
    layout->addWidget( reset );
    return page;
}
}
