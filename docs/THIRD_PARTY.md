# Inventario de terceros y licencias (F0, preliminar)

Commit auditado: `582f3159090757c2ab9b10365dd6ac5738570b4b`.
Estado: **inventario inicial**; cada fila marcada "pendiente" debe verificarse antes de
redistribuir binarios.

| Componente | Ruta | Licencia declarada | Estado |
|---|---|---|---|
| SimulIDE (Santiago González) | todo `src/`, `plugins/` salvo lo indicado | AGPL-3.0 (607 cabeceras `License: AGPL-3.0`; `COPYING` = AGPLv3; `copyright.txt` cita "GPL y AGPL v3 o posterior") | Verificar redacción exacta "v3 only" vs "or later" con upstream |
| Ficheros GPL-3.0 | `components/micro/ky023.*`, `gui/joystickwidget.*`, `passive/resist_sensors/rtd.*`, `strain.*` | GPL-3.0 (cabecera) | Compatible al combinar con AGPL-3.0 (sección 13); conservar avisos |
| Contribuciones de otros autores (Coethium, Jarda Vrana, "SimulIDE") | `plugins/*/src` | según cabecera | Pendiente revisar fichero a fichero |
| AngelScript 2.x (Andreas Jonsson) | `src/angel/` | zlib | Conservar aviso; marcar como modificado si se cambia |
| Núcleo AVR derivado de simavr (Michel Pollet) | `plugins/avr/src/avrcore.*` | simavr es GPL-3.0 | Pendiente confirmar cabecera completa |
| Fuentes Ubuntu / Ubuntu Mono | `resources/fonts/*.ttf` | Ubuntu Font Licence 1.0 (conocida; **no hay fichero de licencia en el repo**) | Añadir texto de licencia antes de redistribuir |
| Firmware ESP8266 `factory_WROOM-02.bin` | `plugins/espressif/resources/ESP/esp8266/Esp01/` | **desconocida** (binario de Espressif) | Bloqueante para redistribución hasta aclarar |
| Imágenes de placas embebidas en `.sim2` (`BckGndData`) | `plugins/*/resources` | desconocida | Pendiente |
| Binarios QEMU (STM32/ESP) | referenciados por `qemu_linux.qrc` (no presente) | QEMU es GPL-2.0 | No incluidos; si se empaquetan, ofrecer fuente correspondiente |
| Qt 5.15 (sistema) | dependencia dinámica | LGPL-3.0 / GPL | Enlace dinámico desde paquetes Debian |
| zlib (sistema) | `-lz` | zlib | — |
| Logo e icono de Vulkon (propietario del proyecto) | `resources/icons/vulkon.{png,ico,icns}`, `resources/icons/vulkon_logo.png` | CC BY-SA 4.0 (decisión del propietario, 2026-12-17) | Aportado por el propietario como imagen raster de 1254 px, sin vector; el icono es un recorte del emblema sin el texto |
| Tabler Icons 3.58.0 (Paweł Kuna), 51 iconos + 5 variantes de color | `resources/icons/tabler/` | MIT (`resources/icons/tabler/LICENSE`) | Verificada en el paquete npm; procedencia y cambios en `resources/icons/tabler/README.md` |
