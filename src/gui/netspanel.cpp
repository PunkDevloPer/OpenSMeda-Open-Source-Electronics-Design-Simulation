/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QCoreApplication>
#include <QEvent>

#include "netspanel.h"
#include "circuit.h"
#include "circuitview.h"
#include "connectorline.h"

NetsPanel::NetsPanel( QWidget* parent )
         : QTreeWidget( parent )
{
    setObjectName("NetsPanel");
    setColumnCount( 1 );
    setHeaderHidden( true );
    connect( this, &QTreeWidget::itemClicked,   this, [this]( QTreeWidgetItem* i, int ){ itemClicked( i ); } );
    connect( this, &QTreeWidget::itemActivated, this, [this]( QTreeWidgetItem* i, int ){ itemClicked( i ); } );
}

bool NetsPanel::event( QEvent* event )
{
    if( event->type() == QEvent::Show || event->type() == QEvent::Enter || event->type() == QEvent::FocusIn )
        refresh();
    return QTreeWidget::event( event );
}

void NetsPanel::refresh()
{
    QStringList expanded;
    for( int i=0; i<topLevelItemCount(); ++i )
        if( topLevelItem( i )->isExpanded() ) expanded << topLevelItem( i )->text( 0 );
    QString current = currentItem() ? currentItem()->text( 0 ) : QString();

    clear();
    Circuit* circuit = Circuit::self();
    if( !circuit ) return;

    QList<Circuit::Net> nets = circuit->nets();
    std::sort( nets.begin(), nets.end(), []( const Circuit::Net& a, const Circuit::Net& b ){
        if( a.names.isEmpty() != b.names.isEmpty() ) return !a.names.isEmpty();  // Named first
        QString ka = a.names.isEmpty() ? a.pinNames().value( 0 ) : a.names.join(",");
        QString kb = b.names.isEmpty() ? b.pinNames().value( 0 ) : b.names.join(",");
        return QString::localeAwareCompare( ka, kb ) < 0; } );

    for( int i=0; i<nets.size(); ++i )
    {
        QStringList pins = nets[i].pinNames();
        QString name = nets[i].names.isEmpty()
                     ? QCoreApplication::translate("NetsPanel", "(unnamed) %1").arg( pins.value( 0 ) )
                     : nets[i].names.join(", ");
        QTreeWidgetItem* netItem = new QTreeWidgetItem( this, { QString("%1  [%2]").arg( name ).arg( pins.size() ) } );
        for( const QString& pin : pins ) new QTreeWidgetItem( netItem, { pin } );
        if( expanded.contains( netItem->text( 0 ) ) ) netItem->setExpanded( true );
        if( netItem->text( 0 ) == current ) setCurrentItem( netItem );
    }
}

void NetsPanel::itemClicked( QTreeWidgetItem* item )
{
    Circuit* circuit = Circuit::self();
    if( !item || !circuit ) return;

    QList<Circuit::Net> nets = circuit->nets(); // Fresh: the circuit may have changed since refresh()
    QTreeWidgetItem* netItem = item->parent() ? item->parent() : item;
    QStringList pins;
    for( int i=0; i<netItem->childCount(); ++i ) pins << netItem->child( i )->text( 0 );

    for( const Circuit::Net& net : nets )
    {
        if( net.pinNames() != pins ) continue;  // Same net as listed
        circuit->clearSelection();
        if( item->parent() )                    // Pin: select its component
        {
            for( Pin* pin : net.pins )
                if( Circuit::pinName( pin ) == item->text( 0 ) ) { pin->component()->setSelected( true );
                                                                   CircuitView::self()->ensureVisible( pin->component() ); break; }
        }
        else for( Connector* con : net.cons )
        {
            con->setSelected( true );           // Selects its lines
            if( !con->lineList()->isEmpty() ) CircuitView::self()->ensureVisible( con->lineList()->first() );
        }
        return;
    }
    refresh();                                  // Not found: the list was stale
}
