/***************************************************************************
 *   Copyright (C) 2025 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QApplication>
#include <QFile>
#include <QDebug>
#include <QMap>
#include <QPainter>

#include "thememanager.h"
#include "mainwindow.h"
#include "componentlist.h"
#include "circuitwidget.h"
#include "editorwindow.h"
#include "circuit.h"

ThemeManager* ThemeManager::m_pSelf = nullptr;

// UI colors of each theme, used for the QPalette and for the @name@ tokens of ui.qss
static const QMap<QString, QRgb> kDarkUi = {
    {"panel", 0xFF1C1F24}, {"field", 0xFF24272D}, {"hover", 0xFF2A2E35}, {"pressed", 0xFF33373F},
    {"border",0xFF2E3138}, {"text",  0xFFE4E6EB}, {"muted", 0xFF8A909A}, {"accent",  0xFF1D9E75},
    {"onaccent", 0xFFFFFFFF} };
static const QMap<QString, QRgb> kLightUi = {
    {"panel", 0xFFF5F6F8}, {"field", 0xFFFFFFFF}, {"hover", 0xFFE9EBEF}, {"pressed", 0xFFDDE0E5},
    {"border",0xFFDADDE2}, {"text",  0xFF1F2328}, {"muted", 0xFF5F6670}, {"accent",  0xFF0F6E56},
    {"onaccent", 0xFFFFFFFF} };

static QPalette makePalette( const QMap<QString, QRgb>& c )
{
    QPalette p;
    p.setColor( QPalette::Window         , QColor( c["panel"] ) );
    p.setColor( QPalette::WindowText     , QColor( c["text"] ) );
    p.setColor( QPalette::Base           , QColor( c["field"] ) );
    p.setColor( QPalette::AlternateBase  , QColor( c["panel"] ) );
    p.setColor( QPalette::Text           , QColor( c["text"] ) );
    p.setColor( QPalette::Button         , QColor( c["field"] ) );
    p.setColor( QPalette::ButtonText     , QColor( c["text"] ) );
    p.setColor( QPalette::Highlight      , QColor( c["accent"] ) );
    p.setColor( QPalette::HighlightedText, QColor( c["onaccent"] ) );
    p.setColor( QPalette::ToolTipBase    , QColor( c["field"] ) );
    p.setColor( QPalette::ToolTipText    , QColor( c["text"] ) );
    p.setColor( QPalette::PlaceholderText, QColor( c["muted"] ) );
    p.setColor( QPalette::Link           , QColor( c["accent"] ) );
    p.setColor( QPalette::Light          , QColor( c["hover"] ) );
    p.setColor( QPalette::Midlight       , QColor( c["hover"] ) );
    p.setColor( QPalette::Mid            , QColor( c["border"] ) );
    p.setColor( QPalette::Dark           , QColor( c["pressed"] ) );
    p.setColor( QPalette::Disabled, QPalette::WindowText, QColor( c["muted"] ) );
    p.setColor( QPalette::Disabled, QPalette::Text      , QColor( c["muted"] ) );
    p.setColor( QPalette::Disabled, QPalette::ButtonText, QColor( c["muted"] ) );
    return p;
}

ThemeManager::ThemeManager()
{
    m_pSelf = this;

    m_darkColors.resize( 4 );
    m_lightColors.resize( 4 );
    m_colors.resize( 4 );

    m_darkColors[0] = 0xFF121418;  // Circuit back
    m_darkColors[1] = 0xFF3A3E46;  // Circuit grid dots
    m_darkColors[2] = 0xFF1C1F24;  // Comp back
    m_darkColors[3] = 0xFFC9CCD3;  // Comp fore, Pin, Conn

    m_lightColors[0] = 0xFFFFFFFF;
    m_lightColors[1] = 0xFFC4C8CF;
    m_lightColors[2] = 0xFFFFFFFF;
    m_lightColors[3] = 0xFF1F2328;

    for( uint i=0; i<m_colors.size(); ++i )
        m_colors[i] = m_lightColors[i];

    m_darkPalette  = makePalette( kDarkUi );
    m_lightPalette = makePalette( kLightUi );

    QFile file(":/ui.qss");
    if( file.open( QFile::ReadOnly | QFile::Text ) ) m_styleSheet = QString::fromUtf8( file.readAll() );
    else qDebug() << "ThemeManager Error: can't read :/ui.qss";
}
ThemeManager::~ThemeManager(){}

void ThemeManager::setTheme( Theme theme ) // Always applies: also sets the first theme at startup
{
    m_currentTheme = theme;
    m_isDark = m_currentTheme == Theme::Dark;

    const QMap<QString, QRgb>& ui = m_isDark ? kDarkUi : kLightUi;
    QString styleSheet = m_styleSheet;
    for( auto it = ui.cbegin(); it != ui.cend(); ++it )
        styleSheet.replace( "@"+it.key()+"@", QColor( it.value() ).name() );

    QApplication::setPalette( m_isDark ? m_darkPalette : m_lightPalette );
    qApp->setStyleSheet( styleSheet );

    ComponentList::self()->setTheme( m_isDark );
    CircuitWidget::self()->updateIcons();
    EditorWindow::self()->updateIcons();
    MainWindow::self()->updateIcons();

    for( uint i=0; i<m_colors.size(); ++i )
        m_colors[i] = m_isDark? m_darkColors[i] : m_lightColors[i];

    Circuit::self()->update();
}

uint32_t* ThemeManager::getColorPtr( uint index )
{
    if( index >= m_colors.size() ) index = 0;
    return &m_colors[index];
}

QIcon ThemeManager::icon( QString iconFile )
{
    // Monochrome icons take the theme's icon color, rendered at 64 px for HiDPI;
    // colored icons (simulation state) are kept as they are.
    QImage image = QIcon( iconFile ).pixmap( 64, 64 ).toImage().convertToFormat( QImage::Format_ARGB32 );
    if( image.isNull() ) return QIcon();      // Missing resource: no icon, nothing to tint
    for( int y=0; y<image.height(); ++y )
        for( int x=0; x<image.width(); ++x ){
            QRgb pixel = image.pixel( x, y );
            if( qAlpha( pixel ) && !qIsGray( pixel ) ) return QIcon( iconFile );
        }
    QPixmap pixmap = QPixmap::fromImage( image );
    QPainter painter( &pixmap );
    painter.setCompositionMode( QPainter::CompositionMode_SourceIn );
    painter.fillRect( pixmap.rect(), QColor( m_isDark ? 0xFFC9CCD3 : 0xFF3B4048 ) );
    painter.end();
    return QIcon( pixmap );
}

QPixmap ThemeManager::invertPixmap( QPixmap pixmap )
{
    QImage image = pixmap.toImage();
    image = image.convertToFormat( QImage::Format_ARGB32 );

    bool ok = true;
    for( int y=0; y<image.height(); ++y ) {
        for( int x=0; x<image.width(); ++x ) {
            QRgb pixel = image.pixel( x, y );
            if( qAlpha( pixel ) == 0) continue;
            if( !qIsGray( pixel ) ) { ok = false; break; }

            int gray = 255-qBlue( pixel );
            if( gray > 235 ) gray = 235;
            image.setPixel( x, y, qRgba(gray, gray, gray*.9, qAlpha(pixel)) );
        }
    }
    if( ok ) return QPixmap::fromImage( image ) ;
    else     return pixmap;
}
