/***************************************************************************
 *   Copyright (C) 2012 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QApplication>
#include <QTranslator>
#include <QStandardPaths>
#include <QtGui>

#include "mainwindow.h"
#include "circuitwidget.h"
#include "editorwindow.h"
#include "batchtest.h"
#include "libraryimport.h"

void myMessageOutput( QtMsgType type, const QMessageLogContext &context, const QString &msg )
{
    QByteArray localMsg = msg.toLocal8Bit();
    const char* file     = context.file ? context.file : "";
    const char* function = context.function ? context.function : "";
    switch (type) {
    case QtDebugMsg:
        if( CircuitWidget::self() ) CircuitWidget::self()->simDebugMessage( msg );
        fprintf( stderr, "%s \n", localMsg.constData() );
        break;
    case QtInfoMsg:
        fprintf(stderr, "Info: %s (%s:%u, %s)\n", localMsg.constData(), file, context.line, function);
        break;
    case QtWarningMsg:
        fprintf(stderr, "Warning: %s (%s:%u, %s)\n", localMsg.constData(), file, context.line, function);
        break;
    case QtCriticalMsg:
        fprintf(stderr, "Critical: %s (%s:%u, %s)\n", localMsg.constData(), file, context.line, function);
        break;
    case QtFatalMsg:
        fprintf(stderr, "Fatal: %s (%s:%u, %s)\n", localMsg.constData(), file, context.line, function);
        break;
    }
}

QString langFile( QString locale )
{
    QString langF = ":/simulide_"+locale+".qm";

    if( !QFile::exists( langF ) ) langF = "";

    return langF;
}

int main( int argc, char *argv[] )
{
    qInstallMessageHandler( myMessageOutput );

#ifdef _WIN32
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
#endif

    if( argc > 1 && QString( argv[1] ) == "-importsym" ) // Headless: no window, no display needed
    {
        QCoreApplication core( argc, argv );
        if( argc != 4 ){
            fprintf( stderr, "Usage: simulide -importsym <library.kicad_sym|library.lbr> <output folder>\n" );
            return 2;
        }
        Interop::Report report = Interop::importLibrary( QString::fromLocal8Bit( argv[2] )
                                                                , QString::fromLocal8Bit( argv[3] ) );
        for( const QString& f : report.written  ) printf( "written: %s\n", qPrintable( f ) );
        for( const QString& w : report.warnings ) printf( "warning: %s\n", qPrintable( w ) );
        if( !report.error.isEmpty() ) fprintf( stderr, "ERROR: %s\n", qPrintable( report.error ) );
        return report.error.isEmpty() ? 0 : 1;
    }

    QApplication app( argc, argv );

    QSettings settings( QStandardPaths::standardLocations( QStandardPaths::AppDataLocation).first()+"/simulide.ini",  QSettings::IniFormat, 0l );

    QString locale = QLocale::system().name();
    if( settings.contains( "language" ) ) locale = settings.value( "language" ).toString();

    QString langF = langFile( locale );
    if( langF == "" )
    {
        locale = QLocale::system().name().split("_").first();
        langF = langFile( locale );
    }
    if( langF == "" ) langF = ":/simulide_en.qm";

    QTranslator translator;
    if( translator.load( langF ) )
        app.installTranslator( &translator );

    app.setApplicationVersion( APP_VERSION );

    MainWindow window;
    window.setLoc( locale );
    window.show();

    bool noGui = false;

    for( int i=1; i<argc; ++i )
    {
        QString arg = QString::fromStdString( argv[i] );

        if( arg == "-nogui")
        {
            window.hideGui();
            noGui = true;
        }
        else if( arg == "-screenshot" ) // Save an image of the window and quit (docs, UI smoke test)
        {
            i++;
            if( i >= argc ){
                qDebug() <<"ERROR: missing argument for"<< arg;
                break;
            }
            QString file = QString::fromStdString( argv[i] );
            window.showNormal();
            window.resize( 1440, 900 );
            QTimer::singleShot( 1500, &window, [&window, file](){
                bool ok = window.grab().save( file );
                if( !ok ) qDebug() <<"ERROR: can't save screenshot"<< file;
                QCoreApplication::exit( ok ? 0 : 1 ); } );
        }
        else if( arg == "-test" )
        {
            i++;
            if( i >= argc ){
                qDebug() <<"ERROR: missing argument for"<< arg;
                break;
            }
            arg = QString::fromStdString( argv[i] );
            QTimer::singleShot( 500, [arg](){ BatchTest::doBatchTest( arg ); } );
            break;
        }
        else{
            QString file = "file://";
            if( arg.startsWith( file ) ) arg.replace( file, "" ).replace("\r\n", "" ).replace("%20", " ");
#ifdef _WIN32
            if( arg.startsWith( "/" )) arg.remove( 0, 1 );
#endif
            if( !QFile::exists( arg ) ){
                qDebug() <<"ERROR: unrecognized argument"<< arg;
                break;
            }
            if( arg.endsWith(".sim2") || arg.endsWith(".sim1"))
            {
                QTimer::singleShot( 500, CircuitWidget::self()
                                  , [arg,noGui]()->void{ CircuitWidget::self()->loadCirc( arg );
                                                   if( noGui ) MainWindow::self()->hideGui(); } );
            }
            else{
                QTimer::singleShot( 500, CircuitWidget::self()
                                   , [arg]()->void{ EditorWindow::self()->loadFile( arg ); } );
            }
            break;
        }
    }

    return app.exec();
}

