/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QPainter>
#include <QtMath>
#include <QDebug>

#include "analogtest.h"
#include "itemlibrary.h"
#include "simulator.h"
#include "batchtest.h"
#include "circuitwidget.h"
#include "pin.h"

#include "doubleprop.h"
#include "boolprop.h"

#define tr(str) simulideTr("AnalogTest",str)

Component* AnalogTest::construct( QString type, QString id )
{ return new AnalogTest( type, id ); }

LibraryItem* AnalogTest::libraryItem()
{
    return new LibraryItem(
        tr("Analog Test"),
        "Other",
        "bug.png",
        "AnalogTest",
        AnalogTest::construct );
}

AnalogTest::AnalogTest( QString type, QString id )
          : Component( type, id )
          , eElement( id )
{
    m_area = QRect(-12,-8, 24, 16 );

    m_testTime  = 1e-3;
    m_expected  = 0;
    m_tolerance = 1e-3;
    m_measured  = 0;
    m_armed = false;
    m_done  = false;
    m_expectError = false;
    m_expectDropped = false;

    m_pin.resize( 1 );
    m_pin[0] = m_inPin = new Pin( 180, QPoint(-20, 0 ), id+"-inpin", 0, this );

    Simulator::self()->addToUpdateList( this );

    addPropGroup( { tr("Test"), {
        new DoubProp<AnalogTest>("TestTime", tr("Test Time"), "s"
                                , this, &AnalogTest::testTime, &AnalogTest::setTestTime ),

        new DoubProp<AnalogTest>("Expected", tr("Expected Voltage"), "V"
                                , this, &AnalogTest::expected, &AnalogTest::setExpected ),

        new DoubProp<AnalogTest>("Tolerance", tr("Tolerance"), "V"
                                , this, &AnalogTest::tolerance, &AnalogTest::setTolerance ),

        new BoolProp<AnalogTest>("ExpectError", tr("Expect circuit error"), ""
                                , this, &AnalogTest::expectError, &AnalogTest::setExpectError ),

        new BoolProp<AnalogTest>("ExpectDropped", tr("Expect dropped events"), ""
                                , this, &AnalogTest::expectDropped, &AnalogTest::setExpectDropped ),
    }, 0 } );
}
AnalogTest::~AnalogTest(){}

void AnalogTest::stamp()
{
    m_armed = false;
    m_done  = false;

    if( !BatchTest::isRunning() ) return;

    BatchTest::addTestUnit( this );
    if( m_expectError ) BatchTest::expectCircError();
    if( m_expectDropped ) BatchTest::expectDropped();
    Simulator::self()->addEvent( m_testTime*1e12, this );
}

void AnalogTest::runEvent()
{
    if( !m_armed ) // Events at testTime run before the circuit is solved at testTime
    {
        m_armed = true;
        Simulator::self()->addEvent( 1, this ); // Read 1 ps later, once solved
        return;
    }
    m_measured = m_inPin->getVoltage();
    m_circErrorAt = Simulator::self()->circuitError();
    m_droppedAt   = Simulator::self()->droppedEvents();
    m_done = true;
}

void AnalogTest::updateStep() // GUI thread
{
    if( !m_done ) return;
    m_done = false;
    if( BatchTest::isRunning() ) BatchTest::reportDiagnostics( m_circErrorAt, m_droppedAt );

    if( m_expectError ) // The voltage is a placeholder: only the diagnostic matters
    {
        bool ok = m_circErrorAt;
        qDebug() << idLabel() << (ok ? "Analog test passed:" : "Analog test FAILED:")
                 << "circuit error" << (ok ? "raised" : "NOT raised")
                 << "(placeholder voltage" << QString::number( m_measured, 'g', 9 ) << "V)";
        if( BatchTest::isRunning() ) BatchTest::testCompleted( this, ok );
        return;
    }
    bool ok = qFabs( m_measured-m_expected ) <= m_tolerance; // NaN fails
    qDebug() << idLabel() << (ok ? "Analog test passed:" : "Analog test FAILED:")
             << "measured" << QString::number( m_measured, 'g', 9 ) << "V"
             << "expected" << QString::number( m_expected, 'g', 9 ) << "V ±" << m_tolerance << "V"
             << "at" << m_testTime << "s";

    if( BatchTest::isRunning() ) BatchTest::testCompleted( this, ok );
}

void AnalogTest::paint( QPainter* p, const QStyleOptionGraphicsItem* o, QWidget* w )
{
    Component::paint( p, o, w );

    p->drawRect( m_area );
    QFont font = p->font();
    font.setPixelSize( 8 );
    p->setFont( font );
    p->drawText( m_area, Qt::AlignCenter, "V?" );

    Component::paintSelected( p );
}
