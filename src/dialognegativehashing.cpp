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

#include "dialognegativehashing.h"
#include "ui_dialognegativehashing.h"
#include "dialoghelper.h"
#include "dialogpathconflicts.h"
#include "collection.h"

#include <QSet>

DialogNegativeHashing::DialogNegativeHashing(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogNegativeHashing)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(this, SIGNAL(openResults(QString)), this->parent(), SLOT(updateTable(QString)));
}

DialogNegativeHashing::~DialogNegativeHashing()
{
    delete ui;
}

void DialogNegativeHashing::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogNegativeHashing::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogNegativeHashing::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogNegativeHashing::on_pushButtonLoadHash_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadHash, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));

}

void DialogNegativeHashing::on_pushButtonSaveFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditSaveFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogNegativeHashing::on_lineEditLoadFile_textChanged(const QString &)
{
    showHashes(ui->comboHash, QStringList() << ui->lineEditLoadFile->text() << ui->lineEditLoadHash->text());
}

void DialogNegativeHashing::on_lineEditLoadHash_textChanged(const QString &)
{
    showHashes(ui->comboHash, QStringList() << ui->lineEditLoadFile->text() << ui->lineEditLoadHash->text());
}

void DialogNegativeHashing::on_buttonBox_accepted()
{
    if (ui->lineEditLoadFile->text().isEmpty() ||
            ui->lineEditLoadHash->text().isEmpty() || ui->lineEditSaveFile->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }
    if (isSameFile(ui->lineEditLoadFile->text(), ui->lineEditLoadHash->text()) == true) {
        error->report(tr("Negative Hashing: Test File and Hash File are the same file."));
        return;
    }
    if (mayOverwrite(ui->lineEditSaveFile, this->parentWidget()) == false) {
        return;
    }

    QSet<QByteArray> hashes;
    // All empty files have the same hash, they are left out or compared by path
    QSet<QByteArray> emptyPaths;
    bool isEmptyLeftOut = (ui->comboEmptyFiles->currentIndex() == LeaveOutEmptyFiles);
    QString hashToUse = ui->comboHash->currentData().toString();

    // Read the hashes of the library
    CollectionReader library;
    library.open(ui->lineEditLoadHash->text());
    if (library.errorText().isEmpty() && hashToUse.isEmpty()) {
        error->report(tr("Negative Hashing: The two lists have no hash in common."));
        return;
    }
    if (library.errorText().isEmpty() && library.hasHash(hashToUse) == false) {
        error->report(tr("Negative Hashing: The selected hash does not exist in the Hash File: ") + ui->lineEditLoadHash->text());
        return;
    }
    // Each list alone, both can have the same file with another content
    PathConflicts libraryConflicts;
    if (DialogPathConflicts::solve(libraryConflicts, QStringList() << ui->lineEditLoadHash->text(),
                                   QStringList() << tr("Hash File"), this->parentWidget()) == false) {
        return;
    }
    while (library.readLine() == true) {
        if ((library.isComment() == true) or (libraryConflicts.isOutdated(library) == true)) {
            continue;
        }
        if (library.fileSize() == 0) {
            emptyPaths.insert(comparablePath(library.path()));
            continue;
        }
        hashes.insert(library.hash(hashToUse));
    }
    if (library.errorText().isEmpty() == false) {
        error->report(tr("Negative Hashing: ") + library.errorText());
        return;
    }

    // Now we really process the file
    CollectionReader input;
    CollectionWriter output;
    input.open(ui->lineEditLoadFile->text());
    if (input.errorText().isEmpty() && input.hasHash(hashToUse) == false) {
        error->report(tr("Negative Hashing: The selected hash does not exist in the Test File: ") + ui->lineEditLoadFile->text());
        return;
    }
    PathConflicts inputConflicts;
    if (DialogPathConflicts::solve(inputConflicts, QStringList() << ui->lineEditLoadFile->text(),
                                   QStringList() << tr("Test File"), this->parentWidget()) == false) {
        return;
    }
    output.open(ui->lineEditSaveFile->text(), input);

    while (input.readLine() == true) {
        if (input.isComment() == true) {
            output.writeLine(input.line());
            continue;
        }
        if (inputConflicts.isOutdated(input) == true) {
            continue;
        }
        bool isFound = hashes.contains(input.hash(hashToUse));
        if (input.fileSize() == 0) {
            if (isEmptyLeftOut == true) {
                continue;
            }
            isFound = emptyPaths.contains(comparablePath(input.path()));
        }
        if (isFound == false) {
            output.writeLine(input.line());
        }
    }

    if (output.finish(input) == false) {
        error->report(tr("Negative Hashing: ") + output.errorText());
        return;
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("dataPlace", ui->lineEditSaveFile->text());
    error->checkForErrors();
    emit openResults(ui->lineEditSaveFile->text());
}
