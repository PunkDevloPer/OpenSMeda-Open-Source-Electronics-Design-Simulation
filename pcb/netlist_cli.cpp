/***************************************************************************
 *   Copyright (C) 2026 OpenSMeda contributors                             *
 *   License: AGPL-3.0 (see COPYING at root folder)                        *
 ***************************************************************************/
#include "sim2_netlist.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <iostream>
#include <stdexcept>

int main( int argc, char** argv )
{
    if( argc != 2 ) { std::cerr << "Usage: pcb-netlist circuit.sim2\n"; return 2; }
    QFile file(QString::fromLocal8Bit(argv[1]));
    if( !file.open(QIODevice::ReadOnly) ) { std::cerr << "Cannot open circuit\n"; return 2; }
    try {
        const auto groups = pcb::readSim2Netlist(file.readAll());
        QJsonArray nets;
        for( const auto& group : groups ) {
            QJsonArray pins;
            for( const auto& t : group ) pins.append(QJsonObject{{"component",QString::fromStdString(t.component)}, {"pin",QString::fromStdString(t.pin)}});
            nets.append(pins);
        }
        std::cout << QJsonDocument(QJsonObject{{"format", "opensmeda-netlist-v1"}, {"nets",nets}}).toJson(QJsonDocument::Indented).constData();
    } catch( const std::exception& e ) { std::cerr << e.what() << '\n'; return 1; }
    return 0;
}
