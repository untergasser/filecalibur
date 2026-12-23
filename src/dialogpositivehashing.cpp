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

#include "dialogpositivehashing.h"
#include "ui_dialogpositivehashing.h"
#include "dialoghelper.h"
#include "dialogpathconflicts.h"
#include "collection.h"

#include <QSet>

DialogPositiveHashing::DialogPositiveHashing(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogPositiveHashing)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(this, SIGNAL(openResults(QString)), this->parent(), SLOT(updateTable(QString)));
}

DialogPositiveHashing::~DialogPositiveHashing()
{
    delete ui;
}

void DialogPositiveHashing::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogPositiveHashing::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogPositiveHashing::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogPositiveHashing::on_pushButtonLoadHash_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadHash, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));

}

void DialogPositiveHashing::on_pushButtonSaveFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditSaveFile, QFileDialog::getSaveFileName
                    (this, tr("Select a New File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogPositiveHashing::on_lineEditLoadFile_textChanged(const QString &)
{
    showHashes(ui->comboHash, QStringList() << ui->lineEditLoadFile->text() << ui->lineEditLoadHash->text());
}

void DialogPositiveHashing::on_lineEditLoadHash_textChanged(const QString &)
{
    showHashes(ui->comboHash, QStringList() << ui->lineEditLoadFile->text() << ui->lineEditLoadHash->text());
}

void DialogPositiveHashing::on_buttonBox_accepted()
{
    if (ui->lineEditLoadFile->text().isEmpty() ||
            ui->lineEditLoadHash->text().isEmpty() || ui->lineEditSaveFile->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }
    if (isSameFile(ui->lineEditLoadFile->text(), ui->lineEditLoadHash->text()) == true) {
        error->report(tr("Positive Hashing: Test File and Hash File are the same file."));
        return;
    }
    if (mayOverwrite(ui->lineEditSaveFile, this->parentWidget()) == false) {
        return;
    }

    QSet<QByteArray> hashes;
    // All empty files have the same hash, they are left out or compared by path
    QSet<QByteArray> emptyPaths;
    bool isEmptyLeftOut = (ui->comboEmptyFiles->currentIndex() == LeaveOutEmptyFiles);
    // Files that are in both lists themselves, only their number is needed
    QSet<size_t> libraryPaths;
    int inBothLists = 0;

    QString hashToUse = ui->comboHash->currentData().toString();

    // Read the hashes of the library
    CollectionReader library;
    library.open(ui->lineEditLoadHash->text());
    if (library.errorText().isEmpty() && hashToUse.isEmpty()) {
        error->report(tr("Positive Hashing: The two lists have no hash in common."));
        return;
    }
    if (library.errorText().isEmpty() && library.hasHash(hashToUse) == false) {
        error->report(tr("Positive Hashing: The selected hash does not exist in the Hash File: ") + ui->lineEditLoadHash->text());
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
        if (isFullPath(library.path()) == true) {
            libraryPaths.insert(qHash(comparablePath(library.path())));
        }
        if (library.fileSize() == 0) {
            emptyPaths.insert(comparablePath(library.path()));
            continue;
        }
        hashes.insert(library.hash(hashToUse));
    }
    if (library.errorText().isEmpty() == false) {
        error->report(tr("Positive Hashing: ") + library.errorText());
        return;
    }

    // Now we really process the file
    CollectionReader input;
    CollectionWriter output;
    input.open(ui->lineEditLoadFile->text());
    if (input.errorText().isEmpty() && input.hasHash(hashToUse) == false) {
        error->report(tr("Positive Hashing: The selected hash does not exist in the Test File: ") + ui->lineEditLoadFile->text());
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
        if (isFound == true) {
            output.writeLine(input.line());
            if (libraryPaths.contains(qHash(comparablePath(input.path()))) == true) {
                inBothLists++;
            }
        }
    }

    if (output.finish(input) == false) {
        error->report(tr("Positive Hashing: ") + output.errorText());
        return;
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("dataPlace", ui->lineEditSaveFile->text());
    if (inBothLists > 0) {
        error->newErr(tr("Positive Hashing: %n files of the result are listed in the Hash File with the same path. "
                         "They are the same files, not duplicates. If you delete them based on this result, their content can be lost.",
                         nullptr, inBothLists));
    }
    error->checkForErrors();
    emit openResults(ui->lineEditSaveFile->text());
}
