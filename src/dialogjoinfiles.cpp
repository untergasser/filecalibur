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

#include "dialogjoinfiles.h"
#include "ui_dialogjoinfiles.h"
#include "dialoghelper.h"
#include "collection.h"

DialogJoinFiles::DialogJoinFiles(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogJoinFiles)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(this, SIGNAL(openResults(QString)), this->parent(), SLOT(updateTable(QString)));
}

DialogJoinFiles::~DialogJoinFiles()
{
    delete ui;
}

void DialogJoinFiles::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogJoinFiles::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogJoinFiles::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogJoinFiles::on_pushButtonLoadFile_2_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile_2, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogJoinFiles::on_pushButtonSaveFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditSaveFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogJoinFiles::on_buttonBox_accepted()
{
    if (ui->lineEditLoadFile->text().isEmpty() ||
        ui->lineEditLoadFile_2->text().isEmpty() || ui->lineEditSaveFile->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }
    if (mayOverwrite(ui->lineEditSaveFile, this->parentWidget()) == false) {
        return;
    }

    CollectionReader input;
    CollectionReader input_2;
    CollectionWriter output;
    input.open(ui->lineEditLoadFile->text());
    input_2.open(ui->lineEditLoadFile_2->text());
    if (input.errorText().isEmpty() && input_2.errorText().isEmpty() && input.columnLine() != input_2.columnLine()) {
        error->report(tr("Join Files: Files with different hash types cannot be joined."));
        return;
    }
    output.open(ui->lineEditSaveFile->text(), input);

    // First the comments of both files
    output.writeLine("## Joined two files:");
    bool hasLine = input.readLine();
    while ((hasLine == true) and (input.isComment() == true)) {
        if (input.line() != "## ") {
            output.writeLine(input.line());
        }
        hasLine = input.readLine();
    }
    bool hasLine_2 = input_2.readLine();
    while ((hasLine_2 == true) and (input_2.isComment() == true)) {
        output.writeLine(input_2.line());
        hasLine_2 = input_2.readLine();
    }

    // Then all entries
    PathStyle style;
    while (hasLine == true) {
        output.writeLine(input.line());
        if (input.isComment() == false) {
            style.add(input.path());
        }
        hasLine = input.readLine();
    }
    PathStyle style_2;
    while (hasLine_2 == true) {
        output.writeLine(input_2.line());
        if (input_2.isComment() == false) {
            style_2.add(input_2.path());
        }
        hasLine_2 = input_2.readLine();
    }

    if (input_2.errorText().isEmpty() == false) {
        error->report(tr("Join Files: ") + input_2.errorText());
        return;
    }
    if (input.errorText().isEmpty() && style.fitsTo(style_2) == false) {
        // The same file would be listed with two paths and look like its own duplicate
        error->report(tr("Join Files: The paths in both files are written differently (full or relative, / or \\). Adapt them with Modify Path first."));
        return;
    }

    if (output.finish(input) == false) {
        error->report(tr("Join Files: ") + output.errorText());
        return;
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("dataPlace", ui->lineEditSaveFile->text());
    error->checkForErrors();
    emit openResults(ui->lineEditSaveFile->text());
}
