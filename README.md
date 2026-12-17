<p align="center"><img src="resources/icons/vulkon_logo.png" alt="Vulkon" width="320"></p>

# Vulkon

### Open Source Electronics Design & Simulation

[![Licencia](https://img.shields.io/badge/Licencia-AGPL_v3-blue.svg)](https://www.gnu.org/licenses/agpl-3.0)
![Linux](https://img.shields.io/badge/Plataforma-Linux-FCC624?logo=linux&logoColor=black)
![C++](https://img.shields.io/badge/Lenguaje-C%2B%2B-00599C?logo=cplusplus)
![Qt](https://img.shields.io/badge/Framework-Qt-41CD52?logo=qt&logoColor=white)
![Estado](https://img.shields.io/badge/Estado-En_desarrollo-orange)

## Acerca del proyecto

**Vulkon** (antes OpenSMeda) es una plataforma libre y de código abierto
para el diseño electrónico y la simulación de circuitos,
orientada al rendimiento, la extensibilidad y la facilidad de uso.

Nace como un fork de SimulIDE con el objetivo de evolucionar
hacia un entorno moderno de ingeniería electrónica que integre
simulación de circuitos en tiempo real, desarrollo de sistemas
embebidos, instrumentación virtual y automatización del
diseño electrónico (EDA).

Nuestro objetivo es construir un laboratorio electrónico
virtual, potente y nativo para Linux, destinado a ingenieros,
desarrolladores, estudiantes y aficionados a la electrónica.

## Filosofía del proyecto

- Software libre y de código abierto.
- Linux como plataforma principal.
- Alto rendimiento y bajo consumo de recursos.
- Interfaz moderna, intuitiva y personalizable.
- Simulación precisa y reproducible.
- Arquitectura modular y extensible.
- Desarrollo impulsado por la comunidad.
- Sin servicios obligatorios en la nube.
- Sin suscripciones propietarias.
- Independencia tecnológica.

## Características actuales

Funcionalidades heredadas de SimulIDE:

- Simulación de circuitos analógicos y digitales en tiempo real.
- Editor interactivo de esquemáticos.
- Bibliotecas de componentes electrónicos.
- Simulación de PIC, AVR y Arduino.
- Depuración de firmware.
- Osciloscopio virtual.
- Analizador lógico.
- Monitor de puerto serie.
- Componentes personalizados.
- Creación de subcircuitos.
- Editor de código integrado.
- Puntos de interrupción e inspección de registros.

## Hoja de ruta

### Fase 1 — Fundamentos

- [ ] Auditar la arquitectura original de SimulIDE.
- [ ] Establecer una compilación reproducible en Linux.
- [x] Implementar la identidad visual de Vulkon (logo e icono).
- [ ] Documentar el motor de simulación.
- [ ] Establecer pruebas automatizadas.
- [ ] Mejorar la organización del código.
- [ ] Preparar una arquitectura modular.

### Fase 2 — Modernización de la interfaz

- [ ] Migración a Qt 6.
- [ ] Implementación de un sistema de diseño propio.
- [ ] Temas oscuro y claro.
- [ ] Iconografía vectorial SVG.
- [ ] Paneles acoplables y personalizables.
- [ ] Modernización del editor de esquemáticos.
- [ ] Buscador avanzado de componentes.
- [ ] Gestión de múltiples proyectos mediante pestañas.
- [ ] Modernización de instrumentos virtuales.
- [ ] Soporte para pantallas de alta resolución.
- [ ] Soporte para múltiples monitores.

### Fase 3 — Motor de simulación

- [ ] Desacoplar el motor de la interfaz gráfica.
- [ ] Mejorar la precisión y estabilidad numérica.
- [ ] Simulación sin interfaz gráfica (headless).
- [ ] Evaluar la integración con ngspice.
- [ ] Evaluar Rust para la evolución futura del núcleo.
- [ ] Mejorar la simulación de señales mixtas.
- [ ] Optimizar el rendimiento y consumo de memoria.
- [ ] Implementar pruebas comparativas de simulación.
- [ ] Mejorar el sistema de gestión de eventos.

### Fase 4 — Bibliotecas de componentes

- [ ] Sistema extensible de componentes electrónicos.
- [ ] Gestor integrado de bibliotecas.
- [ ] Importación de modelos SPICE.
- [ ] Repositorios comunitarios de componentes.
- [ ] Editor de componentes personalizados.
- [ ] SDK para desarrolladores.
- [ ] Gestión de versiones de bibliotecas.
- [ ] Validación automática de modelos eléctricos.
- [ ] Compatibilidad con símbolos y huellas de KiCad.
- [ ] Documentación técnica de componentes.

### Fase 5 — Sistemas embebidos

- [ ] Ampliar el soporte de microcontroladores existentes.
- [ ] Evaluar la simulación de ESP32.
- [ ] Evaluar la simulación de ESP32-S3.
- [ ] Evaluar la simulación de STM32.
- [ ] Mejorar la simulación de UART, SPI e I2C.
- [ ] Ampliar las bibliotecas de sensores y periféricos.
- [ ] Mejorar las herramientas de depuración.
- [ ] Integración con herramientas externas de desarrollo.

### Fase 6 — Instrumentación virtual

- [ ] Osciloscopio avanzado multicanal.
- [ ] Analizador lógico avanzado.
- [ ] Generador de funciones.
- [ ] Multímetro digital.
- [ ] Analizador de espectro.
- [ ] Fuentes de alimentación configurables.
- [ ] Exportación de mediciones.
- [ ] Captura y almacenamiento de señales.
- [ ] Evaluar la integración con instrumentos físicos.

### Fase 7 — Automatización e integración

- [ ] API de automatización.
- [ ] API para Python.
- [ ] Interfaz de línea de comandos (CLI).
- [ ] Servidor Model Context Protocol (MCP).
- [ ] Integración con agentes de inteligencia artificial.
- [ ] Generación automatizada de circuitos.
- [ ] Pruebas automatizadas de diseños electrónicos.
- [ ] Integración con KiCad.
- [ ] Evaluar herramientas propias de diseño PCB.

### Fase 8 — Distribución

- [ ] Paquetes DEB.
- [ ] AppImage.
- [ ] Flatpak.
- [ ] Integración continua (CI/CD).
- [ ] Compilaciones automatizadas.
- [ ] Documentación para usuarios y desarrolladores.
- [ ] Evaluar compatibilidad con Windows y otras plataformas.

## Tecnologías

| Componente | Tecnología |
|---|---|
| Lenguaje principal | C++ |
| Interfaz gráfica | Qt |
| Framework gráfico objetivo | Qt 6 |
| Motor de simulación actual | SimulIDE |
| Backend SPICE previsto | ngspice |
| Evolución potencial del núcleo | Rust |
| Automatización | Python |
| Integración con IA | MCP |
| Sistema de compilación | qmake / futuro CMake |
| Plataforma principal | Linux |
| Licencia | GNU AGPL-3.0 |

## Compilación desde el código fuente

### Dependencias

Actualmente, Vulkon conserva las dependencias originales
de SimulIDE hasta completar y validar la migración a Qt 6.

- Compilador C++.
- Make.
- Qt 5 Core.
- Qt 5 GUI.
- Qt 5 XML.
- Qt 5 Widgets.
- Qt 5 Concurrent.
- Qt 5 SVG.
- Qt 5 Multimedia.
- Qt 5 Serial Port.
- qmake.

### Instalación de dependencias en Debian

```bash
sudo apt update

sudo apt install \
    build-essential \
    git \
    qtbase5-dev \
    qt5-qmake \
    libqt5svg5-dev \
    qtmultimedia5-dev \
    libqt5serialport5-dev
```

### Clonar el repositorio

```bash
git clone https://github.com/PunkDevloPer/OpenSMeda-Open-Source-Electronics-Design-Simulation.git

cd OpenSMeda-Open-Source-Electronics-Design-Simulation
```

### Compilar

```bash
cd build_XX
qmake
make -j$(nproc)
```

Los archivos compilados estarán disponibles en:

```text
build_XX/executables/
```

Durante las primeras etapas del desarrollo, algunos
directorios y ejecutables podrán conservar los nombres
originales de SimulIDE.

## Contribuciones

¡Todas las contribuciones son bienvenidas!

Puedes colaborar en las siguientes áreas:

- Desarrollo en C++ y Qt.
- Investigación de motores de simulación.
- Desarrollo de componentes electrónicos.
- Programación de sistemas embebidos.
- Diseño de interfaces gráficas.
- Documentación técnica.
- Traducciones.
- Optimización del rendimiento.
- Pruebas automatizadas.
- Reporte y corrección de errores.

Los desarrolladores y agentes de inteligencia artificial
deberán seguir las directrices establecidas en `AGENTS.md`,
cuando esté disponible.

## Estado del proyecto

Vulkon se encuentra actualmente en una etapa temprana
de desarrollo.

Las características actuales proceden de SimulIDE.
Las funcionalidades descritas en la hoja de ruta representan
objetivos futuros y no necesariamente funciones implementadas.

La estabilidad, la precisión y la mantenibilidad tienen
prioridad sobre la cantidad de funcionalidades.

## Créditos y reconocimientos

Vulkon es un fork independiente de
[SimulIDE](https://github.com/Arcachofo/SimulIDE-dev),
desarrollado originalmente por Santiago González Rodríguez.

Se conservan el historial original del proyecto, los avisos
de copyright, las licencias y los créditos de sus colaboradores.

- [Repositorio original de SimulIDE](https://github.com/Arcachofo/SimulIDE-dev)
- [Sitio web oficial de SimulIDE](https://simulide.com/)
- [Modificaciones de Vulkon](MODIFICATIONS.md)

Vulkon es un proyecto independiente y no está afiliado
oficialmente con el equipo original de SimulIDE.

## Licencia

Vulkon es software libre distribuido bajo los términos
de la licencia GNU Affero General Public License v3.0
(AGPL-3.0), respetando las licencias y avisos del código
original y de sus dependencias.

Consulta el archivo [COPYING](COPYING) para obtener
el texto completo de la licencia.

---

**Vulkon — Open Source Electronics Design & Simulation**

Desarrollado para la comunidad, por la comunidad.
