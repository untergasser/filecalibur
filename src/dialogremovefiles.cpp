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

#include "dialogremovefiles.h"
#include "ui_dialogremovefiles.h"
#include "dialoghelper.h"
#include "collection.h"

#include <QSet>

DialogRemoveFiles::DialogRemoveFiles(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogRemoveFiles)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(this, SIGNAL(openResults(QString)), this->parent(), SLOT(updateTable(QString)));
}

DialogRemoveFiles::~DialogRemoveFiles()
{
    delete ui;
}

void DialogRemoveFiles::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogRemoveFiles::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogRemoveFiles::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogRemoveFiles::on_pushButtonLoadFile_2_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile_2, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogRemoveFiles::on_pushButtonSaveFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditSaveFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogRemoveFiles::on_buttonBox_accepted()
{
    if (ui->lineEditLoadFile->text().isEmpty() ||
        ui->lineEditLoadFile_2->text().isEmpty() || ui->lineEditSaveFile->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }
    if (isSameFile(ui->lineEditLoadFile->text(), ui->lineEditLoadFile_2->text()) == true) {
        error->report(tr("Remove Files: File A and File B are the same file."));
        return;
    }
    if (mayOverwrite(ui->lineEditSaveFile, this->parentWidget()) == false) {
        return;
    }

    // Read the paths to remove
    QSet<QByteArray> paths;
    PathStyle style_2;
    CollectionReader input_2;
    input_2.open(ui->lineEditLoadFile_2->text());
    while (input_2.readLine() == true) {
        if (input_2.isComment() == true) {
            continue;
        }
        paths.insert(comparablePath(input_2.path()));
        style_2.add(input_2.path());
    }
    if (input_2.errorText().isEmpty() == false) {
        error->report(tr("Remove Files: ") + input_2.errorText());
        return;
    }

    // Now we really process the file
    int removed = 0;
    PathStyle style;
    CollectionReader input;
    CollectionWriter output;
    input.open(ui->lineEditLoadFile->text());
    output.open(ui->lineEditSaveFile->text(), input);

    while (input.readLine() == true) {
        if (input.isComment() == true) {
            output.writeLine(input.line());
            continue;
        }
        style.add(input.path());
        if (paths.contains(comparablePath(input.path())) == true) {
            removed++;
        } else {
            output.writeLine(input.line());
        }
    }

    if (input.errorText().isEmpty() && style.fitsTo(style_2) == false) {
        error->report(tr("Remove Files: The paths in File A and File B are written differently (full or relative, / or \\). Adapt them with Modify Path first."));
        return;
    }
    if (output.finish(input) == false) {
        error->report(tr("Remove Files: ") + output.errorText());
        return;
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("dataPlace", ui->lineEditSaveFile->text());
    if (removed == 0) {
        error->newErr(tr("Remove Files: No path of File B was found in File A, nothing was removed."));
    }
    error->checkForErrors();
    emit openResults(ui->lineEditSaveFile->text());
}
