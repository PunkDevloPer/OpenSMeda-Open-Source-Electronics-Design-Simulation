/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QSet>
#include <QTextStream>
#include <QtMath>

#include "packagewriter.h"

namespace
{
const double kPxPerMm = 8/2.54;   // SimulIDE grid: 8 px per 100 mil

QString fileSafe( QString name )
{
    for( QChar& c : name )
        if( !c.isLetterOrNumber() && c != '-' && c != '+' && c != '.' ) c = '_';
    return name;
}

QString packageText( const QString& pkgName, const QString& source, const Interop::Unit& unit )
{
    // Body: box around the inner ends of the pins and the outline, on the 8 px grid
    double minX = 1e9, minY = 1e9, maxX = -1e9, maxY = -1e9;
    auto add = [&]( QPointF p ){ p = QPointF( qRound64( p.x()*1e6 )/1e6, qRound64( p.y()*1e6 )/1e6 ); // cos(270°) is not 0
                                 minX = qMin( minX, p.x() ); minY = qMin( minY, p.y() );
                                 maxX = qMax( maxX, p.x() ); maxY = qMax( maxY, p.y() ); };
    auto toPx = []( double x, double y ){ return QPointF( x*kPxPerMm, -y*kPxPerMm ); };

    for( const Interop::Pin& pin : unit.pins )
    {
        double a = qDegreesToRadians( double( pin.angle ) );
        add( toPx( pin.x+pin.length*qCos( a ), pin.y+pin.length*qSin( a ) ) );
    }
    for( const QRectF& r : unit.rects ) { add( toPx( r.left(), r.top() ) ); add( toPx( r.right(), r.bottom() ) ); }

    int left   = int( qFloor( minX/8 ) )*8;            // The caller ensures at least one pin
    int top    = int( qFloor( minY/8 ) )*8;
    int width  = qMax( 1, int( qCeil( maxX/8 ) ) - left/8 );
    int height = qMax( 1, int( qCeil( maxY/8 ) ) - top/8 );

    QString comment = QString("Imported from %1. Pins and body box only: "
                              "no electrical model, it does not simulate.").arg( source );
    comment.replace("--", "- -");

    QString out;
    QTextStream s( &out );
    s << "<!-- " << comment << " -->\n\n";
    s << "<packageB name=\"" << pkgName.toHtmlEscaped() << "\" width=\"" << width << "\" height=\"" << height
      << "\" background=\"\" type=\"None\" logic_symbol=\"false\" >\n\n";

    QSet<QString> ids;
    int index = 0;
    for( const Interop::Pin& pin : unit.pins )
    {
        index++;
        QString id = pin.id;
        id.remove(' ');
        if( id.isEmpty() ) id = "P"+QString::number( index );
        QString unique = id;
        for( int n=2; ids.contains( unique ); ++n ) unique = id+"_"+QString::number( n ); // Stacked pins
        ids.insert( unique );

        QPointF p = toPx( pin.x, pin.y );
        s << "    <pin type=\"" << pin.type
          << "\" xpos=\""   << qRound( p.x() ) - left
          << "\" ypos=\""   << qRound( p.y() ) - top
          << "\" angle=\""  << ( ( pin.angle+180 ) % 360 + 360 ) % 360
          << "\" length=\"" << qMax( 1, qRound( pin.length*kPxPerMm ) )
          << "\" space=\"0\" id=\"" << unique.toHtmlEscaped()
          << "\" label=\"" << pin.label.toHtmlEscaped() << "\" />\n";
    }
    s << "    \n</packageB>\n";
    return out;
}
} // namespace

void Interop::writePackage( const QDir& dir, const QString& pkgName, const QString& source,
                            const Unit& unit, Report& report )
{
    if( unit.pins.isEmpty() ) { report.warnings << pkgName+": no pins, skipped"; return; }

    int hidden = 0;
    for( const Pin& p : unit.pins ) if( p.hidden ) hidden++;
    if( hidden ) report.warnings << pkgName+QString(": %1 hidden pins included").arg( hidden );

    QString path = dir.filePath( fileSafe( pkgName )+".package" );
    if( QFile::exists( path ) ) { report.warnings << path+": already exists, not overwritten"; return; }

    QSaveFile out( path ); // Atomic: nothing written unless all of it is
    if( !out.open( QFile::WriteOnly | QFile::Text ) ) { report.warnings << path+": "+out.errorString(); return; }
    out.write( packageText( pkgName, source, unit ).toUtf8() );
    if( !out.commit() ) { report.warnings << path+": "+out.errorString(); return; }
    report.written << path;
}
