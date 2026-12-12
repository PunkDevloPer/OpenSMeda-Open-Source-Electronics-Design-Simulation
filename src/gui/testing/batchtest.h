/***************************************************************************
 *   Copyright (C) 2024 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QDir>

class Component;

class BatchTest
{
    public:
        static void doBatchTest( QString folder );

        static bool isRunning() { return m_running; }
        static void addTestUnit( Component* c );
        static void testCompleted( Component* c, bool ok );

        static void checkFinished();

        static void expectCircError() { m_expectCircError = true; } // Circuit must raise Simulator::circuitError()
        static void expectDropped() { m_expectDropped = true; }     // Circuit must drop repeated events
        static void reportDiagnostics( bool circError, uint64_t dropped ); // Snapshot taken by a test unit

    private:
        static void prepareTest( QDir dir );
        static void runNextCircuit();

        static void circuitFailed( QString reason );

        static bool m_running;     // Whole batch in progress
        static bool m_circRunning; // Current circuit still has pending test units
        static int  m_waitTicks;   // 100 ms ticks spent on current circuit
        static bool m_expectCircError;
        static bool m_expectDropped;
        static bool m_reported;      // Some test unit reported a diagnostics snapshot
        static bool m_repCircError;
        static uint64_t m_repDropped;

        static QString m_currentFile;

        static QStringList m_failedTests;
        static QStringList m_circFiles;
        static QList<Component*> m_testUnits;
};
