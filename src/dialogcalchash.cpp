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
#include "dialoghelper.h"

#include <QFileInfo>


DialogCalcHash::DialogCalcHash(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogCalcHash)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(this, SIGNAL(runHashDeep(QStringList,QString)), this->parent(), SLOT(run_hashdeep(QStringList,QString)));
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
                    (this, tr("Select a new File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogCalcHash::on_buttonBox_accepted()
{
    QStringList hashes;
    if (ui->checkMD5->isChecked() == true) {
        hashes << "md5";
    }
    if (ui->checkSHA1->isChecked() == true) {
        hashes << "sha1";
    }
    if (ui->checkSHA256->isChecked() == true) {
        hashes << "sha256";
    }
    if (ui->checkTIGER->isChecked() == true) {
        hashes << "tiger";
    }
    if (ui->checkWHIRLPOOL->isChecked() == true) {
        hashes << "whirlpool";
    }

    QString folder = ui->lineEditPath->text();
    if (folder.isEmpty() || ui->lineEditSaveFile->text().isEmpty() || hashes.isEmpty()) {
        error->reportEmptyField();
        return;
    }

    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("workPlace", folder);
    settings.setValue("dataPlace", ui->lineEditSaveFile->text());

    QStringList command;
    if (ui->checkRecursive->isChecked() == true) {
        command << "-r";
    }
    if (ui->checkRelPath->isChecked() == true) {
        command << "-l";
    }
#ifndef Q_OS_WIN
    // Only real files, as hashdeep does on Windows. Behind a link the same file
    // would be listed twice and look like a duplicate that can be deleted.
    command << "-o" << "f";
    if (QFileInfo(folder).isDir() && folder.endsWith("/") == false) {
        // With the slash the chosen folder itself can be a link
        folder.append("/");
    }
#endif
    command << "-c" << hashes.join(",");
    command << folder;

    emit runHashDeep(command, ui->lineEditSaveFile->text());
}
