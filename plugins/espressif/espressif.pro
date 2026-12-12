include( ../commonplugin.pri )
include( ../hostbuild.pri )

TARGET = espressif

QT += gui widgets

INCLUDEPATH += $$PWD/src \
               $$PWD/src/esp32 \
               $$PWD/src/esp32c3 \
               $$PWD/src/esp32s3 \
               $$PWD/src/esp8266

SOURCES = $$files( src/*.cpp, true )
HEADERS = $$files( src/*.h, true )

RESOURCES += resources/espressif.qrc

# The embedded QEMU binaries are platform-specific (selected by alias in the .qrc files)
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
