/***************************************************************************
 *   Copyright (C) 2024 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QTimer>
#include <QDebug>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFileInfo>

#include "batchtest.h"
#include "component.h"
#include "circuitwidget.h"
#include "simulator.h"
#include "circuit.h"

bool BatchTest::m_running = false;
bool BatchTest::m_circRunning = false;
int  BatchTest::m_waitTicks = 0;
bool BatchTest::m_expectCircError = false;
bool BatchTest::m_expectDropped = false;
bool BatchTest::m_reported = false;
bool BatchTest::m_repCircError = false;
uint64_t BatchTest::m_repDropped = 0;

static const int maxWaitTicks = 300; // 30 s per circuit, then it counts as failed
QString BatchTest::m_currentFile;
QStringList BatchTest::m_failedTests;
QStringList BatchTest::m_circFiles;
QList<Component*> BatchTest::m_testUnits;

void BatchTest::doBatchTest( QString folder )
{
    QDir dir = QDir(folder);
    if( !dir.exists() )
    {
        qDebug() <<"Folder doesn't exist:" << Qt::endl << folder;
        QCoreApplication::exit( 2 );
        return;
    }
    m_failedTests.clear();
    m_circFiles.clear();

    prepareTest( dir );

    if( m_circFiles.isEmpty() )
    {
        qDebug() <<"No circuits found in:" << folder;
        QCoreApplication::exit( 2 );
        return;
    }
    m_running = true;
    runNextCircuit();
}

void BatchTest::prepareTest( QDir baseDir )
{
    QStringList circList = baseDir.entryList( {"*.sim2","*.sim1"}, QDir::Files );

    for( QString file : circList )
        m_circFiles.append( baseDir.absoluteFilePath( file ) );

    QStringList dirList = baseDir.entryList( {"*"}, QDir::Dirs );
    for( QString dir : dirList )
    {
        if( dir == "." || dir == "..") continue;
        if( !baseDir.cd( dir ) ) continue;

        prepareTest( baseDir );
        baseDir.cd("..");
    }
}

void BatchTest::runNextCircuit()
{
    CircuitWidget::self()->powerCircOff();

    if( m_circFiles.isEmpty() )  // All tests completed
    {
        m_running = false;

        if( m_failedTests.isEmpty() ) qDebug() << "All tests passed";
        else {
            qDebug() << m_failedTests.size() << "Tests failed:";
            for( QString file : m_failedTests ) qDebug() << file;
        }
        QCoreApplication::exit( m_failedTests.isEmpty() ? 0 : 1 );
        return;
    }
    m_currentFile = m_circFiles.takeFirst();

    qDebug() << "Testing" << m_currentFile;
    CircuitWidget::self()->loadCirc( m_currentFile );

    // Persistence: save with the real save path, reopen and run the test on the copy
    static QTemporaryDir tmpDir;
    QString doc  = Circuit::self()->circuitToString();
    QString copy = tmpDir.filePath( QFileInfo( m_currentFile ).fileName() );
    QString persistError;
    if( !tmpDir.isValid() || !Circuit::self()->saveString( copy, doc ) ) persistError = "save failed";
    else{
        CircuitWidget::self()->loadCirc( copy );
        if( Circuit::self()->circuitToString() != doc ) persistError = "save and reopen changed the circuit";
    }

    m_testUnits.clear();
    m_expectCircError = false;
    m_expectDropped = false;
    m_reported = false;
    m_repCircError = false;
    m_repDropped = 0;
    m_circRunning = true;
    m_waitTicks = 0;
    if( !persistError.isEmpty() ){ circuitFailed( persistError ); checkFinished(); return; }
    CircuitWidget::self()->powerCircOn(); // Test units register while the simulation starts

    if( m_testUnits.isEmpty() ) circuitFailed("no test units");

    checkFinished();
}

void BatchTest::checkFinished()
{
    if( m_circRunning && ++m_waitTicks > maxWaitTicks ) circuitFailed("timeout");

    if( m_circRunning ) QTimer::singleShot( 100, BatchTest::checkFinished );
    else                QTimer::singleShot( 0, BatchTest::runNextCircuit ); // Don't nest load/run inside a test callback
}

void BatchTest::circuitFailed( QString reason )
{
    qDebug() << "Test failed:" << reason << m_currentFile;
    if( !m_failedTests.contains( m_currentFile ) ) m_failedTests.append( m_currentFile );
    m_testUnits.clear();
    m_circRunning = false;
}

void BatchTest::reportDiagnostics( bool circError, uint64_t dropped )
{
    m_reported = true;
    m_repCircError |= circError;
    if( dropped > m_repDropped ) m_repDropped = dropped;
}

void BatchTest::addTestUnit( Component* c )
{
    if( !m_testUnits.contains( c ) ) m_testUnits.append( c );
}

void BatchTest::testCompleted( Component* c, bool ok ) // A test unit completed (could be more in this Circuit)
{
    m_testUnits.removeAll( c );

    if( !ok ){  // Test failed
        if( !m_failedTests.contains( m_currentFile) ) m_failedTests.append( m_currentFile );
    }
    if( !m_testUnits.isEmpty() ) return;

    // Prefer snapshots taken at measurement time: the simulation runs on until now.
    // shortcut: units without snapshot (TestUnit) use values at report time, add one if it matters.
    bool     circError = m_reported ? m_repCircError : Simulator::self()->circuitError();
    uint64_t dropped   = m_reported ? m_repDropped   : Simulator::self()->droppedEvents();
    // Valid circuits must not have undetermined nodes
    if( circError != m_expectCircError )
        circuitFailed( circError ? "unexpected circuit error (floating node or singular matrix)"
                                 : "expected circuit error was not raised" );

    // Dropped events must be declared: harmless coalescing for some models, lost transitions for others
    if( dropped ) qDebug() << dropped << "repeated events dropped";
    if( (dropped > 0) != m_expectDropped )
        circuitFailed( dropped ? "unexpected dropped events" : "expected dropped events did not happen" );
    m_circRunning = false; // All test units in this Circuit finished
}

