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

#include "dialogoptions.h"
#include "ui_dialogoptions.h"
#include "dialoghelper.h"
#include "hashtypes.h"

#include <QDir>

DialogOptions::DialogOptions(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogOptions)
{
    ui->setupUi(this);

    QSettings settings("A. Untergasser", "Filecalibur");
    ui->lineEditHashdeep->setText(HashProgram::path("hashdeep"));
    ui->lineEditRhash->setText(HashProgram::path("rhash"));
    QString diffprog = settings.value("diff").toString();
    if (diffprog.isEmpty()) {
        ui->lineEditDiff->setText("C:\\Program Files\\WinMerge\\WinMergeU.exe");
    } else {
        ui->lineEditDiff->setText(diffprog);
    }
}

DialogOptions::~DialogOptions()
{
    delete ui;
}

void DialogOptions::on_pushButtonHashdeep_clicked()
{
    QString hashprog = QFileDialog::getOpenFileName
                    (this, tr("Select an Executable"),
                     ui->lineEditHashdeep->text(), tr("Executables (*.exe);;All Files (*.*)"));
    setChosen(ui->lineEditHashdeep, QDir::toNativeSeparators(hashprog));
}

void DialogOptions::on_pushButtonRhash_clicked()
{
    QString hashprog = QFileDialog::getOpenFileName
                    (this, tr("Select an Executable"),
                     ui->lineEditRhash->text(), tr("Executables (*.exe);;All Files (*.*)"));
    setChosen(ui->lineEditRhash, QDir::toNativeSeparators(hashprog));
}

void DialogOptions::on_pushButtonDiff_clicked()
{
    QString diffprog = QFileDialog::getOpenFileName
                    (this, tr("Select an Executable"),
                     ui->lineEditDiff->text(), tr("Executables (*.exe);;All Files (*.*)"));
    setChosen(ui->lineEditDiff, QDir::toNativeSeparators(diffprog));
}

void DialogOptions::on_buttonBox_accepted()
{
    QSettings settings("A. Untergasser", "Filecalibur");

    QString hashprog = ui->lineEditHashdeep->text();
    hashprog = QDir::toNativeSeparators(hashprog);
    settings.setValue("hashdeep", hashprog);

    QString rhashprog = ui->lineEditRhash->text();
    rhashprog = QDir::toNativeSeparators(rhashprog);
    settings.setValue("rhash", rhashprog);

    QString diffprog = ui->lineEditDiff->text();
    diffprog = QDir::toNativeSeparators(diffprog);
    settings.setValue("diff", diffprog);
}

