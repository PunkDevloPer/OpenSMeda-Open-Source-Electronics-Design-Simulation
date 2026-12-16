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
#include <QRectF>
#include <QSaveFile>
#include <QSet>
#include <QTextStream>
#include <QtMath>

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

const double kPxPerMm = 8/2.54;   // SimulIDE grid: 8 px per 100 mil

struct Pin
{
    QString number;
    QString name;
    QString type;     // Electrical type
    QString style;    // Graphic style
    double x = 0, y = 0, length = 0; // mm, Y up
    int angle = 0;    // Direction from the connection point toward the body
    bool hidden = false;
};

struct Unit
{
    QList<Pin> pins;
    QList<QRectF> rects; // mm, Y up; other shapes are not converted
};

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

void readItems( const Node& node, Unit& unit )
{
    for( const Node& item : node.list )
    {
        QString h = item.head();
        if( h == "pin" )
        {
            Pin pin;
            pin.type  = item.str( 1 );
            pin.style = item.str( 2 );
            if( const Node* at = item.child("at") ) { pin.x = at->num( 1 ); pin.y = at->num( 2 ); pin.angle = int( at->num( 3 ) ); }
            if( const Node* len = item.child("length") ) pin.length = len->num( 1 );
            if( const Node* n = item.child("name")   ) pin.name   = n->str( 1 );
            if( const Node* n = item.child("number") ) pin.number = n->str( 1 );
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

QString pinLabel( QString name )
{
    if( name == "~" ) return QString();                                   // No name
    if( name.startsWith("~{") && name.endsWith("}") && name.count("~{") == 1 )
        return "!"+name.mid( 2, name.size()-3 );                          // Whole name overbarred
    return name.remove("~{").remove("}");
}

QString fileSafe( QString name )
{
    for( QChar& c : name )
        if( !c.isLetterOrNumber() && c != '-' && c != '+' && c != '.' ) c = '_';
    return name;
}

QString packageText( const QString& libName, const QString& symName, const QString& pkgName, const Unit& unit )
{
    // Body: box around the inner ends of the pins and the rectangles, on the 8 px grid
    double minX = 1e9, minY = 1e9, maxX = -1e9, maxY = -1e9;
    auto add = [&]( QPointF p ){ p = QPointF( qRound64( p.x()*1e6 )/1e6, qRound64( p.y()*1e6 )/1e6 ); // cos(270°) is not 0
                                 minX = qMin( minX, p.x() ); minY = qMin( minY, p.y() );
                                 maxX = qMax( maxX, p.x() ); maxY = qMax( maxY, p.y() ); };
    auto toPx = []( double x, double y ){ return QPointF( x*kPxPerMm, -y*kPxPerMm ); };

    for( const Pin& pin : unit.pins )
    {
        double a = qDegreesToRadians( double( pin.angle ) );
        add( toPx( pin.x+pin.length*qCos( a ), pin.y+pin.length*qSin( a ) ) );
    }
    for( const QRectF& r : unit.rects ) { add( toPx( r.left(), r.top() ) ); add( toPx( r.right(), r.bottom() ) ); }

    int left   = int( qFloor( minX/8 ) )*8;            // Callers ensure at least one pin
    int top    = int( qFloor( minY/8 ) )*8;
    int width  = qMax( 1, int( qCeil( maxX/8 ) ) - left/8 );
    int height = qMax( 1, int( qCeil( maxY/8 ) ) - top/8 );

    QString comment = QString("Imported from KiCad library %1, symbol %2. Pins and body box only: "
                              "no electrical model, it does not simulate.").arg( libName, symName );
    comment.replace("--", "- -");

    QString out;
    QTextStream s( &out );
    s << "<!-- " << comment << " -->\n\n";
    s << "<packageB name=\"" << pkgName.toHtmlEscaped() << "\" width=\"" << width << "\" height=\"" << height
      << "\" background=\"\" type=\"None\" logic_symbol=\"false\" >\n\n";

    QSet<QString> ids;
    int index = 0;
    for( const Pin& pin : unit.pins )
    {
        index++;
        QString id = pin.number;
        id.remove(' ');
        if( id.isEmpty() ) id = "P"+QString::number( index );
        QString unique = id;
        for( int n=2; ids.contains( unique ); ++n ) unique = id+"_"+QString::number( n ); // Stacked pins
        ids.insert( unique );

        QString type;
        if     ( pin.type == "no_connect" )   type = "nc";
        else if( pin.style.contains("inverted") ) type = "inv";

        QPointF p = toPx( pin.x, pin.y );
        s << "    <pin type=\"" << type
          << "\" xpos=\""   << qRound( p.x() ) - left
          << "\" ypos=\""   << qRound( p.y() ) - top
          << "\" angle=\""  << ( ( pin.angle+180 ) % 360 + 360 ) % 360
          << "\" length=\"" << qMax( 1, qRound( pin.length*kPxPerMm ) )
          << "\" space=\"0\" id=\"" << unique.toHtmlEscaped()
          << "\" label=\"" << pinLabel( pin.name ).toHtmlEscaped() << "\" />\n";
    }
    s << "    \n</packageB>\n";
    return out;
}
} // namespace

KicadSymbols::Report KicadSymbols::importLibrary( const QString& libFile, const QString& outDir )
{
    Report report;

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
            if( unit.pins.isEmpty() ) { report.warnings << symName+": no pins, skipped"; continue; }

            QString pkgName = symName;
            if( units.size() > 1 ) pkgName += "_"+QString( QChar('A'+( it.key()-1 )%26 ) );

            int hidden = 0;
            for( const Pin& p : unit.pins ) if( p.hidden ) hidden++;
            if( hidden ) report.warnings << pkgName+QString(": %1 hidden pins included").arg( hidden );

            QString path = dir.filePath( fileSafe( pkgName )+".package" );
            if( QFile::exists( path ) ) { report.warnings << path+": already exists, not overwritten"; continue; }

            QSaveFile out( path ); // Atomic: nothing written unless all of it is
            if( !out.open( QFile::WriteOnly | QFile::Text ) ) { report.warnings << path+": "+out.errorString(); continue; }
            out.write( packageText( libName, symName, pkgName, unit ).toUtf8() );
            if( !out.commit() ) { report.warnings << path+": "+out.errorString(); continue; }
            report.written << path;
        }
    }
    if( symbols.isEmpty() ) report.warnings << libFile+": no symbols";
    return report;
}
