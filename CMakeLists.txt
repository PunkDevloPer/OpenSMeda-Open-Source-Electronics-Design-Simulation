# Copyright (C) 2026 PunkDevloPer
# License: AGPL-3.0 (see copyright.txt)
#
# CMake build of the main application, kept in parallel with the qmake build
# (build_XX/SimulIDE_Build.pro + SimulIDE.pri) until parity is proven. See
# docs/adr/0001-cmake-build.md. Plugins: plugins/CMakeLists.txt (ADR 0002).
#
#   cmake -S . -B build_cmake -G Ninja
#   cmake --build build_cmake
#   -> build_cmake/executables/SimulIDE_2.1.0-RC1/simulide

cmake_minimum_required( VERSION 3.16 )
project( SimulIDE VERSION 2.1.0 LANGUAGES C CXX )
set( SIMULIDE_RELEASE "RC1" )
set( TARGET_NAME "SimulIDE_${PROJECT_VERSION}-${SIMULIDE_RELEASE}" )

if( NOT CMAKE_BUILD_TYPE )
    set( CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE )
endif()

# Qt 6 (default) or Qt 5, as the qmake build: cmake -DSIMULIDE_QT_MAJOR=5 (docs/adr/0003-qt6.md).
# Cached: an existing build folder keeps the version it was configured with.
set( SIMULIDE_QT_MAJOR 6 CACHE STRING "Qt major version: 5 or 6" )
set_property( CACHE SIMULIDE_QT_MAJOR PROPERTY STRINGS 5 6 )

# Qt 5: same language mode as qmake (CONFIG += c++11 -> -std=gnu++11). Qt 6 needs C++17.
if( SIMULIDE_QT_MAJOR EQUAL 6 )
    set( CMAKE_CXX_STANDARD 17 )
else()
    set( CMAKE_CXX_STANDARD 11 )
endif()
set( CMAKE_CXX_STANDARD_REQUIRED ON )
set( CMAKE_CXX_EXTENSIONS ON )
# No CMAKE_POSITION_INDEPENDENT_CODE: it adds -fPIE; qmake builds with Qt's -fPIC only

# qmake passes "-Ofast -O2": the last -O wins, so the effective level is -O2 without
# fast-math (docs/BASELINE.md). Use exactly that; no -DNDEBUG, as qmake release.
set( CMAKE_CXX_FLAGS_RELEASE "-O2" )
set( CMAKE_C_FLAGS_RELEASE   "-O2" )
set( CMAKE_CXX_FLAGS_DEBUG   "-O0 -g -D_GLIBCXX_ASSERTIONS" )

set( CMAKE_AUTOMOC ON )
set( CMAKE_AUTOUIC ON )

find_package( Qt${SIMULIDE_QT_MAJOR} REQUIRED COMPONENTS
              Core Gui Widgets Svg Xml Concurrent SerialPort Multimedia Network )
find_package( ZLIB REQUIRED )

file( GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS
      src/*.cpp src/*.h src/*.ui )

# Translations: lrelease writes the .qm files into resources/qm, where
# src/application.qrc expects them (same as qmake's runLrelease step).
# Debian ships no Qt5LinguistTools CMake package, so call lrelease directly.
find_program( LRELEASE NAMES lrelease lrelease-qt${SIMULIDE_QT_MAJOR}
              HINTS /usr/lib/qt${SIMULIDE_QT_MAJOR}/bin NO_DEFAULT_PATH )
find_program( LRELEASE NAMES lrelease lrelease-qt${SIMULIDE_QT_MAJOR} REQUIRED )
file( GLOB TS_FILES CONFIGURE_DEPENDS
      resources/translations/*.ts resources/translations/qt/*.ts )
set( QM_FILES )
foreach( ts ${TS_FILES} )
    get_filename_component( name ${ts} NAME_WE )
    set( qm ${CMAKE_SOURCE_DIR}/resources/qm/${name}.qm )
    add_custom_command( OUTPUT ${qm}
                        COMMAND ${LRELEASE} -silent ${ts} -qm ${qm}
                        DEPENDS ${ts} VERBATIM )
    list( APPEND QM_FILES ${qm} )
endforeach()

# Not AUTORCC: qt_add_resources makes rcc depend on the files listed in the .qrc,
# so the .qm files above are generated first.
qt_add_resources( APP_RESOURCES src/application.qrc )

add_executable( simulide ${APP_SOURCES} ${APP_RESOURCES} ${QM_FILES} )

if( CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64" )
    enable_language( ASM )
    target_sources( simulide PRIVATE src/angel/src/as_callfunc_arm64_gcc.S )
endif()

# Host include dirs, also used by the plugins built against the host sources
set( HOST_INCLUDE_DIRS
    src
    src/components
    src/components/active
    src/components/connectors
    src/components/graphical
    src/components/logic
    src/components/meters
    src/components/micro
    src/components/other
    src/components/other/truthtable
    src/components/outputs
    src/components/outputs/displays
    src/components/outputs/leds
    src/components/outputs/motors
    src/components/passive
    src/components/passive/reactive
    src/components/passive/resistors
    src/components/passive/resist_sensors
    src/components/sources
    src/components/subcircuits
    src/components/switches
    src/gui
    src/plugins
    src/gui/appdialogs
    src/gui/circuitwidget
    src/gui/componentlist
    src/gui/dataplotwidget
    src/gui/editorwidget
    src/gui/editorwidget/debuggers
    src/gui/editorwidget/dialogs
    src/gui/filebrowser
    src/gui/memory
    src/gui/properties
    src/gui/serial
    src/gui/testing
    src/interop
    src/simulator
    src/simulator/elements
    src/simulator/elements/active
    src/simulator/elements/outputs
    src/simulator/elements/passive
    src/microsim
    src/microsim/cores
    src/microsim/cores/scripted
    src/microsim/cores/qemu
    src/microsim/modules
    src/microsim/modules/memory
    src/microsim/modules/usart
    src/microsim/modules/onewire
    src/microsim/modules/twi
    src/microsim/modules/tcp
    src/microsim/modules/spi
    src/microsim/modules/script
    src/angel/include
    src/angel/JIT
    src/angel/src )
list( TRANSFORM HOST_INCLUDE_DIRS PREPEND ${CMAKE_SOURCE_DIR}/ )
target_include_directories( simulide PRIVATE ${HOST_INCLUDE_DIRS} )

# Same build stamps as qmake (they make builds non-reproducible, kept for parity)
string( TIMESTAMP REV_NO "%y%m%d" )
string( TIMESTAMP BUILD_DATE "%d-%m-%y" )
target_compile_definitions( simulide PRIVATE
    REVNO="${REV_NO}"
    APP_VERSION="${PROJECT_VERSION}-${SIMULIDE_RELEASE}"
    BUILDDATE="${BUILD_DATE}"
    QT_NO_DEBUG
    _REENTRANT )

set( HOST_COMPILE_OPTIONS
    -Wall -Wextra
    -Wno-unused-parameter
    -Wno-implicit-fallthrough
    -fno-strict-aliasing      # AngelScript
    -Wno-cast-function-type   # AngelScript
    -Wno-deprecated-copy      # AngelScript
    -Wno-invalid-offsetof )   # AngelScript
target_compile_options( simulide PRIVATE ${HOST_COMPILE_OPTIONS} )

target_link_libraries( simulide PRIVATE
    Qt::Core Qt::Gui Qt::Widgets Qt::Svg Qt::Xml Qt::Concurrent
    Qt::SerialPort Qt::Multimedia Qt::Network ZLIB::ZLIB )

if( WIN32 )
    # shortcut: Windows icon and the plugin import library (libsimulide.a) of the qmake build are not ported yet.
    target_compile_definitions( simulide PRIVATE "MAINMODULE_EXPORT=__declspec(dllexport)" )
    target_link_libraries( simulide PRIVATE wsock32 )
else()
    target_compile_definitions( simulide PRIVATE MAINMODULE_EXPORT= )
    set_target_properties( simulide PROPERTIES ENABLE_EXPORTS ON ) # Plugins resolve host symbols
endif()

set_target_properties( simulide PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/executables/${TARGET_NAME} )

option( SIMULIDE_BUILD_PLUGINS "Build the MCU plugins" ON )
if( SIMULIDE_BUILD_PLUGINS )
    add_subdirectory( plugins )
endif()

# PCB domain code is independent from Qt and can be tested headlessly.
add_library( pcb_connectivity STATIC pcb/connectivity.cpp )
target_include_directories( pcb_connectivity PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/pcb )
target_link_libraries( simulide PRIVATE pcb_connectivity )
include( CTest )
if( BUILD_TESTING )
    add_executable( pcb_connectivity_test tests/pcb/connectivity_test.cpp )
    target_link_libraries( pcb_connectivity_test PRIVATE pcb_connectivity )
    add_test( NAME pcb_connectivity COMMAND pcb_connectivity_test )
endif()

# Strict, read-only .sim2 connectivity adapter. The PCB core stays Qt-free.
add_library( pcb_sim2_netlist STATIC pcb/sim2_netlist.cpp )
target_link_libraries( pcb_sim2_netlist PUBLIC pcb_connectivity Qt::Core )
add_executable( pcb-netlist pcb/netlist_cli.cpp )
target_link_libraries( pcb-netlist PRIVATE pcb_sim2_netlist )
if( BUILD_TESTING )
    add_executable( pcb_sim2_netlist_test tests/pcb/sim2_netlist_test.cpp )
    target_link_libraries( pcb_sim2_netlist_test PRIVATE pcb_sim2_netlist )
    add_test( NAME pcb_sim2_netlist COMMAND pcb_sim2_netlist_test )
endif()
if( BUILD_TESTING )
    add_test( NAME pcb_netlist_cli COMMAND pcb-netlist ${CMAKE_SOURCE_DIR}/tests/pcb/circuits/resistor_junction.sim2 )
    set_tests_properties( pcb_netlist_cli PROPERTIES PASS_REGULAR_EXPRESSION "opensmeda-netlist-v1" )
    add_test( NAME pcb_netlist_reject_unsupported COMMAND pcb-netlist ${CMAKE_SOURCE_DIR}/tests/circuits/analog/divider_5V_2x1k.sim2 )
    set_tests_properties( pcb_netlist_reject_unsupported PROPERTIES WILL_FAIL TRUE )
endif()

# Initial conservative PCB geometry and single-layer grid router, no Qt dependency.
add_library( pcb_geometry STATIC pcb/geometry.cpp pcb/grid_router.cpp )
target_include_directories( pcb_geometry PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/pcb )
target_link_libraries( simulide PRIVATE pcb_geometry )
if( BUILD_TESTING )
    add_executable( pcb_geometry_router_test tests/pcb/geometry_router_test.cpp )
    target_link_libraries( pcb_geometry_router_test PRIVATE pcb_geometry )
    add_test( NAME pcb_geometry_router COMMAND pcb_geometry_router_test )
endif()
