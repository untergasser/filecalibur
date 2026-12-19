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

#include "dialogmodifypath.h"
#include "ui_dialogmodifypath.h"
#include "dialoghelper.h"
#include "collection.h"

DialogModifyPath::DialogModifyPath(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogModifyPath)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(this, SIGNAL(openResults(QString)), this->parent(), SLOT(updateTable(QString)));
}

DialogModifyPath::~DialogModifyPath()
{
    delete ui;
}


void DialogModifyPath::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogModifyPath::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogModifyPath::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogModifyPath::on_pushButtonSaveFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditSaveFile, QFileDialog::getSaveFileName
                    (this, tr("Select a new File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogModifyPath::on_buttonBox_accepted()
{
    if (ui->lineEditLoadFile->text().isEmpty() || ui->lineEditSaveFile->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }

    bool sort = ui->checkBoxSortOutput->isChecked();
    QMultiMap<QByteArray, QByteArray> map;

    CollectionReader input;
    CollectionWriter output;
    input.open(ui->lineEditLoadFile->text());
    output.open(ui->lineEditSaveFile->text(), input);

    while (input.readLine() == true) {
        if (input.isComment() == true) {
            output.writeLine(input.line());
            continue;
        }

        // The bytes are changed directly, so that names with unusual signs stay as they are
        QByteArray oldPath = input.path();
        QByteArray delText = collectionBytes(ui->lineEditTextRemove->text(), oldPath);
        QByteArray addText = collectionBytes(ui->lineEditTextAdd->text(), oldPath);
        QByteArray newPath = "";

        if (ui->checkBoxReplace->isChecked() == false) {
            newPath.append(addText);
        }
        if (oldPath.startsWith(delText) == true) {
            if (ui->checkBoxReplace->isChecked() == true) {
                newPath.append(addText);
            }
            oldPath.remove(0, delText.size());
        } else {
            error->newErr(tr("Modify Path: Unable to remove \""));
            error->addLast(ui->lineEditTextRemove->text());
            error->addLast(tr("\" from: "));
            error->addLast(collectionText(oldPath));
        }

        if (ui->rB_back_for->isChecked() == true) {
            oldPath.replace('\\', '/');
        }
        if (ui->rb_for_back->isChecked() == true) {
            oldPath.replace('/', '\\');
        }
        newPath.append(oldPath);

        if (newPath.isEmpty() == true) {
            error->report(tr("Modify Path: Nothing would be left of this path: ") + collectionText(input.path()));
            return;
        }
        if (sort == true) {
            map.insert(newPath, input.beforePath() + newPath);
        } else {
            output.writeLine(input.beforePath() + newPath);
        }
    }

    // Only filled if the output is sorted
    for (const QByteArray &line : map) {
        output.writeLine(line);
    }

    if (output.finish(input) == false) {
        error->report(tr("Modify Path: ") + output.errorText());
        return;
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("dataPlace", ui->lineEditSaveFile->text());
    error->checkForErrors();
    emit openResults(ui->lineEditSaveFile->text());
}

