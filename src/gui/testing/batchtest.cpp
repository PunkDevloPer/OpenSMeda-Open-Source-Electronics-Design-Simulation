/***************************************************************************
 *   Copyright (C) 2024 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QTimer>
#include <QDebug>
#include <QCoreApplication>

#include "batchtest.h"
#include "component.h"
#include "circuitwidget.h"
#include "simulator.h"

bool BatchTest::m_running = false;
bool BatchTest::m_circRunning = false;
int  BatchTest::m_waitTicks = 0;
bool BatchTest::m_expectCircError = false;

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

    m_testUnits.clear();
    m_expectCircError = false;
    m_circRunning = true;
    m_waitTicks = 0;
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

    bool circError = Simulator::self()->circuitError(); // Valid circuits must not have undetermined nodes
    if( circError != m_expectCircError )
        circuitFailed( circError ? "unexpected circuit error (floating node or singular matrix)"
                                 : "expected circuit error was not raised" );
    m_circRunning = false; // All test units in this Circuit finished
}

