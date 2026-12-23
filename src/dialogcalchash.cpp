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

#include "dialogcalchash.h"
#include "ui_dialogcalchash.h"
#include "dialoghashtypes.h"
#include "dialoghelper.h"
#include "hashtypes.h"

DialogCalcHash::DialogCalcHash(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogCalcHash)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(this, SIGNAL(runHashes(QString,QStringList,QStringList,QString)), this->parent(), SLOT(runHashes(QString,QStringList,QStringList,QString)));

    QSettings settings("A. Untergasser", "Filecalibur");
    QString program = settings.value("hashProgram").toString();
    hashes = selectedHashes();
    ui->comboProgram->addItem(tr("Fastest"), "fastest");
    ui->comboProgram->addItem(HashProgram::label("hashdeep"), "hashdeep");
    ui->comboProgram->addItem(HashProgram::label("rhash"), "rhash");
    if (ui->comboProgram->findData(program) >= 0) {
        ui->comboProgram->setCurrentIndex(ui->comboProgram->findData(program));
    }
    showHashes();
}

DialogCalcHash::~DialogCalcHash()
{
    delete ui;
}

void DialogCalcHash::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogCalcHash::on_pushButtonDir_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditPath, QFileDialog::getExistingDirectory
                    (this, tr("Select Directory to Hash"),
                     settings.value("workPlace").toString(), QFileDialog::ShowDirsOnly));
}

void DialogCalcHash::on_pushButtonSaveFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditSaveFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogCalcHash::on_pushButtonHashes_clicked()
{
    DialogHashTypes selection(hashes, this);
    if (selection.exec() == QDialog::Accepted) {
        hashes = selection.selectedNames();
        saveSelectedHashes(hashes);
        showHashes();
    }
}

void DialogCalcHash::on_comboProgram_currentIndexChanged(int)
{
    showHashes();
}

void DialogCalcHash::on_checkRecursive_toggled(bool)
{
    showHashes();
}

// Shows the selected hashes and which program is used for them
void DialogCalcHash::showHashes()
{
    ui->labelHashes->setText(hashLabels(hashes));
    QString problem;
    QString program = HashProgram::choose(ui->comboProgram->currentData().toString(), hashes, ui->checkRecursive->isChecked(), &problem);
    if (program.isEmpty() == true) {
        ui->labelProgram->setText(problem);
    } else {
        ui->labelProgram->setText(tr("%1 calculates these hashes.").arg(HashProgram::label(program)));
    }
}

void DialogCalcHash::on_buttonBox_accepted()
{
    QString folder = ui->lineEditPath->text();
    if (folder.isEmpty() || ui->lineEditSaveFile->text().isEmpty() || hashes.isEmpty()) {
        error->reportEmptyField();
        return;
    }
    QString problem;
    QString program = HashProgram::choose(ui->comboProgram->currentData().toString(), hashes, ui->checkRecursive->isChecked(), &problem);
    if (program.isEmpty() == true) {
        error->report(tr("Calculate Hashes: ") + problem);
        return;
    }
    if (mayOverwrite(ui->lineEditSaveFile, this->parentWidget()) == false) {
        return;
    }

    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("workPlace", folder);
    settings.setValue("dataPlace", ui->lineEditSaveFile->text());
    settings.setValue("hashProgram", ui->comboProgram->currentData().toString());

    QStringList arguments = HashProgram::arguments(program, hashes, folder, ui->checkRecursive->isChecked());
    emit runHashes(program, hashes, arguments, ui->lineEditSaveFile->text());
}
