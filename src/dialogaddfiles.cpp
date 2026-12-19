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

#include "dialogaddfiles.h"
#include "ui_dialogaddfiles.h"
#include "dialoghelper.h"
#include "collection.h"

#include <QHash>

DialogAddFiles::DialogAddFiles(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogAddFiles)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(this, SIGNAL(openResults(QString)), this->parent(), SLOT(updateTable(QString)));
}

DialogAddFiles::~DialogAddFiles()
{
    delete ui;
}

void DialogAddFiles::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogAddFiles::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogAddFiles::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogAddFiles::on_pushButtonLoadFile_2_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile_2, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogAddFiles::on_pushButtonSaveFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditSaveFile, QFileDialog::getSaveFileName
                    (this, tr("Select a new File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogAddFiles::on_buttonBox_accepted()
{
    if (ui->lineEditLoadFile->text().isEmpty() ||
        ui->lineEditLoadFile_2->text().isEmpty() || ui->lineEditSaveFile->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }
    if (isSameFile(ui->lineEditLoadFile->text(), ui->lineEditLoadFile_2->text()) == true) {
        error->report(tr("Add Files: File A and File B are the same file."));
        return;
    }

    CollectionReader input;
    CollectionReader input_2;
    CollectionWriter output;
    input.open(ui->lineEditLoadFile->text());
    input_2.open(ui->lineEditLoadFile_2->text());
    if (input.errorText().isEmpty() && input_2.errorText().isEmpty() && input.columnLine() != input_2.columnLine()) {
        error->report(tr("Add Files: Files with different hash types cannot be joined."));
        return;
    }
    output.open(ui->lineEditSaveFile->text(), input);

    // First the comments of both files
    output.writeLine("## Added the files of a second file:");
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

    // Then all entries of File A, their size and hashes are kept for each path
    QHash<QByteArray, QByteArray> contents;
    PathStyle style;
    while (hasLine == true) {
        output.writeLine(input.line());
        if (input.isComment() == false) {
            contents.insert(comparablePath(input.path()), input.beforePath().toLower());
            style.add(input.path());
        }
        hasLine = input.readLine();
    }

    // Then the entries of File B with a new path
    QStringList changedFiles;
    PathStyle style_2;
    while (hasLine_2 == true) {
        if (input_2.isComment() == true) {
            output.writeLine(input_2.line());
            hasLine_2 = input_2.readLine();
            continue;
        }
        style_2.add(input_2.path());
        QByteArray path = comparablePath(input_2.path());
        QByteArray content = input_2.beforePath().toLower();
        if (contents.contains(path) == false) {
            output.writeLine(input_2.line());
            contents.insert(path, content);
        } else if (contents.value(path) != content) {
            changedFiles << collectionText(input_2.path());
        }
        hasLine_2 = input_2.readLine();
    }

    if (input.errorText().isEmpty() == false) {
        error->report(tr("Add Files: ") + input.errorText());
        return;
    }
    if (input_2.errorText().isEmpty() == false) {
        error->report(tr("Add Files: ") + input_2.errorText());
        return;
    }
    if (style.fitsTo(style_2) == false) {
        // The same file would be listed with two paths and look like its own duplicate
        error->report(tr("Add Files: The paths in File A and File B are written differently (full or relative, / or \\). Adapt them with Modify Path first."));
        return;
    }
    if (changedFiles.isEmpty() == false) {
        // One of the two hashes is outdated, a file could be deleted because of a copy that does not exist
        QString names = changedFiles.mid(0, 10).join("\n");
        if (changedFiles.size() > 10) {
            names.append("\n...");
        }
        error->report(tr("Add Files: %1 files have a different size or hash in File A and File B. No result was written, remove them from the outdated list first:\n%2")
                      .arg(QString::number(changedFiles.size()), names));
        return;
    }

    if (output.finish(input) == false) {
        error->report(tr("Add Files: ") + output.errorText());
        return;
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("dataPlace", ui->lineEditSaveFile->text());
    error->checkForErrors();
    emit openResults(ui->lineEditSaveFile->text());
}
