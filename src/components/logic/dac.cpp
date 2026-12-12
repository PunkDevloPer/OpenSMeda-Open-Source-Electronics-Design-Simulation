/***************************************************************************
 *   Copyright (C) 2017 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <math.h>
#include <climits>

#include "dac.h"
#include "itemlibrary.h"
#include "simulator.h"
#include "iopin.h"

#include "doubleprop.h"
#include "boolprop.h"
#include "intprop.h"

#define tr(str) simulideTr("DAC",str)

Component* DAC::construct( QString type, QString id )
{ return new DAC( type, id ); }

LibraryItem* DAC::libraryItem()
{
    return new LibraryItem(
        tr("DAC"),
        "Other Logic",
        "3to1.png",
        "DAC",
        DAC::construct );
}

DAC::DAC( QString type, QString id )
   : LogicComponent( type, id )
{    
    m_width  = 4;
    m_height = 9;

    setLabelPos(-16,-80, 0);
    setNumInputs( 8 );       // Create Input Pins
    setNumOuts( 1, "Out" );
    m_maxVolt = 5;

    addPropGroup( { tr("Main"), {
        new IntProp <DAC>("Num_Bits", tr("Size"),"_bits"
                         , this, &DAC::numInps, &DAC::setNumInputs, propNoCopy,"uint" ),

        new DoubProp<DAC>("Vref", tr("Reference Voltage"),"V"
                         , this, &DAC::maxVolt, &DAC::setMaxVolt )
    }, groupNoCopy } );

    appendPropGroup( tr("Main"), IoComponent::familyProps() );

    addPropGroup( { tr("Inputs"),
        IoComponent::inputProps()
        +QList<ComProperty*>({
        new BoolProp<IoComponent>("Invert_Inputs", tr("Invert Inputs"),""
                                 , this, &IoComponent::invertInps, &IoComponent::setInvertInps, propNoCopy )})
    ,0} );

    addPropGroup( { tr("Timing"), IoComponent::edgeProps(),0 } );
}
DAC::~DAC(){}

void DAC::stamp()
{
    for( uint i=0; i<m_inpPin.size(); ++i ) m_inpPin[i]->changeCallBack( this );

    m_outPin[0]->setOutState( true );
    m_outValue = UINT_MAX; // First input change always reaches the output
    while( !m_outQueue.empty()  ) m_outQueue.pop();
    while( !m_timeQueue.empty() ) m_timeQueue.pop();
}

void DAC::voltChanged()
{
    uint val = 0;

    for( uint i=0; i<m_inpPin.size(); ++i )
        if( m_inpPin[i]->getInpState() ) val += 1<<i;

    // Queue every change with its own due time: one pending event per element, so
    // re-scheduling would drop changes faster than the delay (lost transitions)
    if( m_outQueue.empty() )
    {
        if( val == m_outValue ) return;
        Simulator::self()->addEvent( m_delayBase*m_delayMult, this );
    }else{
        if( val == m_outQueue.back() ) return;
        m_timeQueue.push( Simulator::self()->circTime()+m_delayBase*m_delayMult );
    }
    m_outQueue.push( val );
}

void DAC::runEvent()
{
    m_outValue = m_outQueue.front();
    m_outQueue.pop();

    if( !m_timeQueue.empty() ) // Next queued change
    {
        Simulator::self()->addEvent( m_timeQueue.front()-Simulator::self()->circTime(), this );
        m_timeQueue.pop();
    }
    double v = m_maxVolt*m_outValue/m_maxValue;

    m_outPin[0]->setOutHighV( v );
    m_outPin[0]->setOutState( true );
}

void DAC::setNumInputs( int inputs )
{
    if( inputs < 1 ) return;
    m_maxValue = pow( 2, inputs )-1;
    IoComponent::setNumInps( inputs, "D" );
    updtOutPins();
}
