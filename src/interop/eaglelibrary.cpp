/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QXmlStreamReader>

#include "eaglelibrary.h"

// Eagle stores millimetres with the Y axis up, like KiCad. A pin's (x,y) is its connection
// point and its rotation (R0, R90...) gives the direction toward the body: R0 points right,
// as KiCad's PIN_RIGHT. Lengths follow KiCad's Eagle importer (sch_io_eagle.cpp, loadPin).

namespace
{
const int kSymbolsLayer = 94;  // Body outline of the symbols

struct EaglePin
{
    QString name;              // Full name, "@n" included: <connect> refers to it
    Interop::Pin pin;
};

struct Symbol
{
    QList<EaglePin> pins;
    QList<QRectF> rects;
};

struct Gate { QString name, symbol; };

struct DeviceSet
{
    QString name;
    QList<Gate> gates;
    QMap<QString, QString> pads; // "gate\npin" -> pads of the first device
    int devices = 0;
};

int rotDegrees( const QString& rot, bool* mirror = nullptr ) // "R90", "MR180", "SR0"...
{
    if( mirror ) *mirror = rot.contains('M');
    int r = rot.indexOf('R');
    return ( r < 0 ) ? 0 : int( rot.mid( r+1 ).toDouble() );
}

double attr( const QXmlStreamAttributes& a, const char* name ) { return a.value( name ).toString().toDouble(); }

QString pinLabel( QString name )
{
    name = name.section('@', 0, 0 );               // "GND@2": suffix only tells duplicates apart
    if( name.startsWith('!') )
    {
        QString rest = name.mid( 1 );
        if( rest.endsWith('!') ) rest.chop( 1 );
        if( !rest.contains('!') ) return "!"+rest;   // Whole name overbarred
    }
    return name.remove('!');                       // Partial overbars are not supported
}

Interop::Pin readPin( const QXmlStreamAttributes& a )
{
    Interop::Pin pin;
    pin.x = attr( a, "x" );
    pin.y = attr( a, "y" );
    bool mirror;
    int deg = rotDegrees( a.value("rot").toString(), &mirror );
    if( mirror ) deg = 180-deg;                    // Mirrored about the Y axis
    pin.angle = ( deg%360 + 360 )%360;

    QString length = a.hasAttribute("length") ? a.value("length").toString() : "long";
    if     ( length == "point"  ) pin.length = 0;
    else if( length == "short"  ) pin.length = 2.54;
    else if( length == "middle" ) pin.length = 5.08;
    else                          pin.length = 7.62;

    QString function = a.value("function").toString();
    if     ( a.value("direction").toString() == "nc" )     pin.type = "nc";
    else if( function == "dot" || function == "dotclk" ) pin.type = "inv";

    pin.label = pinLabel( a.value("name").toString() );
    return pin;
}

QRectF readRect( const QXmlStreamAttributes& a )
{
    QRectF r = QRectF( QPointF( attr( a, "x1" ), attr( a, "y1" ) ), QPointF( attr( a, "x2" ), attr( a, "y2" ) ) ).normalized();
    if( rotDegrees( a.value("rot").toString() )%180 == 90 ) // Turned a quarter: swap the sides around the centre
        r = QRectF( 0, 0, r.height(), r.width() ).translated( r.center()-QPointF( r.height()/2, r.width()/2 ) );
    return r;
}
} // namespace

