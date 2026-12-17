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
#include <QSet>

#include "kicadsymbols.h"

namespace
{
// ---- S-expression reader ------------------------------------------------------------

struct Node
{
    QString atom;        // Atom or string; empty for a list
    QList<Node> list;    // Items of a list
    bool isList = false;

    QString head() const { return ( isList && !list.isEmpty() ) ? list.first().atom : QString(); }

    const Node* child( const QString& name ) const
    {
        for( const Node& n : list ) if( n.head() == name ) return &n;
        return nullptr;
    }
    QList<const Node*> children( const QString& name ) const
    {
        QList<const Node*> found;
        for( const Node& n : list ) if( n.head() == name ) found.append( &n );
        return found;
    }
    QString str( int i ) const { return ( i < list.size() ) ? list.at( i ).atom : QString(); }
    double num( int i ) const { return str( i ).toDouble(); }
    bool hasAtom( const QString& a ) const
    {
        for( const Node& n : list ) if( !n.isList && n.atom == a ) return true;
        return false;
    }
};

class Reader
{
    public:
        explicit Reader( const QString& text ) : m_text( text ) {}

        bool parse( Node& root, QString& error )
        {
            skipSpace();
            if( m_pos >= m_text.size() || m_text.at( m_pos ) != '(' ) { error = fail("'(' expected"); return false; }
            if( !readList( root, 0, error ) ) return false;
            skipSpace();
            if( m_pos < m_text.size() ) { error = fail("text after the end of the library"); return false; }
            return true;
        }

    private:
        QString fail( const QString& what ) const
        { return QString("line %1: %2").arg( m_line ).arg( what ); }

        void skipSpace()
        {
            while( m_pos < m_text.size() && m_text.at( m_pos ).isSpace() )
            {
                if( m_text.at( m_pos ) == '\n' ) m_line++;
                m_pos++;
            }
        }

        bool readList( Node& node, int depth, QString& error )
        {
            if( depth > 256 ) { error = fail("nesting too deep"); return false; } // Untrusted file
            node.isList = true;
            m_pos++;                                                              // '('
            while( true )
            {
                skipSpace();
                if( m_pos >= m_text.size() ) { error = fail("unexpected end of file, ')' missing"); return false; }
                QChar c = m_text.at( m_pos );
                if( c == ')' ) { m_pos++; return true; }

                Node item;
                if( c == '(' ) { if( !readList( item, depth+1, error ) ) return false; }
                else if( c == '"' ) { if( !readString( item.atom, error ) ) return false; }
                else {
                    int start = m_pos;
                    while( m_pos < m_text.size() && !m_text.at( m_pos ).isSpace()
                        && m_text.at( m_pos ) != '(' && m_text.at( m_pos ) != ')' ) m_pos++;
                    item.atom = m_text.mid( start, m_pos-start );
                }
                node.list.append( item );
            }
        }

        bool readString( QString& out, QString& error )
        {
            m_pos++;                                                              // '"'
            while( m_pos < m_text.size() )
            {
                QChar c = m_text.at( m_pos++ );
                if( c == '"' ) return true;
                if( c == '\n' ) m_line++;
                if( c == '\\' && m_pos < m_text.size() )
                {
                    QChar e = m_text.at( m_pos++ );
                    out += ( e == 'n' ) ? QChar('\n') : e;   // \" \\ and any other escaped char
                }
                else out += c;
            }
            error = fail("unterminated string");
            return false;
        }

