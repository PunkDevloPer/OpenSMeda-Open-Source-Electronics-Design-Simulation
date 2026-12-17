/***************************************************************************
 *   Copyright (C) 2026 PunkDevloPer                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QTreeWidget>

// List of the nets of the circuit (Circuit::nets): name and component pins.
// Clicking a net selects its wires; clicking a pin selects its component.
// Rebuilt whenever it is shown or entered: the circuit object changes on load/new.
class NetsPanel : public QTreeWidget
{
    public:
        NetsPanel( QWidget* parent );

        void refresh();

    protected:
        bool event( QEvent* event ) override;

    private:
        void itemClicked( QTreeWidgetItem* item );
};
