/****************************************************************************
**
**  (c) Copyright 2014 by Dr. Andreas Untergasser
**      All rights reserved.
**
**  This file is part of Filecalibur.
**
**  Filecalibur is free software: you can redistribute it and/or modify
**  it under the terms of the GNU General Public License as published by
**  the Free Software Foundation, either version 3 of the License, or
**  (at your option) any later version.
**
**  Filecalibur is distributed in the hope that it will be useful,
**  but WITHOUT ANY WARRANTY; without even the implied warranty of
**  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**  GNU General Public License for more details.
**
**  You should have received a copy of the GNU General Public License
**  along with Filecalibur.  If not, see <http://www.gnu.org/licenses/>.
**
****************************************************************************/

#include "dialogrunhashdeep.h"
#include "ui_dialogrunhashdeep.h"

DialogRunHashDeep::DialogRunHashDeep(QString program, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogRunHashDeep)
{
    ui->setupUi(this);
    setWindowTitle(windowTitle().arg(program));
    ui->label->setText(ui->label->text().arg(program));
    ui->pushButton->setText(ui->pushButton->text().arg(program));
    connect(ui->pushButton, SIGNAL(released()), this->parent(), SLOT(killHashDeep()));
}

DialogRunHashDeep::~DialogRunHashDeep()
{
    delete ui;
}
