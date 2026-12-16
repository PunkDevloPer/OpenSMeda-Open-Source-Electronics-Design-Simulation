/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include "libraryimport.h"
#include "kicadsymbols.h"
#include "eaglelibrary.h"
#include "easyedasymbol.h"

Interop::Report Interop::importLibrary( const QString& libFile, const QString& outDir )
{
    QString lower = libFile.toLower();
    if( lower.endsWith(".kicad_sym") ) return KicadSymbols::importLibrary( libFile, outDir );
    if( lower.endsWith(".lbr") )       return EagleLibrary::importLibrary( libFile, outDir );
    if( lower.endsWith(".json") )      return EasyedaSymbol::importSymbol( libFile, outDir );

    Report report;
    report.error = libFile+": unsupported library format (use .kicad_sym, .lbr or .json)";
    return report;
}
