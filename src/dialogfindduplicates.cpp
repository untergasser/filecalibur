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

#include "dialogfindduplicates.h"
#include "ui_dialogfindduplicates.h"
#include "dialoghelper.h"
#include "dialogpathconflicts.h"
#include "collection.h"

#include <QMultiMap>
#include <QSet>

DialogFindDuplicates::DialogFindDuplicates(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogFindDuplicates)
{
    ui->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);
    connect(this, SIGNAL(openResults(QString)), this->parent(), SLOT(updateTable(QString)));
}

DialogFindDuplicates::~DialogFindDuplicates()
{
    delete ui;
}

void DialogFindDuplicates::setErrDB(DialogErrorMessage *err)
{
    error = err;
}

void DialogFindDuplicates::setLoadFile(QString suggestion)
{
    ui->lineEditLoadFile->setText(suggestion);
}

void DialogFindDuplicates::on_pushButtonLoadFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditLoadFile, QFileDialog::getOpenFileName
                    (this, tr("Select a File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt);;All Files (*.*)")));
}

void DialogFindDuplicates::on_pushButtonSaveFile_clicked()
{
    QSettings settings("A. Untergasser", "Filecalibur");
    setChosen(ui->lineEditSaveFile, QFileDialog::getSaveFileName
                    (this, tr("Select a new File"),
                     settings.value("dataPlace").toString(), tr("Text Files (*.txt)")));
}

void DialogFindDuplicates::on_buttonBox_accepted()
{
    if (ui->lineEditLoadFile->text().isEmpty() || ui->lineEditSaveFile->text().isEmpty()) {
        error->reportEmptyField();
        return;
    }

    QString hashToUse = "XXX";
    if (ui->radioMD5->isChecked()) {
        hashToUse = "md5";
    }
    if (ui->radioSHA1->isChecked()) {
        hashToUse = "sha1";
    }
    if (ui->radioSHA256->isChecked()) {
        hashToUse = "sha256";
    }
    if (ui->radioTIGER->isChecked()) {
        hashToUse = "tiger";
    }
    if (ui->radioWHIRLPOOL->isChecked()) {
        hashToUse = "whirlpool";
    }

    bool sort = ui->checkSort->isChecked();

    // Find the hashes that belong to more than one file. The same path twice
    // is the same file and no duplicate, its only copy must never be listed.
    QHash<QByteArray, QByteArray> firstPaths;
    QSet<QByteArray> duplicates;
    CollectionReader counter;
    counter.open(ui->lineEditLoadFile->text());
    if (counter.errorText().isEmpty() && counter.hasHash(hashToUse) == false) {
        error->report(tr("Find Duplicates: Selected HASH does not exist in INPUT file: ") + ui->lineEditLoadFile->text());
        return;
    }
    // An outdated entry must not count as a copy
    PathConflicts conflicts;
    if (DialogPathConflicts::solve(conflicts, QStringList() << ui->lineEditLoadFile->text(), QStringList(), this->parentWidget()) == false) {
        return;
    }
    while (counter.readLine() == true) {
        if ((counter.isComment() == true) or (conflicts.isOutdated(counter) == true)) {
            continue;
        }
        QByteArray hash = counter.hash(hashToUse);
        QByteArray path = counter.path();
        if (firstPaths.contains(hash) == false) {
            firstPaths.insert(hash, path);
            continue;
        }
        if (comparablePath(firstPaths.value(hash)) != comparablePath(path)) {
            duplicates.insert(hash);
        }
        if ((sort == true) and (path < firstPaths.value(hash))) {
            firstPaths.insert(hash, path);
        }
    }

    // Now we really process the file
    CollectionReader input;
    CollectionWriter output;
    QMultiMap<QByteArray, QByteArray> sorted;
    input.open(ui->lineEditLoadFile->text());
    output.open(ui->lineEditSaveFile->text(), input);

    while (input.readLine() == true) {
        if (input.isComment() == true) {
            output.writeLine(input.line());
            continue;
        }
        if (conflicts.isOutdated(input) == true) {
            continue;
        }
        QByteArray hash = input.hash(hashToUse);
        if (duplicates.contains(hash) == false) {
            continue;
        }
        bool isFirst = (comparablePath(firstPaths.value(hash)) == comparablePath(input.path()));
        if ((ui->radioFirst->isChecked() == true) and (isFirst == false)) {
            continue;
        }
        if ((ui->radioExceptFirst->isChecked() == true) and (isFirst == true)) {
            continue;
        }
        if (sort == true) {
            sorted.insert(input.path(), input.line());
        } else {
            output.writeLine(input.line());
        }
    }

    // Only filled if the files are sorted
    for (const QByteArray &line : sorted) {
        output.writeLine(line);
    }

    if (output.finish(input) == false) {
        error->report(tr("Find Duplicates: ") + output.errorText());
        return;
    }
    QSettings settings("A. Untergasser", "Filecalibur");
    settings.setValue("dataPlace", ui->lineEditSaveFile->text());
    error->checkForErrors();
    emit openResults(ui->lineEditSaveFile->text());
}
