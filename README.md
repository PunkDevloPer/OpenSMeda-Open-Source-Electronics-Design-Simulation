# OpenSMeda

### Open Source Electronics Design & Simulation

[![License: AGPL v3](https://img.shields.io/badge/License-AGPL_v3-blue.svg)](https://www.gnu.org/licenses/agpl-3.0)
![Platform](https://img.shields.io/badge/Platform-Linux-FCC624?logo=linux&logoColor=black)
![Language](https://img.shields.io/badge/Language-C%2B%2B-00599C?logo=cplusplus)
![Framework](https://img.shields.io/badge/Framework-Qt-41CD52?logo=qt&logoColor=white)
![Status](https://img.shields.io/badge/Status-Early_Development-orange)

## Overview

**OpenSMeda** is a free and open-source electronics design
and simulation environment focused on performance,
extensibility and accessibility.

Based on the SimulIDE project, OpenSMeda aims to evolve
into a modern electronics engineering platform combining
real-time circuit simulation, embedded systems development,
virtual instrumentation and electronic design automation.

Our goal is to provide a powerful, native and open
electronics laboratory for Linux users, engineers,
developers, students and electronics enthusiasts.

## Project Philosophy

- Free and open-source software.
- Linux-first development.
- Native performance and low resource consumption.
- Modern and intuitive user interface.
- Accurate and reproducible simulation.
- Modular and extensible architecture.
- Community-driven development.
- No mandatory cloud services.
- No proprietary subscription requirements.

## Current Features

Inherited from SimulIDE:

- Real-time analog and digital circuit simulation.
- Interactive schematic editor.
- Electronic component libraries.
- PIC, AVR and Arduino simulation.
- Embedded firmware debugging.
- Virtual oscilloscope.
- Logic analyzer.
- Serial monitor.
- Custom components and subcircuits.
- Integrated code editor.
- Breakpoints and register inspection.

## Development Roadmap

### Phase 1 — Foundation

- [ ] Audit the original SimulIDE architecture.
- [ ] Establish a reproducible Linux build.
- [ ] Implement OpenSMeda branding.
- [ ] Establish automated testing.
- [ ] Document the simulation engine.
- [ ] Improve code organization and maintainability.

### Phase 2 — Modern User Interface

- [ ] Migrate to Qt 6.
- [ ] Introduce a modern visual design system.
- [ ] Dark and light themes.
- [ ] Improved schematic editor.
- [ ] Dockable and customizable panels.
- [ ] Enhanced component search.
- [ ] Multiple project tabs.
- [ ] Improved virtual instruments.

### Phase 3 — Simulation Engine

- [ ] Further decouple simulation logic from the UI.
- [ ] Improve simulation accuracy and stability.
- [ ] Introduce a headless simulation mode.
- [ ] Evaluate ngspice integration.
- [ ] Evaluate Rust for future core development.
- [ ] Improve mixed-signal simulation.
- [ ] Establish electrical simulation benchmarks.

### Phase 4 — Component Ecosystem

- [ ] Extensible component library architecture.
- [ ] Integrated library manager.
- [ ] SPICE model import.
- [ ] Community component repositories.
- [ ] Component development SDK.
- [ ] Component model validation tools.
- [ ] KiCad symbol and footprint interoperability.

### Phase 5 — Embedded Systems

- [ ] Expand existing microcontroller support.
- [ ] Evaluate ESP32 and ESP32-S3 simulation.
- [ ] Evaluate STM32 simulation.
- [ ] Improve UART, SPI and I2C simulation.
- [ ] Extend virtual sensor and peripheral libraries.
- [ ] Improve firmware debugging tools.

### Phase 6 — Automation and EDA Integration

- [ ] Python API.
- [ ] Command-line interface.
- [ ] Model Context Protocol (MCP) server.
- [ ] Automated circuit generation and testing.
- [ ] KiCad integration.
- [ ] Native Linux application packages.

## Technology Stack

| Component | Technology |
|---|---|
| Application | C++ |
| Graphical interface | Qt |
| Target UI framework | Qt 6 |
| Current simulation engine | SimulIDE |
| Planned SPICE backend | ngspice |
| Potential future core | Rust |
| Automation | Python |
| AI integration | MCP |
| Build system | qmake / planned CMake |
| License | GNU AGPL-3.0 |

## Building from Source

### Requirements

- C++ compiler
- Make
- Qt 5 development packages
- Qt SVG
- Qt Multimedia
- Qt Serial Port
- qmake

Qt 5 remains the current build framework until the
Qt 6 migration is completed and validated.

### Compilation

Clone the repository:

```bash
git clone https://github.com/PunkDevloPer/OpenSMeda-Open-Source-Electronics-Design-Simulation.git
cd OpenSMeda-Open-Source-Electronics-Design-Simulation
```

Build the application:

```bash
cd build_XX
qmake
make -j$(nproc)
```

The compiled application and its required resources
will be available in the `build_XX/executables/` directory.

During early development, build directory and executable
names may retain their original SimulIDE identifiers.

## Contributing

Contributions are welcome!

You can contribute through:

- C++ and Qt development.
- Circuit simulation research.
- Electronic component modeling.
- User interface design.
- Documentation and translations.
- Bug reports.
- Automated testing.
- Performance optimization.

Please document your changes and respect the licensing
requirements of the project and its dependencies.

Development agents and contributors should follow the
project guidelines in `AGENTS.md` when available.

## Project Status

OpenSMeda is currently in early development.

The existing simulation capabilities are inherited from
SimulIDE. Features listed in the roadmap are planned
objectives, not necessarily implemented functionality.

Stability, accuracy and maintainability take priority
over the number of available features.

## Credits

OpenSMeda is an independent fork of
[SimulIDE](https://github.com/Arcachofo/SimulIDE-dev),
originally developed by Santiago González Rodríguez.

The original project history, copyright notices,
license information and contributor credits are preserved.

- [Original SimulIDE Repository](https://github.com/Arcachofo/SimulIDE-dev)
- [SimulIDE Official Website](https://simulide.com/)
- [OpenSMeda Modifications](MODIFICATIONS.md)

OpenSMeda is not affiliated with or endorsed by the
original SimulIDE project.

## License

OpenSMeda is free and open-source software distributed
under the GNU Affero General Public License v3.0
(AGPL-3.0), subject to the license notices of inherited
code and third-party dependencies.

See [COPYING](COPYING) for the complete license text.

---

**OpenSMeda — Open Source Electronics Design & Simulation**

Built for engineers, makers and the open-source community.
