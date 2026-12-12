/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include "component.h"
#include "e-element.h"

class LibraryItem;
class Pin;

// Batch test unit: measures the voltage of one node at a given simulation
// time and checks it against an expected value with an absolute tolerance.
// The input pin stamps nothing, so the measurement does not load the circuit.
class AnalogTest : public Component, public eElement
{
    public:
        AnalogTest( QString type, QString id );
        ~AnalogTest();

 static Component* construct( QString type, QString id );
 static LibraryItem* libraryItem();

        double testTime() { return m_testTime; }
        void setTestTime( double t ) { m_testTime = t; }

        double expected() { return m_expected; }
        void setExpected( double v ) { m_expected = v; }

        double tolerance() { return m_tolerance; }
        void setTolerance( double t ) { m_tolerance = t; }

        bool expectError() { return m_expectError; }
        void setExpectError( bool e ) { m_expectError = e; }

        bool expectDropped() { return m_expectDropped; }
        void setExpectDropped( bool e ) { m_expectDropped = e; }

        virtual void stamp() override;
        virtual void runEvent() override;
        virtual void updateStep() override;

        virtual void paint( QPainter* p, const QStyleOptionGraphicsItem* o, QWidget* w ) override;

    private:
        double m_testTime;  // Seconds
        double m_expected;  // Volts
        double m_tolerance; // Volts, absolute

        double m_measured;
        bool   m_armed;     // Waiting for the node to be solved at testTime
        bool   m_done;      // Measurement taken in solver thread, report in GUI thread
        bool   m_expectError; // Pass only if the simulator flags this circuit as invalid
        bool   m_expectDropped; // Circuit is expected to drop repeated events
        bool     m_circErrorAt; // Diagnostics captured at measurement time (solver thread):
        uint64_t m_droppedAt;   // the simulation keeps running until the GUI reports

        Pin* m_inPin;
};
