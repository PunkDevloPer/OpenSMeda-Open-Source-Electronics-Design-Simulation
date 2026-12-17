/***************************************************************************
 *   Copyright (C) 2023 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QWidget>

#include "ui_infowidget.h"

class InfoWidget : public QWidget, private Ui::infoWidget
{
    Q_OBJECT

    public:
        InfoWidget( QWidget* parent=0 );

 static InfoWidget* self() { return m_pSelf; }

        void setRate( double rate=0, double simLoad=0, double guiLoad=0, int fps=0 );
        void setCircTime( uint64_t tStep );
        void setTargetSpeed( double s );
        void updtMcu();

        // Compact copies of simulated time and real speed for the main window status bar
        QLabel* statusTime()  { return m_statusTime; }
        QLabel* statusSpeed() { return m_statusSpeed; }

    private:
        QLabel* m_statusTime;
        QLabel* m_statusSpeed;

 static InfoWidget* m_pSelf;
};
