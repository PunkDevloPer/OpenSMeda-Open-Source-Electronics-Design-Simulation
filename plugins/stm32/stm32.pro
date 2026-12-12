include( ../commonplugin.pri )
include( ../hostbuild.pri )

TARGET = stm32

QT += gui widgets

SOURCES = $$files( src/*.cpp, true )
HEADERS = $$files( src/*.h, true )

RESOURCES += resources/stm32.qrc

# The embedded QEMU binary is platform-specific (selected by alias in the .qrc files)
# Those .qrc files are generated when QEMU is staged and are not in the repository: a
# missing one made qmake regenerate the Makefile forever. Without it the plugin builds,
# but has no embedded QEMU and reports it at run time.
win32: QEMU_QRC = resources/qemu_win.qrc
else:  QEMU_QRC = resources/qemu_linux.qrc
exists( $$PWD/$$QEMU_QRC ) {
    RESOURCES += $$QEMU_QRC
} else {
    message( "$$TARGET: $$QEMU_QRC not found, building without embedded QEMU" )
}
