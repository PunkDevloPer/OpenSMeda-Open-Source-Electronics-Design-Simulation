# Copyright (C) 2026 PunkDevloPer
# License: AGPL-3.0 (see copyright.txt)
#
# CMake build of the plugins, included from the top CMakeLists.txt; mirrors
# commonplugin.pri + hostbuild.pri (docs/adr/0002-cmake-plugins.md). The qmake
# build (build_plugins.sh) is kept in parallel.
#   -> <build>/plugins/bin/lib<name>.so

set( PLUGIN_OUT ${CMAKE_BINARY_DIR}/plugins/bin )

# commonplugin.pri: Qt core/xml/widgets, include src/plugins, QT_PLUGIN
function( simulide_plugin name )
    add_library( ${name} MODULE ${ARGN} )
    target_include_directories( ${name} PRIVATE ${CMAKE_SOURCE_DIR}/src/plugins )
    target_compile_definitions( ${name} PRIVATE QT_NO_DEBUG QT_PLUGIN _REENTRANT MAINMODULE_EXPORT= )
    target_compile_options( ${name} PRIVATE -Wall -Wextra )
    target_link_libraries( ${name} PRIVATE Qt5::Core Qt5::Gui Qt5::Xml Qt5::Widgets )
    set_target_properties( ${name} PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${PLUGIN_OUT} )
endfunction()

# hostbuild.pri: plugin built against the host sources, same include dirs and flags
# as the application (hostbuild.pri has no src/angel/JIT)
set( PLUGIN_HOST_INCLUDE_DIRS ${HOST_INCLUDE_DIRS} )
list( REMOVE_ITEM PLUGIN_HOST_INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/src/angel/JIT )

function( simulide_host_plugin name )
    file( GLOB_RECURSE srcs CONFIGURE_DEPENDS ${name}/src/*.cpp ${name}/src/*.h )
    qt5_add_resources( res ${ARGN} )
    simulide_plugin( ${name} ${srcs} ${res} )
    target_include_directories( ${name} PRIVATE ${PLUGIN_HOST_INCLUDE_DIRS} )
    target_compile_options( ${name} PRIVATE ${HOST_COMPILE_OPTIONS} )
endfunction()

if( WIN32 )
    # shortcut: Windows plugins need the host import library (libsimulide.a), not ported; build them with qmake.
    message( WARNING "Plugins are not ported to CMake on Windows, skipping" )
    return()
endif()

simulide_plugin( testplugin testplugin/testplugin.cpp testplugin/testplugin.h )

foreach( p avr i51 mcs65 pic z80 )
    simulide_host_plugin( ${p} ${p}/resources/${p}.qrc )
endforeach()

# QEMU plugins need the files of upstream's QEMU staging step (QEMU binary, ROMs,
# generated sources), which are not in the repository: build them only once staged.
# shortcut: checks only qemu_linux.qrc as the staging marker; a partial staging fails at build time.
foreach( p stm32 espressif )
    if( EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${p}/resources/qemu_linux.qrc )
        simulide_host_plugin( ${p} ${p}/resources/${p}.qrc ${p}/resources/qemu_linux.qrc )
    else()
        message( STATUS "Plugin ${p}: QEMU files not staged, skipping" )
    endif()
endforeach()