        const QString& m_text;
        int m_pos  = 0;
        int m_line = 1;
};

// ---- Symbol model ---------------------------------------------------------------------

using Interop::Pin;
using Interop::Unit;

// Sub-symbols are named "NAME_UNIT_STYLE": unit 0 is common to all units
bool unitAndStyle( const QString& subName, int& unit, int& style )
{
    QStringList parts = subName.split('_');
    if( parts.size() < 3 ) return false;
    bool okU, okS;
    unit  = parts.at( parts.size()-2 ).toInt( &okU );
    style = parts.last().toInt( &okS );
    return okU && okS;
}

QString pinLabel( QString name )
{
    if( name == "~" ) return QString();                                   // No name
    if( name.startsWith("~{") && name.endsWith("}") && name.count("~{") == 1 )
        return "!"+name.mid( 2, name.size()-3 );                          // Whole name overbarred
    return name.remove("~{").remove("}");
}

void readItems( const Node& node, Unit& unit )
{
    for( const Node& item : node.list )
    {
        QString h = item.head();
        if( h == "pin" )
        {
            Pin pin;
            QString type  = item.str( 1 );  // Electrical type
            QString style = item.str( 2 );  // Graphic style
            if     ( type == "no_connect" )     pin.type = "nc";
            else if( style.contains("inverted") ) pin.type = "inv";
            if( const Node* at = item.child("at") ) { pin.x = at->num( 1 ); pin.y = at->num( 2 ); pin.angle = int( at->num( 3 ) ); }
            if( const Node* len = item.child("length") ) pin.length = len->num( 1 );
            if( const Node* n = item.child("name")   ) pin.label = pinLabel( n->str( 1 ) );
            if( const Node* n = item.child("number") ) pin.id    = n->str( 1 );
            const Node* hide = item.child("hide");                  // "(hide yes)" or a bare "hide"
            pin.hidden = item.hasAtom("hide") || ( hide && hide->str( 1 ) != "no" );
            unit.pins.append( pin );
        }
        else if( h == "rectangle" )
        {
            const Node* s = item.child("start");
            const Node* e = item.child("end");
            if( s && e ) unit.rects.append( QRectF( QPointF( s->num( 1 ), s->num( 2 ) )
                                                  , QPointF( e->num( 1 ), e->num( 2 ) ) ).normalized() );
        }
    }
}
} // namespace

Interop::Report KicadSymbols::importLibrary( const QString& libFile, const QString& outDir )
{
    Interop::Report report;

    QFile file( libFile );
    if( file.size() > 64*1024*1024 ) { report.error = QString("%1: file too big").arg( libFile ); return report; }
    if( !file.open( QFile::ReadOnly | QFile::Text ) ) { report.error = libFile+": "+file.errorString(); return report; }
    QString text = QString::fromUtf8( file.readAll() );

    Node root;
    QString error;
    if( !Reader( text ).parse( root, error ) ) { report.error = libFile+": "+error; return report; }
    if( root.head() != "kicad_symbol_lib" ) { report.error = libFile+": not a KiCad symbol library (kicad_symbol_lib)"; return report; }

    QDir dir( outDir );
    if( !dir.exists() && !dir.mkpath(".") ) { report.error = outDir+": cannot create the folder"; return report; }

    QString libName = QFileInfo( libFile ).completeBaseName();

    QMap<QString, const Node*> symbols;
    for( const Node* sym : root.children("symbol") ) symbols[ sym->str( 1 ) ] = sym;

    for( const Node* sym : root.children("symbol") )
    {
        QString symName = sym->str( 1 );

        const Node* source = sym; // Derived symbols take pins and drawing from their parent
        QSet<QString> seen;
        while( const Node* ext = source->child("extends") )
        {
            QString parent = ext->str( 1 );
            if( seen.contains( parent ) || !symbols.contains( parent ) ) { source = nullptr; break; }
            seen.insert( parent );
            source = symbols.value( parent );
        }
        if( !source ) { report.warnings << symName+": parent symbol not found, skipped"; continue; }

        QMap<int, Unit> units;
        readItems( *source, units[0] ); // Items directly in the symbol: common to all units
        int deMorgan = 0;
        for( const Node* sub : source->children("symbol") )
        {
            int unit, style;
            if( !unitAndStyle( sub->str( 1 ), unit, style ) ) { report.warnings << symName+": sub-symbol "+sub->str( 1 )+" not understood, skipped"; continue; }
            if( style > 1 ) { deMorgan++; continue; } // Alternate body style
            readItems( *sub, units[unit] );
        }
        if( deMorgan ) report.warnings << symName+": alternate body style (De Morgan) ignored";

        Unit common = units.take( 0 );
        if( units.isEmpty() ) units[1] = Unit();

        for( auto it = units.cbegin(); it != units.cend(); ++it )
        {
            Unit unit = it.value();
            unit.pins  = common.pins  + unit.pins;
            unit.rects = common.rects + unit.rects;

            QString pkgName = symName;
            if( units.size() > 1 ) pkgName += "_"+QString( QChar('A'+( it.key()-1 )%26 ) );

            Interop::writePackage( dir, pkgName, "KiCad library "+libName+", symbol "+symName, unit, report );
        }
    }
    if( symbols.isEmpty() ) report.warnings << libFile+": no symbols";
    return report;
}
