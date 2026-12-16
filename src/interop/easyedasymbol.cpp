/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtMath>

#include "easyedasymbol.h"

// EasyEDA Standard open format (github.com/easyeda/easyeda-documents, Open-File-Format):
// pixels with Y down, 10 px per 100 mil grid. Shapes are "~" separated strings; a pin is
// "P~display~electric~spicePin~x~y~rotation~id" followed by "^^" parts: dot (connection
// point), path from the dot ("M x y h -20"), name, number, inverting dot and clock.

namespace
{
const double kMmPerPx = 0.254;

// Direction of the pin path from the dot, toward the body: "M x y h n", "v n" or "L x y"
bool pathVector( const QString& path, double x, double y, double& dx, double& dy )
{
    QStringList t = path.split(' ', Qt::SkipEmptyParts );
    if( t.size() < 5 || t[0] != "M" ) return false;
    bool ok = true;
    if     ( t[3] == "h" ) { dx = t[4].toDouble( &ok ); dy = 0; }
    else if( t[3] == "v" ) { dx = 0; dy = t[4].toDouble( &ok ); }
    else if( t[3] == "L" && t.size() >= 6 ) { dx = t[4].toDouble()-x; dy = t[5].toDouble( &ok )-y; }
    else return false;
    return ok;
}

QRectF pointsRect( const QString& points ) // "x1 y1 x2 y2 ..."
{
    QStringList t = points.split(' ', Qt::SkipEmptyParts );
    QRectF r;
    for( int i=0; i+1 < t.size(); i+=2 )
    {
        QRectF p( t[i].toDouble(), t[i+1].toDouble(), 0, 0 );
        r = ( i == 0 ) ? p : QRectF( QPointF( qMin( r.left(), p.left() ), qMin( r.top(), p.top() ) )
                                   , QPointF( qMax( r.right(), p.right() ), qMax( r.bottom(), p.bottom() ) ) );
    }
    return r;
}
} // namespace

Interop::Report EasyedaSymbol::importSymbol( const QString& jsonFile, const QString& outDir )
{
    Interop::Report report;

    QFile file( jsonFile );
    if( file.size() > 64*1024*1024 ) { report.error = QString("%1: file too big").arg( jsonFile ); return report; }
    if( !file.open( QFile::ReadOnly ) ) { report.error = jsonFile+": "+file.errorString(); return report; }

    QJsonParseError jsonError;
    QJsonObject doc = QJsonDocument::fromJson( file.readAll(), &jsonError ).object();
    if( jsonError.error != QJsonParseError::NoError ) {
        report.error = QString("%1: offset %2: %3").arg( jsonFile ).arg( jsonError.offset ).arg( jsonError.errorString() );
        return report;
    }
    if( doc.value("dataStr").isObject() ) doc = doc.value("dataStr").toObject();       // Wrapped document
    else if( doc.value("dataStr").isString() )
        doc = QJsonDocument::fromJson( doc.value("dataStr").toString().toUtf8() ).object();

    // Head: object {x, y, c_para{name...}} or string "docType~version~x~y~key`value`..."
    double ox = 0, oy = 0;
    QString symName;
    QJsonValue head = doc.value("head");
    if( head.isObject() )
    {
        QJsonObject h = head.toObject();
        ox = h.value("x").toVariant().toDouble();
        oy = h.value("y").toVariant().toDouble();
        symName = h.value("c_para").toObject().value("name").toString();
    }
    else if( head.isString() )
    {
        QStringList f = head.toString().split('~');
        ox = f.value( 2 ).toDouble();
        oy = f.value( 3 ).toDouble();
        QStringList para = f.value( 4 ).split('`');
        int i = para.indexOf("name");
        if( i >= 0 && i % 2 == 0 ) symName = para.value( i+1 );
    }
    if( !doc.value("shape").isArray() ) { report.error = jsonFile+": not an EasyEDA Standard document (no shape list)"; return report; }
    if( symName.isEmpty() ) symName = QFileInfo( jsonFile ).completeBaseName();

    Interop::Unit unit;
    int skipped = 0;
    for( const QJsonValue& v : doc.value("shape").toArray() )
    {
        QString shape = v.toString();
        QStringList f = shape.section("^^", 0, 0 ).split('~');
        QString cmd = f.value( 0 );
        if( cmd == "P" )
        {
            QStringList parts = shape.split("^^");
            if( parts.size() < 5 ) { skipped++; continue; }
            QStringList dot    = parts[1].split('~');
            QStringList path   = parts[2].split('~');
            QStringList name   = parts[3].split('~');
            QStringList number = parts[4].split('~');
            QStringList invert = parts.value( 5 ).split('~');

            double x = dot.value( 0 ).toDouble(), y = dot.value( 1 ).toDouble(), dx, dy;
            if( !pathVector( path.value( 0 ), x, y, dx, dy ) ) { skipped++; continue; }

            Interop::Pin pin;
            pin.x = ( x-ox )*kMmPerPx;
            pin.y = -( y-oy )*kMmPerPx;
            pin.length = qSqrt( dx*dx + dy*dy )*kMmPerPx;
            pin.angle  = ( qRound( qRadiansToDegrees( qAtan2( -dy, dx ) )/90 )*90 + 360 )%360;
            pin.id     = number.value( 4 ).isEmpty() ? f.value( 3 ) : number.value( 4 ); // Else the spice pin number
            pin.label  = ( name.value( 0 ) == "1" ) ? name.value( 4 ) : QString();
            pin.type   = ( invert.value( 0 ) == "1" ) ? "inv" : "";
            pin.hidden = ( f.value( 1 ) != "show" );
            unit.pins.append( pin );
        }
        else if( cmd == "R" && f.size() > 6 )                      // R~x~y~rx~ry~width~height
            unit.rects.append( QRectF( f[1].toDouble(), f[2].toDouble(), f[5].toDouble(), f[6].toDouble() ) );
        else if( ( cmd == "PL" || cmd == "PG" ) && f.size() > 1 )  // PL~points~...
            unit.rects.append( pointsRect( f[1] ) );
    }
    if( unit.pins.isEmpty() && !skipped ) { report.error = jsonFile+": no symbol pins (EasyEDA Standard schematic library expected)"; return report; }
    if( skipped ) report.warnings << symName+QString(": %1 pins not understood, skipped").arg( skipped );

    for( QRectF& r : unit.rects ) // Pixels, Y down -> mm, Y up
        r = QRectF( QPointF( ( r.left()-ox )*kMmPerPx, -( r.bottom()-oy )*kMmPerPx )
                  , QPointF( ( r.right()-ox )*kMmPerPx, -( r.top()-oy )*kMmPerPx ) );

    QDir dir( outDir );
    if( !dir.exists() && !dir.mkpath(".") ) { report.error = outDir+": cannot create the folder"; return report; }

    Interop::writePackage( dir, symName, "EasyEDA symbol "+QFileInfo( jsonFile ).fileName(), unit, report );
    return report;
}
