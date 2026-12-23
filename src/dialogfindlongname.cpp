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

#include "dialogfindlongname.h"
#include "ui_dialogfindlongname.h"
#include "dialoghelper.h"
#include "collection.h"

DialogFindLongName::DialogFindLongName(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogFindLongName)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(this, SIGNAL(openResults(QString)), this->parent(), SLOT(updateTable(QString)));
}

DialogFindLongName::~DialogFindLongName()
{
    delete ui;
}

void DialogFindLongName::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogFindLongName::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogFindLongName::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogFindLongName::on_pushButtonSaveFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditSaveFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogFindLongName::on_buttonBox_accepted()
{
    if (ui->lineEditLoadFile->text().isEmpty() || ui->lineEditSaveFile->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }

    bool isNumber = false;
    int maxSize = ui->lineEditCharLim->text().toInt(&isNumber);
    if (isNumber == false) {
        error->report(tr("Find Long Names: This is not a number: ") + ui->lineEditCharLim->text());
        return;
    }

    if (mayOverwrite(ui->lineEditSaveFile, this->parentWidget()) == false) {
        return;
    }

    CollectionReader input;
    CollectionWriter output;
    input.open(ui->lineEditLoadFile->text());
    output.open(ui->lineEditSaveFile->text(), input);

    while (input.readLine() == true) {
        if (input.isComment() == true) {
            output.writeLine(input.line());
            continue;
        }
        QString name = collectionText(input.path());
        if (ui->checkBoxPathIncl->isChecked() == false) {
            int dirLast = qMax(name.lastIndexOf('/'), name.lastIndexOf('\\'));
            name.remove(0, dirLast + 1);
        }
        if (name.size() > maxSize) {
            output.writeLine(input.line());
        }
    }

    if (output.finish(input) == false) {
        error->report(tr("Find Long Names: ") + output.errorText());
        return;
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("dataPlace", ui->lineEditSaveFile->text());
    error->checkForErrors();
    emit openResults(ui->lineEditSaveFile->text());
}