Interop::Report EagleLibrary::importLibrary( const QString& libFile, const QString& outDir )
{
    Interop::Report report;

    QFile file( libFile );
    if( file.size() > 64*1024*1024 ) { report.error = QString("%1: file too big").arg( libFile ); return report; }
    if( !file.open( QFile::ReadOnly ) ) { report.error = libFile+": "+file.errorString(); return report; }

    QMap<QString, Symbol> symbols;
    QStringList symbolOrder;
    QList<DeviceSet> deviceSets;
    bool isEagle = false, hasLibrary = false;

    QXmlStreamReader xml( &file );        // Does not fetch eagle.dtd; entity expansion is limited
    QString symbol;                       // Symbol being read
    DeviceSet* deviceSet = nullptr;
    while( !xml.atEnd() )
    {
        xml.readNext();
        if( xml.isEndElement() )
        {
            if     ( xml.name() == QString("symbol")    ) symbol.clear();
            else if( xml.name() == QString("deviceset") ) deviceSet = nullptr;
            continue;
        }
        if( !xml.isStartElement() ) continue;

        QString tag = xml.name().toString();
        QXmlStreamAttributes a = xml.attributes();

        if( tag == "eagle" ) isEagle = true;
        else if( tag == "library" ) hasLibrary = true;
        else if( tag == "symbol" )
        {
            symbol = a.value("name").toString();
            symbols[ symbol ] = Symbol();
            symbolOrder.append( symbol );
        }
        else if( !symbol.isEmpty() )
        {
            if( tag == "pin" ) symbols[ symbol ].pins.append( { a.value("name").toString(), readPin( a ) } );
            else if( int( attr( a, "layer" ) ) == kSymbolsLayer )
            {
                if( tag == "rectangle" ) symbols[ symbol ].rects.append( readRect( a ) );
                else if( tag == "wire" ) symbols[ symbol ].rects.append( QRectF( QPointF( attr( a, "x1" ), attr( a, "y1" ) )
                                                                               , QPointF( attr( a, "x2" ), attr( a, "y2" ) ) ).normalized() );
            }
        }
        else if( tag == "deviceset" )
        {
            deviceSets.append( DeviceSet() );
            deviceSet = &deviceSets.last();
            deviceSet->name = a.value("name").toString();
        }
        else if( deviceSet )
        {
            if( tag == "gate" ) deviceSet->gates.append( { a.value("name").toString(), a.value("symbol").toString() } );
            else if( tag == "device" ) deviceSet->devices++;
            else if( tag == "connect" && deviceSet->devices == 1 )  // Pads of the first device
                deviceSet->pads[ a.value("gate").toString()+"\n"+a.value("pin").toString() ] = a.value("pad").toString();
        }
    }
    if( xml.hasError() ) {
        report.error = QString("%1: line %2: %3").arg( libFile ).arg( xml.lineNumber() ).arg( xml.errorString() );
        return report;
    }
    if( !isEagle || !hasLibrary ) { report.error = libFile+": not an Eagle library (<eagle><drawing><library>)"; return report; }

    QDir dir( outDir );
    if( !dir.exists() && !dir.mkpath(".") ) { report.error = outDir+": cannot create the folder"; return report; }

    QString libName = QFileInfo( libFile ).completeBaseName();

    auto unitOf = [&]( const Symbol& sym, const QString& gate, const DeviceSet* ds ){
        Interop::Unit unit;
        unit.rects = sym.rects;
        for( const EaglePin& ep : sym.pins )
        {
            Interop::Pin pin = ep.pin;
            QString pads = ds ? ds->pads.value( gate+"\n"+ep.name ) : QString();
            QStringList padList = pads.split(' ', Qt::SkipEmptyParts );
            pin.id = padList.isEmpty() ? ep.name : padList.first(); // No package: the pin name
            if( padList.size() > 1 )
                report.warnings << QString("%1: pin %2 has pads %3, only %4 used").arg( ds->name, ep.name, pads, padList.first() );
            unit.pins.append( pin );
        }
        return unit;
    };

    if( deviceSets.isEmpty() )                     // Symbols only
        for( const QString& name : symbolOrder )
            Interop::writePackage( dir, name, "Eagle library "+libName+", symbol "+name, unitOf( symbols.value( name ), "", nullptr ), report );

    for( const DeviceSet& ds : deviceSets )
    {
        if( ds.devices > 1 ) report.warnings << QString("%1: %2 devices, pads taken from the first one").arg( ds.name ).arg( ds.devices );
        for( const Gate& gate : ds.gates )
        {
            QString pkgName = ds.name;
            if( ds.gates.size() > 1 ) pkgName += "_"+gate.name;
            if( !symbols.contains( gate.symbol ) ) { report.warnings << pkgName+": symbol "+gate.symbol+" not found, skipped"; continue; }
            Interop::writePackage( dir, pkgName, "Eagle library "+libName+", device set "+ds.name
                                 , unitOf( symbols.value( gate.symbol ), gate.name, &ds ), report );
        }
    }
    if( symbols.isEmpty() ) report.warnings << libFile+": no symbols";
    return report;
}
