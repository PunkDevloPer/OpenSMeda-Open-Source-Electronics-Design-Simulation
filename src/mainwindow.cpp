/***************************************************************************
 *   Copyright (C) 2012 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QApplication>
#include <QFileDialog>
#include <QSettings>
#include <QStandardPaths>
#include <QScreen>
#include <QGuiApplication>
#include <QMessageBox>
#include <QDockWidget>
#include <QStatusBar>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTextStream>
#include <QDebug>
#include <QStyleFactory>
#include <QProcessEnvironment>
#include <QDirIterator>

#include "mainwindow.h"
#include "netspanel.h"
#include "circuit.h"
#include "componentlist.h"
#include "editorwindow.h"
#include "circuitwidget.h"
#include "filewidget.h"
#include "installer.h"
#include "thememanager.h"
#include "infowidget.h"
#include "component.h"
#include "propdialog.h"
#include "shortcuts.h"
#include "utils.h"

MainWindow* MainWindow::m_pSelf = nullptr;

MainWindow::MainWindow()
          : QMainWindow()
{
    setWindowIcon( QIcon(":/simulide.png") );

    m_pSelf   = this;
    m_circuitW = nullptr;
    m_autoBck = 15;
    m_state = "■";
    m_revision = QString( REVNO ).remove("R").toInt();
    m_version = "SimulIDE_"+QString( APP_VERSION )+"-"+QString( REVNO );

    this->setWindowTitle( m_version );

    m_configDir.setPath( QStandardPaths::writableLocation( QStandardPaths::AppDataLocation ) );

    m_settings     = new QSettings( getConfigPath("simulide.ini"), QSettings::IniFormat, this );
    m_compSettings = new QSettings( getConfigPath("compList.ini"), QSettings::IniFormat, this );

    if( m_settings->contains( "120userPath" ) )
        m_userDir = m_settings->value("120userPath").toString();
    else m_userDir = m_settings->value("userPath").toString();

    if( m_userDir.isEmpty() || !QDir( m_userDir ).exists() )
        m_userDir = QDir::homePath();

    // Fonts --------------------------------------
    QFontDatabase::addApplicationFont(":/Ubuntu-R.ttf" );
    QFontDatabase::addApplicationFont(":/Ubuntu-B.ttf" );
    QFontDatabase::addApplicationFont(":/UbuntuMono-B.ttf" );
    QFontDatabase::addApplicationFont(":/UbuntuMono-BI.ttf" );
    QFontDatabase::addApplicationFont(":/UbuntuMono-R.ttf" );
    QFontDatabase::addApplicationFont(":/UbuntuMono-RI.ttf" );

    float scale = 1.0;
    if( m_settings->contains( "fontScale" ) )
    {
        scale = m_settings->value( "fontScale" ).toFloat();
    }else{
        QScreen* screen = QGuiApplication::primaryScreen();
        float dpiX = screen->logicalDotsPerInchX();
        scale = dpiX/96.0;
    }
    setFontScale( scale );

    QString fontName = "Ubuntu";
    if( m_settings->contains("fontName") ) fontName = m_settings->value("fontName").toString();
    setDefaultFontName( fontName );

    QFont df = qApp->font();
    df.setFamily( fontName );
    qApp->setFont( df );
    setFont( df );
    //----------------------------------------------

    QApplication::setStyle( QStyleFactory::create("Fusion") ); //applyStyle();
    m_themeManager = new ThemeManager();

    createWidgets();
    m_circuitW->newCircuit();
    readSettings();

    if( m_autoUpdt ){
        QTimer::singleShot( 5000, CircuitWidget::self()
                           , [=]()->void{ m_installer->checkForUpdates(); } );
    }

    QString backPath = getConfigPath( "backup.sim2" );
    if( QFile::exists( backPath ) )
    {
        QMessageBox msgBox;
        msgBox.setText( tr("Looks like SimulIDE crashed...")+"\n\n"
                       +tr("There is an auto-saved copy of the Circuit\n")
                       +tr("You must save it with any other name if you want to keep it")+"\n\n"
                       +tr("This file will be auto-deleted!!")+"\n");
        msgBox.setInformativeText(tr("Do you want to open the auto-saved copy of the Circuit?"));
        msgBox.setStandardButtons( QMessageBox::Open | QMessageBox::Discard );
        msgBox.setDefaultButton( QMessageBox::Open );

        if( msgBox.exec() == QMessageBox::Open ) CircuitWidget::self()->loadCirc( backPath );
        else                                     QFile::remove( backPath ); // Remove backup file
    }
}
MainWindow::~MainWindow(){ }

// Version of the saved dock layout: a layout saved by an older version is ignored
static const int kDockStateVersion = 1;

namespace {
// Expanded instrument window (oscilloscope, logic analyzer) docked in the main window
class InstrumentDock : public QDockWidget
{
    public:
        using QDockWidget::QDockWidget;
        ~InstrumentDock() override { if( widget() ) widget()->setParent( nullptr ); } // Owned by its instrument

    protected:
        void closeEvent( QCloseEvent* event ) override
        {
            if( widget() ) widget()->close(); // The instrument takes its display back to the canvas
            QDockWidget::closeEvent( event );
        }
};
}

void MainWindow::showInstrument( QWidget* widget, const QString& title )
{
    QDockWidget* dock = qobject_cast<QDockWidget*>( widget->parentWidget() );
    if( !dock )
    {
        QDockWidget* shown = nullptr;     // Stack it with the instruments already shown
        for( QDockWidget* d : findChildren<QDockWidget*>() )
            if( d->objectName().startsWith("Instrument:") && d->isVisible() ) shown = d;

        dock = new InstrumentDock( title, this );
        dock->setObjectName("Instrument:"+title );
        dock->setWidget( widget );    // The dialog becomes a plain child widget
        connect( widget, &QObject::destroyed, dock, &QObject::deleteLater );
        addDockWidget( Qt::BottomDockWidgetArea, dock );
        if( shown ) tabifyDockWidget( shown, dock );
        else resizeDocks( {dock}, {int(300*m_fontScale)}, Qt::Vertical ); // Leave room for the circuit
    }
    dock->setWindowTitle( title );
    widget->show();
    dock->show();
    dock->raise();
}

void MainWindow::hideInstrument( QWidget* widget )
{
    widget->hide();
    if( QDockWidget* dock = qobject_cast<QDockWidget*>( widget->parentWidget() ) ) dock->hide();
}

void MainWindow::hideGui()
{
    m_sideDock->hide();
    m_editorDock->hide();
    m_inspectorDock->hide();
    statusBar()->hide();
    m_circuitW->hideGui();
    Circuit::self()->setAutoBck( -1 );
}

void MainWindow::keyPressEvent( QKeyEvent* event)
{
    QString cmd = Shortcuts::match( event );
    if( cmd == "power" )
        CircuitWidget::self()->powerCircOn();
    else if( cmd == "findComp" )
    {
        m_sidepanel->setCurrentWidget( m_listWidget );
        m_searchComponent->setFocus();
        m_searchComponent->selectAll();
    }
    else
        QMainWindow::keyPressEvent( event);
}

void MainWindow::closeEvent( QCloseEvent *event )
{
    if( CircuitWidget::self()->isHiddenGui() ) return;

    if( !m_editor->close() )       { event->ignore(); return; }
    if( !m_circuitW->newCircuit()) { event->ignore(); return; }

    writeSettings();
    event->accept();
}

void MainWindow::inspectSelection( const QList<QGraphicsItem*>& items )
{
    if( !m_inspectorDock || m_inspectorDock->isHidden() ) return;

    // Only a single selected component is inspected
    if( items.size() == 1 && items.first()->type() == QGraphicsItem::UserType+1 )
        qgraphicsitem_cast<Component*>( items.first() )->slotProperties(); // Ends in showInInspector()
    else releaseInspected();
}

bool MainWindow::showInInspector( PropDialog* dialog )
{
    if( !m_inspectorDock || m_inspectorDock->isHidden() )
    {
        if( dialog == m_inspected ) releaseInspected(); // Show it as a window again
        return false;
    }
    if( dialog != m_inspected )
    {
        releaseInspected();
        m_inspected = dialog;
        m_inspectedFlags = dialog->windowFlags();
        dialog->setWindowFlags( Qt::Widget );
        static_cast<QVBoxLayout*>( m_inspectorDock->widget()->layout() )->insertWidget( 0, dialog );
    }
    m_inspectorEmpty->hide();
    dialog->show();
    dialog->adjustWidgets();
    m_inspectorDock->raise(); // In case it is tabified
    return true;
}

void MainWindow::releaseInspected() // Give the dialog back to its component as a hidden window
{
    if( m_inspected )
    {
        m_inspected->hide();
        m_inspected->setParent( CircuitWidget::self(), m_inspectedFlags );
    }
    m_inspected = nullptr;
    m_inspectorEmpty->show();
}

void MainWindow::readSettings()
{
    restoreGeometry( m_settings->value("geometry" ).toByteArray());
    restoreState(    m_settings->value("windowState" ).toByteArray(), kDockStateVersion );
    CircuitWidget::self()->splitter()->restoreState( m_settings->value("Circsplitter/geometry").toByteArray());

    m_autoBck = 15;
    if( m_settings->contains("autoBck") ) m_autoBck = m_settings->value("autoBck").toInt();
    Circuit::self()->setAutoBck( m_autoBck );

    // No network access unless the user enables it in Settings. New key: upstream saved
    // "autoUpdt"=1 on every exit, so it does not reflect a choice.
    m_autoUpdt = m_settings->value("netUpdateCheck", 0 ).toInt();

    // Dark by default. New key: upstream saved "theme" on every exit, so it is no choice.
    Theme theme = (Theme)m_settings->value("uiTheme", (int)Theme::Dark ).toInt();
    ThemeManager::self()->setTheme( theme );
}

void MainWindow::writeSettings()
{
    m_settings->setValue("netUpdateCheck", m_autoUpdt );
    m_settings->setValue("autoBck",   m_autoBck );
    m_settings->setValue("fontName",  m_fontName );
    m_settings->setValue("fontScale", m_fontScale );
    m_settings->setValue("geometry",  saveGeometry() );
    m_settings->setValue("windowState", saveState( kDockStateVersion ) );
    m_settings->setValue("Circsplitter/geometry", CircuitWidget::self()->splitter()->saveState() );
    m_settings->setValue( "uiTheme", (int)ThemeManager::self()->theme() );

    m_installer->writeSettings();
    ComponentList::self()->writeSettings();
    FileWidget::self()->writeSettings();
}

QString MainWindow::loc()
{
    if( m_lang == Chinese )    return "zh_CN";
    if( m_lang == Czech )      return "cz";
    //if( m_lang == Dutch )      return "nl";
    //if( m_lang == French )     return "fr";
    if( m_lang == German )     return "de";
    //if( m_lang == Italian )    return "it";
    //if( m_lang == Russian )    return "ru";
    if( m_lang == Spanish )    return "es";
    //if( m_lang == Portuguese ) return "pt_PT";
    if( m_lang == Pt_Brasil )  return "pt_BR";
    //if( m_lang == Slovak )     return "sk";
    //if( m_lang == Turkish )    return "tr";
    if( m_lang == Traditional_Chinese ) return "zh_TW";

    return "en";
}

void MainWindow::setLoc( QString loc )
{
    Langs lang = English;
    if     ( loc == "zh_CN" ) lang = Chinese;
    else if( loc == "zh_TW" ) lang = Traditional_Chinese;
    else if( loc == "cz" )    lang = Czech;
    //else if( loc == "nl" )    lang = Dutch;
    //else if( loc == "fr" )    lang = French;
    else if( loc == "de" )    lang = German;
    //else if( loc == "it" )    lang = Italian;
    //else if( loc == "ru" )    lang = Russian;
    else if( loc == "es" )    lang = Spanish;
    //else if( loc == "pt_PT" ) lang = Portuguese;
    else if( loc == "pt_BR" ) lang = Pt_Brasil;
    //else if( loc == "sk" )    lang = Slovak;
    //else if( loc == "tr" )    lang = Turkish;

    m_lang = lang;
}

void MainWindow::setLang( Langs lang ) // From appDialog
{
    m_lang = lang;

    QString langF = ":/simulide_"+loc()+".qm";
    if( !QFileInfo::exists( langF) ) m_lang = English;
    settings()->setValue( "language", loc() );
}

void MainWindow::setDefaultFontName( const QString& fontName )
{
    m_fontName = fontName;
}

void MainWindow::setFile( QString file )
{
    m_file = file;
    setWindowTitle( m_state+" "+m_version+" - "+file );
}

void MainWindow::setState( QString state )
{
    m_state = state;
    QString changed = windowTitle().endsWith("*") ? "*" : "";
    setWindowTitle( state+" "+m_version+" - "+m_file+changed );
}

void MainWindow::createWidgets()
{
    m_sidepanel = new QTabWidget( this );
    m_sidepanel->setTabPosition( QTabWidget::North );
    m_sidepanel->setIconSize( QSize( 20*m_fontScale, 20*m_fontScale ) );
    //QString fontSize = QString::number( int(11*m_fontScale) );
    //m_sidepanel->tabBar()->setStyleSheet("QTabBar { font-size:"+fontSize+"px; }");

    m_listWidget = new QWidget( this );
    QVBoxLayout* listLayout = new QVBoxLayout( m_listWidget );
    listLayout->setSpacing( 6 );
    listLayout->setContentsMargins(0, 2, 0, 0);

    QHBoxLayout* searchLayout = new QHBoxLayout();
    searchLayout->setSpacing(1);

    m_searchComponent = new QLineEdit( this );
    QFont font = m_searchComponent->font();
    font.setPixelSize( 12*m_fontScale );
    m_searchComponent->setFont( font );
    m_searchComponent->setFixedHeight( 24*m_fontScale );
    m_searchComponent->setPlaceholderText( " "+tr("Search Components"));
    searchLayout->addWidget( m_searchComponent );
    connect( m_searchComponent, SIGNAL( editingFinished() ),
             this,              SLOT(   searchChanged() ) );
    connect( m_searchComponent, &QLineEdit::returnPressed, // Keyboard: Enter goes on to the results
             this, [this](){ searchChanged(); m_components->focusFirstMatch(); } );

    m_clearButton = new QPushButton( this );
    m_clearButton->setFixedSize( 24*m_fontScale, 24*m_fontScale );
    m_clearButton->setIcon( QIcon(":/remove.svg") );
    m_clearButton->setToolTip( tr("Clear search"));

    searchLayout->addWidget( m_clearButton );
    connect( m_clearButton, SIGNAL( clicked() ),
             this,          SLOT(   clearSearch()) );

    listLayout->addLayout( searchLayout );

    m_installer = new Installer( this );
    m_fileTree  = new FileWidget( this );
    m_circuitW  = new CircuitWidget( this );

    m_components = new ComponentList( m_sidepanel );
    listLayout->addWidget( m_components );

    m_sidepanel->addTab( m_listWidget, QIcon(":/ic2.png")    , "" );
    m_sidepanel->addTab( m_installer , QIcon(":/complib.svg"), "" );
    m_sidepanel->addTab( m_fileTree  , QIcon(":/files.svg")  , "" );

    m_sidepanel->setTabToolTip( 0, tr("Components") );
    m_sidepanel->setTabToolTip( 1, tr("Libraries") );
    m_sidepanel->setTabToolTip( 2, tr("Files") );

    // Circuit in the center; side panel and editor in docks the user can move, float,
    // close and reopen from the "Panels" toolbar menu. objectNames key the saved layout.
    setCentralWidget( m_circuitW );

    m_sideDock = new QDockWidget( tr("Components"), this );
    m_sideDock->setObjectName("ComponentsDock");
    m_sideDock->setWidget( m_sidepanel );
    m_sidepanel->setMinimumWidth( 200*m_fontScale ); // Readable component names
    addDockWidget( Qt::LeftDockWidgetArea, m_sideDock );

    m_editor = new EditorWindow( this );
    m_editorDock = new QDockWidget( tr("Editor"), this );
    m_editorDock->setObjectName("EditorDock");
    m_editorDock->setWidget( m_editor );
    addDockWidget( Qt::RightDockWidgetArea, m_editorDock );

    // Properties of the selected component, below the components panel
    QWidget* inspector = new QWidget( this );
    QVBoxLayout* inspectorLayout = new QVBoxLayout( inspector );
    m_inspectorEmpty = new QLabel( tr("No component selected"), inspector );
    m_inspectorEmpty->setAlignment( Qt::AlignCenter );
    m_inspectorEmpty->setEnabled( false );
    inspectorLayout->addWidget( m_inspectorEmpty );
    inspectorLayout->addStretch();

    m_inspectorDock = new QDockWidget( tr("Properties"), this );
    m_inspectorDock->setObjectName("PropertiesDock");
    m_inspectorDock->setWidget( inspector );
    addDockWidget( Qt::LeftDockWidgetArea, m_inspectorDock );
    splitDockWidget( m_sideDock, m_inspectorDock, Qt::Vertical );

    resizeDocks( {m_sideDock, m_editorDock}, {int(250*m_fontScale), int(500*m_fontScale)}, Qt::Horizontal );
    resizeDocks( {m_sideDock, m_inspectorDock}, {600, 400}, Qt::Vertical );

    connect( m_inspectorDock->toggleViewAction(), &QAction::toggled, this, [this]( bool shown ){
        if( shown && Circuit::self() ) inspectSelection( Circuit::self()->selectedItems() );
        else        releaseInspected();
    });
    // Nets of the circuit, tabbed with the components (selecting from it shows the properties
    // below without covering it); hidden until asked for
    QDockWidget* netsDock = new QDockWidget( tr("Nets"), this );
    netsDock->setObjectName("NetsDock");
    netsDock->setWidget( new NetsPanel( netsDock ) );
    addDockWidget( Qt::LeftDockWidgetArea, netsDock );
    tabifyDockWidget( m_sideDock, netsDock );
    m_sideDock->raise();
    netsDock->hide();

    m_circuitW->addPanelMenu( {m_sideDock->toggleViewAction(), m_inspectorDock->toggleViewAction(),
                               netsDock->toggleViewAction(), m_editorDock->toggleViewAction()} );

    statusBar()->setSizeGripEnabled( false );
    statusBar()->addWidget( m_circuitW->msgLabel() );
    statusBar()->addWidget( InfoWidget::self()->statusTime() );
    statusBar()->addWidget( InfoWidget::self()->statusSpeed() );

    this->showMaximized();
}

void MainWindow::updateIcons()
{
    m_clearButton->setIcon( ThemeManager::self()->icon(":/remove.svg") );
    m_sidepanel->setTabIcon( 0, ThemeManager::self()->icon(":/ic2.png") );
    m_sidepanel->setTabIcon( 1, ThemeManager::self()->icon(":/complib.svg") );
    m_sidepanel->setTabIcon( 2, ThemeManager::self()->icon(":/files.svg") );
}

void MainWindow::clearSearch()
{
    m_searchComponent->clear();
    searchChanged();
}

void MainWindow::searchChanged()
{
    QString filter = m_searchComponent->text();
    m_components->search( filter );
}

QString MainWindow::getHelp( QString name, bool save )
{
    if( save && m_help.contains( name ) ) return m_help.value( name );

    QString help = tr("No help available");
    QString locale = loc();
    QString localeFolder = "";

    if( loc() != "en" ) {
        locale.prepend("_");
        localeFolder = locale + "/";
    }
    else locale = "";

    name = name.toLower().replace( " ", "" );

    QString                dfPath = getFilePath( name+locale, m_userDir+"help" );
    if( dfPath.isEmpty() ) dfPath = getFilePath( name+locale, m_configDir.absoluteFilePath("help") );
    if( dfPath.isEmpty() ) dfPath = getFilePath( name+locale, ":/help" );
    if( dfPath.isEmpty() ) dfPath = getFilePath( name, m_userDir+"help" );
    if( dfPath.isEmpty() ) dfPath = getFilePath( name, m_configDir.absoluteFilePath("help") );
    if( dfPath.isEmpty() ) dfPath = getFilePath( name, ":/help" );
    if( dfPath.isEmpty() ) return help;

    if( QFileInfo::exists( dfPath ) )
    {
        help.clear();
        QStringList lines = fileToStringList( dfPath, "MainWindow::getHelp" );
        for( QString line : lines )
        {
            if( line.startsWith("#include") )
            {
                QString file = line.remove("#include ");
                line = getHelp( file );
                help.append( line );
            }
            else help.append( line+"\n" );
        }
    }
    if( save ) m_help[name] = help;
    return help;
}

QString MainWindow::getFilePath( QString filename, QString directory )
{
    QDirIterator it( directory, QDirIterator::Subdirectories );
    while( it.hasNext() ) {
        it.next();
        QFileInfo fileInfo( it.filePath() );
        if( fileInfo.isFile() && fileInfo.baseName() == filename )
            return it.filePath();
    }
    return "";
}

void MainWindow::getUserPath()
{
    QString path = getDirDialog( tr("Select User data directory"), m_userDir );

    setUserPath( path );
}

void MainWindow::setUserPath( QString path )
{
    if( !QFileInfo::exists( path ) ) return;
    m_settings->setValue("120userPath", path);
    m_userDir = path;
}

QString MainWindow::getConfigPath( QString file )
{
    return m_configDir.absoluteFilePath( file );
}

QString MainWindow::getUserFilePath( QString file )
{
    if( m_userDir.isEmpty() ) return "";
    return QDir( m_userDir ).absoluteFilePath( file );
}

QString MainWindow::getDataFilePath( QString file )
{
    QString path = getUserFilePath( file );           // File in user data folder

    if( path.isEmpty() || !QFileInfo::exists( path ) )
        path = getConfigPath("data/"+file );          // File in Config data folder

    if( path.isEmpty() || !QFileInfo::exists( path ) )
        path = ":/"+file;                             // File in SimulIDE resources

    if( path.isEmpty() || !QFileInfo::exists( path ) ) return "";

    return path;
}

QString MainWindow::getCircFilePath( QString file )
{
    if( !Circuit::self() ) return "";

    QString circPath = Circuit::self()->getFilePath();
    if( circPath.isEmpty() ) return "";

    QDir circuitDir = QFileInfo( circPath ).absoluteDir();
    QString path = circuitDir.absoluteFilePath( file );    // Search in Circuit folder
    if( !QFileInfo::exists( path ) )
        path = circuitDir.absoluteFilePath("data/"+file ); // Search in Circuit/data folder

    if( !QFileInfo::exists( path ) ) return "";

    return path;
}

QSettings* MainWindow::settings() { return m_settings; }

QSettings* MainWindow::compSettings() { return m_compSettings; }

#include "moc_mainwindow.cpp"
